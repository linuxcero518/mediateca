#include "core/CopyManager.hpp"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fstream>
#include <system_error>

namespace mediateca::core {

namespace {

constexpr std::uintmax_t kChunkSize = 1024ULL * 1024ULL; // 1 MB
constexpr auto kCoalesceTime = std::chrono::milliseconds(100);
constexpr std::uintmax_t kCoalesceBytes = 4ULL * 1024ULL * 1024ULL; // 4 MB

void cleanupCopied(const std::vector<std::filesystem::path>& createdPaths)
{
    std::error_code ec;
    for (auto it = createdPaths.rbegin(); it != createdPaths.rend(); ++it) {
        std::filesystem::remove_all(*it, ec);
        ec.clear();
    }
}

CopyStatus classifyError(const std::error_code& ec)
{
    if (ec == std::errc::no_such_file_or_directory) {
        return CopyStatus::ErrorNotFound;
    }
    if (ec == std::errc::permission_denied || ec == std::errc::operation_not_permitted) {
        return CopyStatus::ErrorPermission;
    }
    if (ec == std::errc::no_space_on_device || ec == std::errc::file_too_large) {
        return CopyStatus::ErrorNoSpace;
    }
    return CopyStatus::Error;
}

CopyStatus classifyErrno(int err)
{
    if (err == ENOENT) {
        return CopyStatus::ErrorNotFound;
    }
    if (err == EACCES || err == EPERM) {
        return CopyStatus::ErrorPermission;
    }
    if (err == ENOSPC || err == EFBIG) {
        return CopyStatus::ErrorNoSpace;
    }
    return CopyStatus::Error;
}

} // namespace

CopyStatus CopyManager::run(const model::CopyQueue& queue,
                            const std::filesystem::path& destination,
                            const CopyProgressCallback& onProgress,
                            const OverwriteCallback& onOverwrite,
                            const std::atomic<bool>* cancel) const
{
    struct PendingFile {
        std::filesystem::path source;
        std::filesystem::path dest;
        std::uintmax_t size;
        std::string seriesName;
        std::size_t seriesIndex;
    };

    std::vector<PendingFile> pending;
    std::size_t seriesTotal = queue.items().size();
    std::size_t filesTotal = 0;
    std::uintmax_t bytesTotal = 0;

    std::size_t seriesIndex = 0;
    for (const auto& item : queue.items()) {
        for (const auto& f : item.files) {
            if (queue.isExcluded(f)) {
                continue;
            }
            PendingFile pf;
            pf.source = f.path;
            std::error_code ec;
            auto rel = std::filesystem::relative(f.path, item.seriesPath, ec);
            if (ec || rel.empty()) {
                rel = f.path.filename();
            }
            pf.dest = destination / item.seriesName / rel;
            pf.size = f.sizeBytes;
            pf.seriesName = item.seriesName;
            pf.seriesIndex = seriesIndex;
            pending.push_back(std::move(pf));
            ++filesTotal;
            bytesTotal += f.sizeBytes;
        }
        ++seriesIndex;
    }

    CopyProgress progress;
    progress.seriesTotal = seriesTotal;
    progress.filesTotal = filesTotal;
    progress.bytesTotal = bytesTotal;

    auto startTime = std::chrono::steady_clock::now();
    auto lastEmitTime = startTime;
    std::uintmax_t lastEmitBytes = 0;

    auto emitProgress = [&](bool force) {
        if (!onProgress) {
            return;
        }
        const auto now = std::chrono::steady_clock::now();
        const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                   now - lastEmitTime).count();
        const std::uintmax_t bytesSinceEmit = progress.bytesCopied - lastEmitBytes;
        if (!force && elapsedMs < kCoalesceTime.count()
            && bytesSinceEmit < kCoalesceBytes) {
            return;
        }

        const auto totalElapsed = std::chrono::duration_cast<std::chrono::duration<double>>(
                                      now - startTime).count();
        if (totalElapsed > 0.0) {
            progress.bytesPerSecond = static_cast<double>(progress.bytesCopied) / totalElapsed;
        } else {
            progress.bytesPerSecond = 0.0;
        }
        if (progress.bytesPerSecond > 0.0 && progress.bytesTotal > progress.bytesCopied) {
            progress.etaSeconds = static_cast<double>(progress.bytesTotal - progress.bytesCopied)
                                  / progress.bytesPerSecond;
        } else {
            progress.etaSeconds = 0.0;
        }

        lastEmitTime = now;
        lastEmitBytes = progress.bytesCopied;
        onProgress(progress);
    };

