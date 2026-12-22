#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace mediateca::model {

// A series is any folder that contains at least one video file
// (directly or in its subtree). The folder name is the series name.
struct Series {
    std::string name;                          // folder name
    std::filesystem::path path;                // absolute path to the folder
    std::uintmax_t sizeBytes = 0;              // total size of the folder in bytes
    std::optional<std::filesystem::path> synopsis; // synopsis file, if found
    std::optional<std::filesystem::path> cover;    // cover image, if found
    double price = 0.0;                        // computed price

    // Convenience: returns the folder name.
    const std::string& displayName() const { return name; }
};

} // namespace mediateca::model
