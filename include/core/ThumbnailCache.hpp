#pragma once

#include <gdkmm/pixbuf.h>
#include <glibmm/refptr.h>

#include <filesystem>
#include <map>
#include <mutex>
#include <optional>

namespace mediateca::core {

class ThumbnailCache {
public:
    static ThumbnailCache& instance();

    std::optional<Glib::RefPtr<Gdk::Pixbuf>> get(const std::filesystem::path& path) const;
    void put(const std::filesystem::path& path, const Glib::RefPtr<Gdk::Pixbuf>& pixbuf);
    void markFailed(const std::filesystem::path& path);
    bool isFailed(const std::filesystem::path& path) const;
    void clear();

private:
    ThumbnailCache() = default;

    mutable std::mutex mutex_;
    std::map<std::string, Glib::RefPtr<Gdk::Pixbuf>> thumbs_;
    std::map<std::string, bool> failed_;
};

} // namespace mediateca::core
