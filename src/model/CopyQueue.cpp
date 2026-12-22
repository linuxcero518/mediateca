#include "model/CopyQueue.hpp"

#include <algorithm>

namespace mediateca::model {

bool QueueFile::sameFileAs(const QueueFile& other) const
{
    return name == other.name
        && sizeBytes == other.sizeBytes
        && path == other.path;
}

std::uintmax_t QueueItem::totalBytes() const
{
    std::uintmax_t total = 0;
    for (const auto& f : files) {
        total += f.sizeBytes;
    }
    return total;
}

int CopyQueue::findItemIndex(const std::filesystem::path& seriesPath) const
{
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].seriesPath == seriesPath) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool CopyQueue::contains(const QueueFile& file) const
{
    for (const auto& item : items_) {
        for (const auto& f : item.files) {
            if (f.sameFileAs(file)) {
                return true;
            }
        }
    }
    return false;
}

bool CopyQueue::addFile(const std::string& seriesName,
                        const std::filesystem::path& seriesPath,
                        const QueueFile& file)
{
    if (contains(file)) {
        return false;
    }

    int idx = findItemIndex(seriesPath);
    if (idx < 0) {
        QueueItem item;
        item.seriesName = seriesName;
        item.seriesPath = seriesPath;
        item.files.push_back(file);
        items_.push_back(std::move(item));
    } else {
        items_[static_cast<std::size_t>(idx)].files.push_back(file);
    }
    return true;
}

std::vector<QueueFile> CopyQueue::addFiles(
    const std::string& seriesName,
    const std::filesystem::path& seriesPath,
    const std::vector<QueueFile>& files)
{
    std::vector<QueueFile> added;
    for (const auto& f : files) {
        if (addFile(seriesName, seriesPath, f)) {
            added.push_back(f);
        }
    }
    return added;
}

bool CopyQueue::removeFile(const QueueFile& file)
{
    for (std::size_t i = 0; i < items_.size(); ++i) {
        auto& files = items_[i].files;
        auto it = std::find_if(files.begin(), files.end(),
                               [&](const QueueFile& f) { return f.sameFileAs(file); });
        if (it != files.end()) {
            files.erase(it);
            // Also drop it from the excluded list if present.
            excluded_.erase(
                std::remove_if(excluded_.begin(), excluded_.end(),
                               [&](const QueueFile& e) { return e.sameFileAs(file); }),
                excluded_.end());
            if (items_[i].files.empty()) {
                items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(i));
            }
            return true;
        }
    }
    return false;
}

bool CopyQueue::removeItem(std::size_t index)
{
    if (index >= items_.size()) {
        return false;
    }
    // Drop any excluded entries belonging to this item.
    for (const auto& f : items_[index].files) {
        excluded_.erase(
            std::remove_if(excluded_.begin(), excluded_.end(),
                           [&](const QueueFile& e) { return e.sameFileAs(f); }),
            excluded_.end());
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

std::size_t CopyQueue::removeExcluded()
{
    std::size_t removed = 0;
    for (auto it = items_.begin(); it != items_.end(); ) {
        auto& files = it->files;
        const auto before = files.size();
        files.erase(std::remove_if(files.begin(), files.end(),
                                   [&](const QueueFile& f) { return isExcluded(f); }),
                    files.end());
        removed += before - files.size();

        if (files.empty()) {
            it = items_.erase(it);
        } else {
            ++it;
        }
    }
    excluded_.clear();
    return removed;
}

void CopyQueue::clear()
{
    items_.clear();
    excluded_.clear();
}

void CopyQueue::setExcluded(const QueueFile& file, bool excluded)
{
    if (!contains(file)) {
        return;
    }
    if (excluded) {
        if (!isExcluded(file)) {
            excluded_.push_back(file);
        }
    } else {
        excluded_.erase(
            std::remove_if(excluded_.begin(), excluded_.end(),
                           [&](const QueueFile& e) { return e.sameFileAs(file); }),
            excluded_.end());
    }
}

bool CopyQueue::isExcluded(const QueueFile& file) const
{
    return std::any_of(excluded_.begin(), excluded_.end(),
                       [&](const QueueFile& e) { return e.sameFileAs(file); });
}

std::uintmax_t CopyQueue::totalBytes() const
{
    std::uintmax_t total = 0;
    for (const auto& item : items_) {
        for (const auto& f : item.files) {
            if (!isExcluded(f)) {
                total += f.sizeBytes;
            }
        }
    }
    return total;
}

std::size_t CopyQueue::totalFileCount() const
{
    std::size_t count = 0;
    for (const auto& item : items_) {
        for (const auto& f : item.files) {
            if (!isExcluded(f)) {
                ++count;
            }
        }
    }
    return count;
}

} // namespace mediateca::model
