#include <catch2/catch.hpp>

#include <filesystem>

#include "core/Devices.hpp"

using namespace mediateca::core;

namespace {

std::filesystem::path makeTempDir(const std::string& name)
{
    const auto dir = std::filesystem::path(MEDIATECA_TEST_TMP_DIR) / ("tmp_dev_" + name);
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir, ec);
    return dir;
}

} // namespace

TEST_CASE("freeSpaceAt returns positive value for existing directory", "[devices]")
{
    const auto dir = makeTempDir("freespace");
    const auto free = freeSpaceAt(dir);
    REQUIRE(free > 0);
}

TEST_CASE("totalSpaceAt returns positive value for existing directory", "[devices]")
{
    const auto dir = makeTempDir("totalspace");
    const auto total = totalSpaceAt(dir);
    REQUIRE(total > 0);
}

TEST_CASE("freeSpaceAt returns 0 for nonexistent path", "[devices]")
{
    const auto free = freeSpaceAt("/nonexistent/path/for/mediateca/test");
    REQUIRE(free == 0);
}

TEST_CASE("totalSpaceAt returns 0 for nonexistent path", "[devices]")
{
    const auto total = totalSpaceAt("/nonexistent/path/for/mediateca/test");
    REQUIRE(total == 0);
}

TEST_CASE("listRemovableDevices returns devices with coherent sizes", "[devices]")
{
    const auto devices = listRemovableDevices();
    for (const auto& dev : devices) {
        REQUIRE(!dev.mountPoint.empty());
        REQUIRE(dev.totalBytes >= dev.freeBytes);
    }
}

TEST_CASE("listRemovableDevices only returns mounts under media or mnt", "[devices]")
{
    const auto devices = listRemovableDevices();
    for (const auto& dev : devices) {
        const auto mp = dev.mountPoint.string();
        const bool underMedia = mp.find("/media/") != std::string::npos;
        const bool underRunMedia = mp.find("/run/media/") != std::string::npos;
        const bool underMnt = mp.find("/mnt/") != std::string::npos;
        REQUIRE((underMedia || underRunMedia || underMnt));
    }
}