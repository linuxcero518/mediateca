#include <catch2/catch.hpp>

#include <filesystem>
#include <fstream>

#include "core/Thumbnailer.hpp"

using namespace mediateca::core;

namespace {

// Generates a short test video using GStreamer's videotestsrc if available.
std::filesystem::path makeTestVideo(const std::string& name)
{
    const auto path = std::filesystem::path(MEDIATECA_TEST_TMP_DIR) / ("tmp_thumb_" + name + ".mp4");
    std::error_code ec;
    std::filesystem::remove(path, ec);

    const std::string cmd =
        "gst-launch-1.0 -q videotestsrc num-buffers=30 ! "
        "video/x-raw,width=320,height=240 ! "
        "videoconvert ! x264enc ! mp4mux ! filesink location=" + path.string() + " 2>/dev/null";
    const int rc = std::system(cmd.c_str());
    if (rc != 0) {
        return {};
    }
    return path;
}

} // namespace

TEST_CASE("Thumbnailer generates a pixbuf from a valid video", "[thumbnail]")
{
    const auto video = makeTestVideo("valid");
    if (video.empty() || !std::filesystem::exists(video)) {
        WARN("Skipping: could not generate test video with gst-launch-1.0");
        return;
    }

    const auto thumb = Thumbnailer::generate(video, 64);
    REQUIRE(thumb.has_value());
    REQUIRE((*thumb)->get_width() <= 64);
    REQUIRE((*thumb)->get_height() <= 64);
}

TEST_CASE("Thumbnailer returns nullopt for nonexistent file", "[thumbnail]")
{
    const auto thumb = Thumbnailer::generate("/nonexistent/video.mp4", 64);
    REQUIRE_FALSE(thumb.has_value());
}
