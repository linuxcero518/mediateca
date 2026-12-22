#include "util/Files.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <vector>

namespace mediateca::util {

namespace {

// Lowercases an ASCII string (enough for file extensions).
std::string toLowerAscii(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Checks whether `dir` contains a file whose stem (case-insensitive) is in
// `names` and whose extension (case-insensitive) is in `extensions`.
// Returns the first match found, or std::nullopt.
std::optional<std::filesystem::path> findByStemAndExt(
    const std::filesystem::path& dir,
    const std::vector<std::string>& names,
    const std::vector<std::string>& extensions)
{
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec) || ec) {
        return std::nullopt;
    }

    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) {
            break;
        }
        if (!entry.is_regular_file(ec) || ec) {
            continue;
        }

        const std::string stem = toLowerAscii(entry.path().stem().string());
        const std::string ext = toLowerAscii(entry.path().extension().string());

        const bool nameMatches =
            std::find(names.begin(), names.end(), stem) != names.end();
        const bool extMatches =
            std::find(extensions.begin(), extensions.end(), ext) != extensions.end();

        if (nameMatches && extMatches) {
            return entry.path();
        }
    }

    return std::nullopt;
}

} // namespace

bool isVideoFile(const std::filesystem::path& path)
{
    static const std::array<std::string, 12> extensions = {
        ".mp4", ".mkv", ".avi", ".mov", ".wmv", ".flv",
        ".webm", ".m4v", ".mpg", ".mpeg", ".ts", ".3gp"
    };

    const std::string ext = toLowerAscii(path.extension().string());
    return std::find(extensions.begin(), extensions.end(), ext) != extensions.end();
}

std::optional<std::filesystem::path> findSynopsis(const std::filesystem::path& dir)
{
    static const std::vector<std::string> names = {
        "synopsis", "description", "descripcion", "info", "readme", "leeme"
    };
    static const std::vector<std::string> extensions = {
        ".txt", ".md"
    };

    return findByStemAndExt(dir, names, extensions);
}

std::optional<std::filesystem::path> findCover(const std::filesystem::path& dir)
{
    static const std::vector<std::string> names = {
        "cover", "portada", "poster", "folder", "thumb", "preview", "captura"
    };
    static const std::vector<std::string> extensions = {
        ".jpg", ".jpeg", ".png", ".webp", ".bmp"
    };

    return findByStemAndExt(dir, names, extensions);
}

std::filesystem::path canonicalPath(const std::filesystem::path& path)
{
    std::error_code ec;
    const auto canonical = std::filesystem::canonical(path, ec);
    if (ec) {
        return path;
    }
    return canonical;
}

} // namespace mediateca::util
