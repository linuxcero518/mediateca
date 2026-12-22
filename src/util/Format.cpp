#include "util/Format.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace mediateca::util {

std::string formatSize(std::uintmax_t bytes)
{
    static const char* units[] = {"B", "KB", "MB", "GB", "TB", "PB"};

    if (bytes == 0) {
        return "0 B";
    }

    double value = static_cast<double>(bytes);
    std::size_t idx = 0;
    while (value >= 1024.0 && idx < (sizeof(units) / sizeof(units[0])) - 1) {
        value /= 1024.0;
        ++idx;
    }

    std::ostringstream oss;
    if (idx == 0) {
        // Whole bytes, no decimals.
        oss << bytes << ' ' << units[idx];
    } else {
        // One decimal for the rest of the units.
        oss << std::fixed << std::setprecision(1) << value << ' ' << units[idx];
    }
    return oss.str();
}

std::string formatPrice(double price, const std::string& currency)
{
    std::ostringstream oss;
    oss << currency;

    // If the price is an integer, no decimals; otherwise, two decimals.
    const double rounded = std::round(price);
    if (std::fabs(price - rounded) < 1e-9) {
        oss << static_cast<long long>(rounded);
    } else {
        oss << std::fixed << std::setprecision(2) << price;
    }
    return oss.str();
}

} // namespace mediateca::util
