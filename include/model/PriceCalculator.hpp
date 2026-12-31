#pragma once

#include <cstdint>
#include <vector>

#include "app/Config.hpp"

namespace mediateca::model {

class PriceCalculator {
public:
    PriceCalculator(std::vector<app::PriceEntry> table, double minPrice = 0.0);

    double priceForBytes(std::uintmax_t bytes) const;
    double priceForGb(std::uint64_t gb) const;

private:
    std::vector<app::PriceEntry> table_;
    double minPrice_ = 0.0;
};

} // namespace mediateca::model