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

std::string findLocaleDir(const char* argv0)
{
    const auto exeDir = executableDir(argv0);
    // Layout: <prefix>/bin/mediateca and <prefix>/share/mediateca/locale/
    return (exeDir / ".." / "share" / "mediateca" / "locale").string();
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