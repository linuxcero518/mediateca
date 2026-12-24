#include <catch2/catch.hpp>

#include <filesystem>
#include <fstream>

#include "core/Scanner.hpp"
#include "util/Files.hpp"

using namespace mediateca::core;

namespace {

std::filesystem::path makeTempDir(const std::string& name)
{
    const auto dir = std::filesystem::path(MEDIATECA_TEST_TMP_DIR) / ("tmp_scan_" + name);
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

TEST_CASE("Scanner detects series with direct videos", "[scanner]")
{
    const auto root = makeTempDir("basic");
    const auto series = root / "Serie1";
    std::filesystem::create_directories(series);
    touchFile(series / "video1.mp4");
    touchFile(series / "video2.mp4");
    touchFile(series / "synopsis.txt");

    Scanner scanner;
    const auto result = scanner.scan({root});

    REQUIRE(result.size() == 1);
    REQUIRE(result[0].name == "Serie1");
    REQUIRE(result[0].sizeBytes > 0);
    REQUIRE(result[0].synopsis.has_value());
    REQUIRE(result[0].synopsis->filename() == "synopsis.txt");
}

TEST_CASE("Scanner ignores folders without direct videos", "[scanner]")
{
    const auto root = makeTempDir("nested");
    const auto series = root / "Serie1" / "S1";
    std::filesystem::create_directories(series);
    touchFile(series / "video1.mp4");

    Scanner scanner;
    const auto result = scanner.scan({root});

    // "Serie1" has no direct videos, "S1" does.
    REQUIRE(result.size() == 1);
    REQUIRE(result[0].name == "S1");
}

TEST_CASE("Scanner deduplicates nested roots by canonical path", "[scanner]")
{
    const auto outer = makeTempDir("dedup_outer");
    const auto inner = outer / "Serie1";
    std::filesystem::create_directories(inner);
    touchFile(inner / "video1.mp4");

    Scanner scanner;
    const auto result = scanner.scan({outer, inner});

    REQUIRE(result.size() == 1);
    REQUIRE(result[0].name == "Serie1");
}

TEST_CASE("Scanner respects cancel flag", "[scanner]")
{
    const auto root = makeTempDir("cancel");
    std::filesystem::create_directories(root / "Serie1");
    touchFile(root / "Serie1" / "video1.mp4");

    std::atomic<bool> cancel{true};
    Scanner scanner;
    const auto result = scanner.scan({root}, &cancel);

    REQUIRE(result.empty());
}
