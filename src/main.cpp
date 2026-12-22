#include <libintl.h>
#include <clocale>
#include <cstdlib>
#include <filesystem>

#include "app/Application.hpp"
#include "app/Config.hpp"

namespace {

std::filesystem::path executableDir(const char* argv0)
{
    std::error_code ec;
    auto p = std::filesystem::canonical("/proc/self/exe", ec);
    if (!ec) {
        return p.parent_path();
    }
    auto q = std::filesystem::absolute(argv0, ec);
    if (!ec) {
        return q.parent_path();
    }
    return std::filesystem::current_path();
}

// Returns true if the given locale directory contains a mediateca.mo file
// for at least one language.
bool hasMediatecaMo(const std::filesystem::path& localeDir)
{
    std::error_code ec;
    if (!std::filesystem::is_directory(localeDir, ec) || ec) {
        return false;
    }
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             localeDir, std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (ec) {
            break;
        }
        if (entry.is_regular_file(ec) && !ec
            && entry.path().filename() == "mediateca.mo") {
            return true;
        }
    }
    return false;
}

std::string findLocaleDir(const char* argv0)
{
    const auto exeDir = executableDir(argv0);

    const std::filesystem::path candidates[] = {
        exeDir / "locale",                              // development: build/locale
        exeDir / ".." / "share" / "locale",             // installed: <prefix>/share/locale
        "/usr/share/locale",                            // system install with prefix /usr
        "/usr/local/share/locale",                      // system install with prefix /usr/local
    };

    for (const auto& c : candidates) {
        if (hasMediatecaMo(c)) {
            return c.string();
        }
    }
    // Fallback: use the standard system path.
    return "/usr/share/locale";
}

} // namespace

int main(int argc, char* argv[])
{
    std::setlocale(LC_ALL, "");

    const std::string localeDir = findLocaleDir(argv[0]);

    bindtextdomain("mediateca", localeDir.c_str());
    bind_textdomain_codeset("mediateca", "UTF-8");
    textdomain("mediateca");

    auto cfg = mediateca::app::Config::loadDefault();
    if (cfg.language != "system" && !cfg.language.empty()) {
#if defined(_WIN32)
        _putenv_s("LANGUAGE", cfg.language.c_str());
#else
        setenv("LANGUAGE", cfg.language.c_str(), 1);
#endif
        bindtextdomain("mediateca", localeDir.c_str());
        textdomain("mediateca");
    }

    auto app = mediateca::app::Application::create();
    return app->run(argc, argv);
}
