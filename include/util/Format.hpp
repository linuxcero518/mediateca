#pragma once

#include <cstdint>
#include <string>

namespace mediateca::util {

// Formats a size in bytes into a human-readable string (base 1024).
// Examples: 0 -> "0 B", 1536 -> "1.5 KB", 1073741824 -> "1.0 GB".
std::string formatSize(std::uintmax_t bytes);

// Formats a numeric price with the given currency symbol.
// Examples: (115, "$") -> "$115", (15.5, "€") -> "€15.50".
std::string formatPrice(double price, const std::string& currency);

} // namespace mediateca::util
