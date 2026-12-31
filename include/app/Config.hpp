#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mediateca::app {

struct PriceEntry {
    std::uint64_t gb = 0;
    double price = 0.0;
};

struct WindowConfig {
    int width = 900;
    int height = 480;
    bool maximized = false;
};

class Config {
public:
    static Config loadDefault();
    static std::optional<Config> loadFrom(const std::filesystem::path& path);

    bool saveDefault() const;
    bool saveTo(const std::filesystem::path& path) const;

    static std::filesystem::path defaultPath();

    std::vector<std::filesystem::path> roots;
    std::string currency = "$";
    std::vector<PriceEntry> priceTable;
    double minPrice = 0.0; // Price for sizes below the first table entry (0 = use first entry)
    WindowConfig window;
    std::string language = "system";

    bool isValid() const;
    void normalize();
};

} // namespace mediateca::app