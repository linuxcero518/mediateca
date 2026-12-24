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
        oss << bytes << ' ' << units[idx];
    } else {
        oss << std::fixed << std::setprecision(1) << value << ' ' << units[idx];
    }
    return oss.str();
}

std::string formatPrice(double price, const std::string& currency)
{
    std::ostringstream oss;
    oss << currency;

    // Round to 2 decimals with a small epsilon to avoid binary floating-point
    // surprises (e.g. 15.555 stored as 15.554999...).
    const double rounded = std::round(price * 100.0 + 1e-9) / 100.0;
    const double roundedInt = std::round(rounded);
    if (std::fabs(rounded - roundedInt) < 1e-9) {
        oss << static_cast<long long>(roundedInt);
    } else {
        oss << std::fixed << std::setprecision(2) << rounded;
    }
    return oss.str();
}

} // namespace mediateca::util
