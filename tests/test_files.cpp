#include <catch2/catch.hpp>

#include <filesystem>
#include <fstream>

#include "util/Files.hpp"

using namespace mediateca::util;

namespace {

std::filesystem::path makeTempDir(const std::string& name)
{
    const auto dir = std::filesystem::path(MEDIATECA_TEST_TMP_DIR) / ("tmp_" + name);
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir, ec);
    return dir;
}

void touchFile(const std::filesystem::path& p)
{
    std::ofstream out(p);
    out << "x";
}

} // namespace

TEST_CASE("isVideoFile recognizes common video extensions", "[files]")
{
    REQUIRE(isVideoFile("movie.mp4"));
    REQUIRE(isVideoFile("movie.MKV"));
    REQUIRE(isVideoFile("movie.avi"));
    REQUIRE(isVideoFile("movie.mov"));
    REQUIRE_FALSE(isVideoFile("movie.txt"));
    REQUIRE_FALSE(isVideoFile("movie.jpg"));
    REQUIRE_FALSE(isVideoFile("noextension"));
}

TEST_CASE("findSynopsis finds synopsis file", "[files]")
{
    const auto dir = makeTempDir("synopsis");
    touchFile(dir / "synopsis.txt");
    const auto found = findSynopsis(dir);
    REQUIRE(found.has_value());
    REQUIRE(found->filename() == "synopsis.txt");
}

TEST_CASE("findSynopsis returns nullopt when missing", "[files]")
{
    const auto dir = makeTempDir("nosynopsis");
    touchFile(dir / "video.mp4");
    REQUIRE_FALSE(findSynopsis(dir).has_value());
}

TEST_CASE("findCover finds cover image", "[files]")
{
    const auto dir = makeTempDir("cover");
    touchFile(dir / "cover.jpg");
    const auto found = findCover(dir);
    REQUIRE(found.has_value());
    REQUIRE(found->filename() == "cover.jpg");
}

TEST_CASE("canonicalPath resolves existing paths", "[files]")
{
    const auto dir = makeTempDir("canonical");
    const auto canonical = canonicalPath(dir);
    REQUIRE(std::filesystem::exists(canonical));
    REQUIRE(canonical == std::filesystem::canonical(dir));
}