    emitProgress(true);

    std::vector<std::filesystem::path> createdPaths;
    std::size_t currentSeriesIndex = static_cast<std::size_t>(-1);
    std::size_t seriesCompleted = 0;
    std::size_t filesCopied = 0;
    std::uintmax_t bytesCopied = 0;

    for (const auto& pf : pending) {
        if (cancel && cancel->load()) {
            cleanupCopied(createdPaths);
            return CopyStatus::Cancelled;
        }

        if (pf.seriesIndex != currentSeriesIndex) {
            if (currentSeriesIndex != static_cast<std::size_t>(-1)) {
                ++seriesCompleted;
            }
            currentSeriesIndex = pf.seriesIndex;
            progress.currentSeries = pf.seriesName;
            progress.seriesCompleted = seriesCompleted;
        }

        std::error_code ec;
        const auto destDir = pf.dest.parent_path();
        std::filesystem::create_directories(destDir, ec);
        if (ec) {
            progress.lastErrorPath = destDir;
            progress.lastError = ec.message();
            emitProgress(true);
            cleanupCopied(createdPaths);
            return classifyError(ec);
        }

        const auto seriesDest = destination / pf.seriesName;
        if (std::find(createdPaths.begin(), createdPaths.end(), seriesDest) == createdPaths.end()) {
            createdPaths.push_back(seriesDest);
        }

        progress.currentFile = pf.dest.filename().string();

        emitProgress(true);

        if (std::filesystem::exists(pf.dest, ec) && !ec) {
            bool overwrite = onOverwrite ? onOverwrite(pf.dest) : false;
            if (!overwrite) {
                ++filesCopied;
                bytesCopied += pf.size;
                progress.filesCopied = filesCopied;
                progress.bytesCopied = bytesCopied;
                emitProgress(true);
                continue;
            }
            std::filesystem::remove(pf.dest, ec);
            ec.clear();
        }

        std::ifstream in(pf.source, std::ios::binary);
        if (!in) {
            const int err = errno;
            progress.lastErrorPath = pf.source;
            progress.lastError = std::strerror(err);
            emitProgress(true);
            cleanupCopied(createdPaths);
            return classifyErrno(err);
        }

        std::ofstream out(pf.dest, std::ios::binary | std::ios::trunc);
        if (!out) {
            const int err = errno;
            in.close();
            progress.lastErrorPath = pf.dest;
            progress.lastError = std::strerror(err);
            emitProgress(true);
            cleanupCopied(createdPaths);
            return classifyErrno(err);
        }

        std::vector<char> buffer(kChunkSize);
        bool cancelledMidFile = false;
        while (in) {
            if (cancel && cancel->load()) {
                cancelledMidFile = true;
                break;
            }
            in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
            const auto readBytes = in.gcount();
            if (readBytes <= 0) {
                break;
            }
            out.write(buffer.data(), readBytes);
            if (!out) {
                const int err = errno;
                in.close();
                out.close();
                progress.lastErrorPath = pf.dest;
                progress.lastError = std::strerror(err);
                emitProgress(true);
                cleanupCopied(createdPaths);
                return classifyErrno(err);
            }
            bytesCopied += static_cast<std::uintmax_t>(readBytes);
            progress.bytesCopied = bytesCopied;
            emitProgress(false);
        }

        in.close();
        out.close();

        if (cancelledMidFile) {
            cleanupCopied(createdPaths);
            return CopyStatus::Cancelled;
        }

        ++filesCopied;
        progress.filesCopied = filesCopied;
        emitProgress(true);
    }

    if (currentSeriesIndex != static_cast<std::size_t>(-1)) {
        ++seriesCompleted;
    }
    progress.seriesCompleted = seriesCompleted;
    emitProgress(true);

    return CopyStatus::Completed;
}

} // namespace mediateca::core