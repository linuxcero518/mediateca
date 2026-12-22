#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace mediateca::model {

// One file to copy, uniquely identified by name + size + absolute path.
struct QueueFile {
    std::string name;                  // file name (e.g. "video1.mp4")
    std::filesystem::path path;        // absolute path
    std::uintmax_t sizeBytes = 0;      // file size in bytes

    // Duplicate detection key: name + size + absolute path.
    bool sameFileAs(const QueueFile& other) const;
};

// One item in the copy queue: a series and the files selected from it.
struct QueueItem {
    std::string seriesName;            // series folder name
    std::filesystem::path seriesPath;  // series folder absolute path
    std::vector<QueueFile> files;      // files to copy from this series

    // Total size of the files in this item.
    std::uintmax_t totalBytes() const;
};

// The copy queue: a list of items grouped by series.
class CopyQueue {
public:
    // Adds a file to the queue under the given series. If a file with the
    // same name + size + absolute path already exists in the queue, returns
    // false and does not add it. Returns true if added.
    bool addFile(const std::string& seriesName,
                 const std::filesystem::path& seriesPath,
                 const QueueFile& file);

    // Adds several files at once. Returns the list of files that were
    // actually added (skipping duplicates).
    std::vector<QueueFile> addFiles(const std::string& seriesName,
                                    const std::filesystem::path& seriesPath,
                                    const std::vector<QueueFile>& files);

    // Returns true if a file with the same identity is already in the queue.
    bool contains(const QueueFile& file) const;

    // Removes a specific file (by identity) from the queue. If the item
    // becomes empty, the item is removed too. Returns true if removed.
    bool removeFile(const QueueFile& file);

    // Removes a whole item by index. Returns true if removed.
    bool removeItem(std::size_t index);

    // Removes all files marked as excluded (see setExcluded / toggleExcluded).
    // Returns the number of removed files.
    std::size_t removeExcluded();

    // Clears the whole queue.
    void clear();

    // --- Exclusion (checkbox + "Exclude" button in the right panel) ---
    // Marks/unmarks a file as excluded. Excluded files are not copied but
    // stay in the queue until removeExcluded() is called.
    void setExcluded(const QueueFile& file, bool excluded);
    bool isExcluded(const QueueFile& file) const;

    // --- Totals (only non-excluded files count) ---
    std::uintmax_t totalBytes() const;
    std::size_t totalFileCount() const;

    // --- Access ---
    const std::vector<QueueItem>& items() const { return items_; }
    bool empty() const { return items_.empty(); }

private:
    std::vector<QueueItem> items_;
    // Files marked as excluded (by identity). Stored as a parallel list of
    // QueueFile keys; kept simple since the queue is small.
    std::vector<QueueFile> excluded_;

    // Finds the item index for the given series path, or -1.
    int findItemIndex(const std::filesystem::path& seriesPath) const;
};

} // namespace mediateca::model
