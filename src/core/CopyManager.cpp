#include "core/CopyManager.hpp"

#include <algorithm>
#include <system_error>

namespace mediateca::core {

namespace {

void cleanupCopied(const std::vector<std::filesystem::path>& createdPaths)
{
    std::error_code ec;
    for (auto it = createdPaths.rbegin(); it != createdPaths.rend(); ++it) {
        std::filesystem::remove_all(*it, ec);
        ec.clear();
    }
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

    if (onProgress) {
        onProgress(progress);
    }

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
            cleanupCopied(createdPaths);
            return CopyStatus::Error;
        }

        const auto seriesDest = destination / pf.seriesName;
        if (std::find(createdPaths.begin(), createdPaths.end(), seriesDest) == createdPaths.end()) {
            createdPaths.push_back(seriesDest);
        }

        progress.currentFile = pf.dest.filename().string();

        // Report the current file BEFORE copying so the UI shows it while
        // the copy is in progress.
        if (onProgress) {
            onProgress(progress);
        }

        if (std::filesystem::exists(pf.dest, ec) && !ec) {
            bool overwrite = onOverwrite ? onOverwrite(pf.dest) : false;
            if (!overwrite) {
                ++filesCopied;
                bytesCopied += pf.size;
                progress.filesCopied = filesCopied;
                progress.bytesCopied = bytesCopied;
                if (onProgress) {
                    onProgress(progress);
                }
                continue;
            }
            std::filesystem::remove(pf.dest, ec);
            ec.clear();
        }

        std::filesystem::copy_file(pf.source, pf.dest,
                                   std::filesystem::copy_options::overwrite_existing,
                                   ec);
        if (ec) {
            cleanupCopied(createdPaths);
            return CopyStatus::Error;
        }

        ++filesCopied;
        bytesCopied += pf.size;
        progress.filesCopied = filesCopied;
        progress.bytesCopied = bytesCopied;

        if (onProgress) {
            onProgress(progress);
        }
    }

    if (currentSeriesIndex != static_cast<std::size_t>(-1)) {
        ++seriesCompleted;
    }
    progress.seriesCompleted = seriesCompleted;
    if (onProgress) {
        onProgress(progress);
    }

    return CopyStatus::Completed;
}

} // namespace mediateca::core
