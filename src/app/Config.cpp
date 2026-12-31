#include "app/Config.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <system_error>

#include <nlohmann/json.hpp>

namespace mediateca::app {

namespace {

using nlohmann::json;

#if !defined(MEDIATECA_RUN_IN_PLACE)
std::string env(const char* name)
{
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}
#endif

#if defined(MEDIATECA_RUN_IN_PLACE)
std::filesystem::path executableDir()
{
    std::error_code ec;
    auto p = std::filesystem::canonical("/proc/self/exe", ec);
    if (!ec) {
        return p.parent_path();
    }
    return std::filesystem::current_path();
}
#endif

} // namespace

std::filesystem::path Config::defaultPath()
{
#if defined(MEDIATECA_RUN_IN_PLACE)
    return executableDir() / ".." / "share" / "mediateca" / "config.json";
#else
#if defined(_WIN32)
    const std::string appData = env("APPDATA");
    if (!appData.empty()) {
        return std::filesystem::path(appData) / "mediateca" / "config.json";
    }
    return std::filesystem::path("mediateca") / "config.json";
#else
    const std::string xdg = env("XDG_CONFIG_HOME");
    if (!xdg.empty()) {
        return std::filesystem::path(xdg) / "mediateca" / "config.json";
    }
    const std::string home = env("HOME");
    if (!home.empty()) {
        return std::filesystem::path(home) / ".config" / "mediateca" / "config.json";
    }
    return std::filesystem::path("mediateca") / "config.json";
#endif
#endif
}

Config Config::loadDefault()
{
    const auto path = defaultPath();
    auto loaded = loadFrom(path);
    if (loaded) {
        return *loaded;
    }
    return Config{};
}

std::optional<Config> Config::loadFrom(const std::filesystem::path& path)
{
    std::ifstream in(path);
    if (!in) {
        return std::nullopt;
    }

    json j;
    try {
        in >> j;
    } catch (const std::exception&) {
        return std::nullopt;
    }

    if (!j.is_object()) {
        return std::nullopt;
    }

    Config cfg;

    if (j.contains("roots") && j["roots"].is_array()) {
        for (const auto& r : j["roots"]) {
            if (r.is_string()) {
                cfg.roots.emplace_back(r.get<std::string>());
            }
        }
    }

    if (j.contains("currency") && j["currency"].is_string()) {
        cfg.currency = j["currency"].get<std::string>();
    }

    if (j.contains("price_table") && j["price_table"].is_array()) {
        for (const auto& e : j["price_table"]) {
            if (e.is_object() && e.contains("gb") && e.contains("price")
                && e["gb"].is_number_unsigned() && e["price"].is_number()) {
                PriceEntry entry;
                entry.gb = e["gb"].get<std::uint64_t>();
                entry.price = e["price"].get<double>();
                cfg.priceTable.push_back(entry);
            }
        }
    }

    if (j.contains("min_price") && j["min_price"].is_number()) {
        cfg.minPrice = j["min_price"].get<double>();
    }

    if (j.contains("window") && j["window"].is_object()) {
        const auto& w = j["window"];
        if (w.contains("width") && w["width"].is_number_integer()) {
            cfg.window.width = w["width"].get<int>();
        }
        if (w.contains("height") && w["height"].is_number_integer()) {
            cfg.window.height = w["height"].get<int>();
        }
        if (w.contains("maximized") && w["maximized"].is_boolean()) {
            cfg.window.maximized = w["maximized"].get<bool>();
        }
    }

    if (j.contains("language") && j["language"].is_string()) {
        cfg.language = j["language"].get<std::string>();
    }

    return cfg;
}

bool Config::saveDefault() const
{
    return saveTo(defaultPath());
}

bool Config::saveTo(const std::filesystem::path& path) const
{
    std::error_code ec;
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            return false;
        }
    }

    json j;
    j["roots"] = json::array();
    for (const auto& r : roots) {
        j["roots"].push_back(r.string());
    }
    j["currency"] = currency;
    j["price_table"] = json::array();
    for (const auto& e : priceTable) {
        j["price_table"].push_back(json{{"gb", e.gb}, {"price", e.price}});
    }
    j["min_price"] = minPrice;
    j["window"] = json{
        {"width", window.width},
        {"height", window.height},
        {"maximized", window.maximized}
    };
    j["language"] = language;

    std::ofstream out(path);
    if (!out) {
        return false;
    }
    out << j.dump(2);
    return out.good();
}

bool Config::isValid() const
{
    if (roots.empty() || priceTable.empty()) {
        return false;
    }

    std::uint64_t prevGb = 0;
    bool first = true;
    for (const auto& e : priceTable) {
        if (e.gb == 0 || e.price < 0.0) {
            return false;
        }
        if (!first && e.gb <= prevGb) {
            return false;
        }
        prevGb = e.gb;
        first = false;
    }
    return true;
}

void Config::normalize()
{
    std::sort(priceTable.begin(), priceTable.end(),
              [](const PriceEntry& a, const PriceEntry& b) { return a.gb < b.gb; });

    std::vector<PriceEntry> unique;
    unique.reserve(priceTable.size());
    for (const auto& e : priceTable) {
        if (unique.empty() || unique.back().gb != e.gb) {
            unique.push_back(e);
        }
    }
    priceTable = std::move(unique);
}

} // namespace mediateca::app