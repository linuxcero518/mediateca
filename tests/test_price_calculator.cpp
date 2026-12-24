#include <catch2/catch.hpp>

#include "model/PriceCalculator.hpp"

using namespace mediateca::model;
using namespace mediateca::app;

namespace {

PriceCalculator makeCalculator()
{
    return PriceCalculator({
        {1, 15.0}, {4, 40.0}, {8, 60.0}, {16, 100.0}
    });
}

} // namespace

TEST_CASE("PriceCalculator returns 0 for 0 bytes", "[price]")
{
    const auto calc = makeCalculator();
    REQUIRE(calc.priceForBytes(0) == Approx(0.0));
}

TEST_CASE("PriceCalculator charges minimum for sizes below the first entry", "[price]")
{
    const auto calc = makeCalculator();
    // 0.3 GB rounds up to 1 GB, which is the first entry.
    constexpr std::uintmax_t bytes = 300ULL * 1024ULL * 1024ULL;
    REQUIRE(calc.priceForBytes(bytes) == Approx(15.0));
}

TEST_CASE("PriceCalculator rounds up to whole GB", "[price]")
{
    const auto calc = makeCalculator();
    // 4.7 GB rounds up to 5 GB = 4 + 1 = 40 + 15 = 55.
    constexpr std::uintmax_t bytes = static_cast<std::uintmax_t>(4.7 * 1024.0 * 1024.0 * 1024.0);
    REQUIRE(calc.priceForBytes(bytes) == Approx(55.0));
}

TEST_CASE("PriceCalculator greedy decomposition", "[price]")
{
    const auto calc = makeCalculator();
    // 10 GB = 8 + 1 + 1 = 60 + 15 + 15 = 90.
    REQUIRE(calc.priceForGb(10) == Approx(90.0));
    // 17 GB = 16 + 1 = 100 + 15 = 115.
    REQUIRE(calc.priceForGb(17) == Approx(115.0));
    // 16 GB = 100.
    REQUIRE(calc.priceForGb(16) == Approx(100.0));
    // 4 GB = 40.
    REQUIRE(calc.priceForGb(4) == Approx(40.0));
}

TEST_CASE("PriceCalculator handles empty table", "[price]")
{
    const PriceCalculator calc(std::vector<PriceEntry>{});
    REQUIRE(calc.priceForBytes(1024ULL * 1024ULL * 1024ULL) == Approx(0.0));
    REQUIRE(calc.priceForGb(5) == Approx(0.0));
}

TEST_CASE("PriceCalculator handles unsorted and duplicate entries", "[price]")
{
    const PriceCalculator calc({
        {4, 40.0}, {1, 15.0}, {1, 99.0}, {8, 60.0}
    });
    // Sorted: 1->15, 4->40, 8->60 (duplicate 1 removed).
    REQUIRE(calc.priceForGb(8) == Approx(60.0));
    REQUIRE(calc.priceForGb(4) == Approx(40.0));
}
