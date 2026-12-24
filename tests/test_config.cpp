#include <catch2/catch.hpp>

#include <filesystem>
#include <fstream>

#include "app/Config.hpp"

using namespace mediateca::app;

namespace {

std::filesystem::path tempConfigPath(const std::string& name)
{
    return std::filesystem::path(MEDIATECA_TEST_TMP_DIR) / ("tmp_cfg_" + name + ".json");
}

} // namespace

TEST_CASE("Config default is invalid (no roots, no prices)", "[config]")
{
    Config cfg;
    REQUIRE_FALSE(cfg.isValid());
}

TEST_CASE("Config isValid checks roots and price table", "[config]")
{
    Config cfg;
    cfg.roots = {"/tmp"};
    cfg.priceTable = {{1, 15.0}, {4, 40.0}};
    REQUIRE(cfg.isValid());

    cfg.roots.clear();
    REQUIRE_FALSE(cfg.isValid());

    cfg.roots = {"/tmp"};
    cfg.priceTable = {{4, 40.0}, {1, 15.0}}; // unsorted
    REQUIRE_FALSE(cfg.isValid());
}

TEST_CASE("Config normalize sorts and deduplicates prices", "[config]")
{
    Config cfg;
    cfg.priceTable = {{4, 40.0}, {1, 15.0}, {1, 99.0}, {8, 60.0}};
    cfg.normalize();
    REQUIRE(cfg.priceTable.size() == 3);
    REQUIRE(cfg.priceTable[0].gb == 1);
    REQUIRE(cfg.priceTable[1].gb == 4);
    REQUIRE(cfg.priceTable[2].gb == 8);
}

TEST_CASE("Config save and load roundtrip", "[config]")
{
    const auto path = tempConfigPath("roundtrip");
    std::error_code ec;
    std::filesystem::remove(path, ec);

    Config cfg;
    cfg.roots = {"/tmp/a", "/tmp/b"};
    cfg.currency = "€";
    cfg.priceTable = {{1, 15.0}, {4, 40.0}};
    cfg.window.width = 800;
    cfg.window.height = 600;
    cfg.window.maximized = true;
    cfg.language = "es";

    REQUIRE(cfg.saveTo(path));

    auto loaded = Config::loadFrom(path);
    REQUIRE(loaded.has_value());
    REQUIRE(loaded->roots.size() == 2);
    REQUIRE(loaded->currency == "€");
    REQUIRE(loaded->priceTable.size() == 2);
    REQUIRE(loaded->window.width == 800);
    REQUIRE(loaded->window.height == 600);
    REQUIRE(loaded->window.maximized == true);
    REQUIRE(loaded->language == "es");
}
