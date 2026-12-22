#include "core/Scanner.hpp"

#include <system_error>

#include "util/Files.hpp"

namespace mediateca::core {

namespace {

// Returns true if `dir` contains at least one video file directly (not in
// subdirectories). Also accumulates the total size of the whole subtree
// (all files) into `outSize`.
bool dirHasDirectVideoAndSize(const std::filesystem::path& dir,
                              std::uintmax_t* outSize,
                              const std::atomic<bool>* cancel)
{
    std::error_code ec;
    bool hasVideo = false;

    if (!std::filesystem::is_directory(dir, ec) || ec) {
        return false;
    }

    // First pass: check direct videos and accumulate subtree size.
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             dir, std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (ec) {
            break;
        }
        if (cancel && cancel->load()) {
            break;
        }

        if (entry.is_regular_file(ec) && !ec) {
            if (outSize) {
                *outSize += entry.file_size(ec);
                if (ec) {
                    ec.clear();
                }
            }
            // Only count direct children for the "is this a series" check.
            if (!hasVideo && entry.path().parent_path() == dir
                && util::isVideoFile(entry.path())) {
                hasVideo = true;
            }
        }
    }

    return hasVideo;
}

} // namespace

std::vector<model::Series> Scanner::scan(
    const std::vector<std::filesystem::path>& roots,
    const std::atomic<bool>* cancel,
    const ProgressCallback& onFound) const
{
    std::vector<model::Series> out;
    for (const auto& root : roots) {
        if (cancel && cancel->load()) {
            break;
        }
        scanRoot(root, out, cancel, onFound);
    }
    return out;
}

void Scanner::scanRoot(const std::filesystem::path& root,
                       std::vector<model::Series>& out,
                       const std::atomic<bool>* cancel,
                       const ProgressCallback& onFound) const
{
    std::error_code ec;
    if (!std::filesystem::is_directory(root, ec) || ec) {
        return;
    }

    // Collect all directories (including root).
    std::vector<std::filesystem::path> dirs;
    dirs.push_back(root);
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             root, std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (ec) {
            break;
        }
        if (cancel && cancel->load()) {
            return;
        }
        if (entry.is_directory(ec) && !ec) {
            dirs.push_back(entry.path());
        }
    }

    // For each directory, check if it has videos directly. If so, it is a
    // series, and its size is the total size of its subtree.
    for (const auto& dir : dirs) {
        if (cancel && cancel->load()) {
            return;
        }

        std::uintmax_t size = 0;
        if (!dirHasDirectVideoAndSize(dir, &size, cancel)) {
            continue;
        }

        model::Series s;
        s.name = dir.filename().string();
        s.path = util::canonicalPath(dir);
        s.sizeBytes = size;
        s.synopsis = util::findSynopsis(dir);
        s.cover = util::findCover(dir);

        out.push_back(std::move(s));
        if (onFound) {
            onFound(out.back());
        }
    }
}

} // namespace mediateca::core
