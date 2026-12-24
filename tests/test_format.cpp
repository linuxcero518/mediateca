#include <catch2/catch.hpp>

#include "util/Format.hpp"

using namespace mediateca::util;

TEST_CASE("formatSize handles zero and small values", "[format]")
{
    REQUIRE(formatSize(0) == "0 B");
    REQUIRE(formatSize(1) == "1 B");
    REQUIRE(formatSize(1023) == "1023 B");
}

TEST_CASE("formatSize uses one decimal for larger units", "[format]")
{
    REQUIRE(formatSize(1024) == "1.0 KB");
    REQUIRE(formatSize(1536) == "1.5 KB");
    REQUIRE(formatSize(1024ULL * 1024ULL) == "1.0 MB");
    REQUIRE(formatSize(1024ULL * 1024ULL * 1024ULL) == "1.0 GB");
}

TEST_CASE("formatPrice omits decimals for integers", "[format]")
{
    REQUIRE(formatPrice(115.0, "$") == "$115");
    REQUIRE(formatPrice(0.0, "$") == "$0");
}

TEST_CASE("formatPrice shows two decimals otherwise", "[format]")
{
    REQUIRE(formatPrice(15.5, "€") == "€15.50");
    REQUIRE(formatPrice(15.556, "$") == "$15.56");
}
