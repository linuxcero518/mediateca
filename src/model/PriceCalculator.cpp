#include "model/PriceCalculator.hpp"

#include <algorithm>

namespace mediateca::model {

namespace {

constexpr std::uintmax_t kBytesPerGb = 1024ULL * 1024ULL * 1024ULL;

// Rounds `bytes` up to a whole number of gigabytes.
std::uint64_t bytesToRoundedGb(std::uintmax_t bytes)
{
    if (bytes == 0) {
        return 0;
    }
    return static_cast<std::uint64_t>((bytes + kBytesPerGb - 1) / kBytesPerGb);
}

} // namespace

PriceCalculator::PriceCalculator(std::vector<app::PriceEntry> table)
    : table_(std::move(table))
{
    std::sort(table_.begin(), table_.end(),
              [](const app::PriceEntry& a, const app::PriceEntry& b) {
                  return a.gb < b.gb;
              });

    // Remove duplicates by gb, keeping the first occurrence.
    std::vector<app::PriceEntry> unique;
    unique.reserve(table_.size());
    for (const auto& e : table_) {
        if (unique.empty() || unique.back().gb != e.gb) {
            unique.push_back(e);
        }
    }
    table_ = std::move(unique);
}

double PriceCalculator::priceForBytes(std::uintmax_t bytes) const
{
    return priceForGb(bytesToRoundedGb(bytes));
}

double PriceCalculator::priceForGb(std::uint64_t gb) const
{
    if (table_.empty() || gb == 0) {
        return 0.0;
    }

    // If the size is smaller than the first entry, charge the first entry.
    if (gb < table_.front().gb) {
        return table_.front().price;
    }

    double total = 0.0;
    std::uint64_t remaining = gb;

    // Greedy: from the largest entry down to the smallest.
    for (auto it = table_.rbegin(); it != table_.rend(); ++it) {
        if (remaining == 0) {
            break;
        }
        if (it->gb == 0) {
            continue;
        }
        const std::uint64_t times = remaining / it->gb;
        if (times > 0) {
            total += static_cast<double>(times) * it->price;
            remaining -= times * it->gb;
        }
    }

    return total;
}

} // namespace mediateca::model
