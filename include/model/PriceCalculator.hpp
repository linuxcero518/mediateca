#pragma once

#include <cstdint>
#include <vector>

#include "app/Config.hpp"

namespace mediateca::model {

// Computes the price for a given size in bytes using a price table.
// Rules:
//   - Size is rounded up to a whole number of gigabytes (base 1024).
//   - The table must be sorted ascending by gb (Config::normalize()).
//   - Greedy decomposition: take the largest entry that fits, repeat.
//   - If the rounded size is smaller than the first entry's gb, the first
//     entry's price is charged.
class PriceCalculator {
public:
    explicit PriceCalculator(std::vector<app::PriceEntry> table);

    // Returns the price for `bytes`. Returns 0.0 if the table is empty.
    double priceForBytes(std::uintmax_t bytes) const;

    // Returns the price for a whole number of gigabytes.
    double priceForGb(std::uint64_t gb) const;

private:
    std::vector<app::PriceEntry> table_; // sorted ascending by gb
};

} // namespace mediateca::model
