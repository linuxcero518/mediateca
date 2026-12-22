#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace mediateca::util {

// Returns true if the given path has a recognized video extension.
bool isVideoFile(const std::filesystem::path& path);

// Searches the given directory for a synopsis file, trying a list of common
// names and extensions. Returns the first match found, or std::nullopt.
std::optional<std::filesystem::path> findSynopsis(const std::filesystem::path& dir);

// Searches the given directory for a cover image, trying a list of common
// names and extensions. Returns the first match found, or std::nullopt.
std::optional<std::filesystem::path> findCover(const std::filesystem::path& dir);

// Returns the canonical (absolute, normalized) path if it exists, otherwise
// returns the input path unchanged.
std::filesystem::path canonicalPath(const std::filesystem::path& path);

} // namespace mediateca::util
