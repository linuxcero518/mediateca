#include "app/Application.hpp"

#include <gtkmm/window.h>
#include <filesystem>

#include "core/ThumbnailCache.hpp"
#include "core/Thumbnailer.hpp"
#include "ui/MainWindow.hpp"

namespace mediateca::app {

namespace {

std::filesystem::path executableDir()
{
    std::error_code ec;
    auto p = std::filesystem::canonical("/proc/self/exe", ec);
    if (!ec) {
        return p.parent_path();
    }
    return std::filesystem::current_path();
}

void trySetIconFromFile(const std::filesystem::path& path)
{
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return;
    }
    try {
        Gtk::Window::set_default_icon_from_file(path.string());
    } catch (const Glib::Error&) {
    }
}

void loadDefaultIcon()
{
    const auto exeDir = executableDir();
    const auto iconPath = exeDir / ".." / "share" / "icons" / "hicolor"
                          / "256x256" / "apps" / "mediateca.png";
    trySetIconFromFile(iconPath);
}

} // namespace

Glib::RefPtr<Application> Application::create()
{
    return Glib::RefPtr<Application>(new Application());
}

Application::Application()
    : Gtk::Application("org.mediateca.app", Gio::APPLICATION_HANDLES_COMMAND_LINE | Gio::APPLICATION_NON_UNIQUE)
{
    // --launch-setup is only available in developer releases.
#if defined(MEDIATECA_DEV_RELEASE)
    add_main_option_entry(Gio::Application::OPTION_TYPE_BOOL,
                          "launch-setup", 0,
                          "Launch the setup wizard");
#endif
}

Application::~Application()
{
    core::ThumbnailCache::instance().clear();
}

void Application::on_startup()
{
    Gtk::Application::on_startup();
    core::Thumbnailer::init();
    loadDefaultIcon();
    config_ = Config::loadDefault();
}

void Application::on_activate()
{
    Gtk::Application::on_activate();

    auto window = get_active_window();
    if (!window) {
        auto mainWindow = std::make_unique<ui::MainWindow>(config_, launchSetup_);
        add_window(*mainWindow);
        mainWindow->show_all();
        mainWindow->present();
        mainWindow.release();
    } else {
        window->present();
    }
}

int Application::on_command_line(
    const Glib::RefPtr<Gio::ApplicationCommandLine>& commandLine)
{
#if defined(MEDIATECA_DEV_RELEASE)
    // Check for --launch-setup in the command line options.
    auto options = commandLine->get_options_dict();
    if (options) {
        launchSetup_ = options->contains("launch-setup");
    }
#endif

    // Activate the application (creates the window if needed).
    activate();
    return 0;
}

} // namespace mediateca::app