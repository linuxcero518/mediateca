#include "core/ThumbnailCache.hpp"

namespace mediateca::core {

ThumbnailCache& ThumbnailCache::instance()
{
    static ThumbnailCache cache;
    return cache;
}

std::optional<Glib::RefPtr<Gdk::Pixbuf>>
ThumbnailCache::get(const std::filesystem::path& path) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    const auto key = path.string();
    auto it = thumbs_.find(key);
    if (it != thumbs_.end()) {
        return it->second;
    }
    return std::nullopt;
}

void ThumbnailCache::put(const std::filesystem::path& path,
                         const Glib::RefPtr<Gdk::Pixbuf>& pixbuf)
{
    std::lock_guard<std::mutex> lock(mutex_);
    thumbs_[path.string()] = pixbuf;
    failed_.erase(path.string());
}

void ThumbnailCache::markFailed(const std::filesystem::path& path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    failed_[path.string()] = true;
}

bool ThumbnailCache::isFailed(const std::filesystem::path& path) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return failed_.count(path.string()) > 0;
}

void ThumbnailCache::clear()
{
    std::lock_guard<std::mutex> lock(mutex_);
    thumbs_.clear();
    failed_.clear();
}

} // namespace mediateca::core
