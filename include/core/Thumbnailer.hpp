#pragma once

#include <gdkmm/pixbuf.h>
#include <glibmm/refptr.h>

#include <filesystem>
#include <optional>

namespace mediateca::core {

// Generates a thumbnail from a video file using GStreamer.
// Returns std::nullopt if the video cannot be decoded or has no frame.
class Thumbnailer {
public:
    // Initializes GStreamer once. Safe to call multiple times.
    static void init();

    // Generates a thumbnail of `size` (longest side) preserving aspect ratio.
    static std::optional<Glib::RefPtr<Gdk::Pixbuf>>
    generate(const std::filesystem::path& videoPath, int size);
};

} // namespace mediateca::core