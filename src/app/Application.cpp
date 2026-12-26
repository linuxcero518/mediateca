#include "app/Application.hpp"

#include <gtkmm/window.h>
#include <filesystem>

#include "core/ThumbnailCache.hpp"
#include "core/Thumbnailer.hpp"
#include "ui/MainWindow.hpp"

namespace mediateca::app {

namespace {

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
    const std::filesystem::path candidates[] = {
        "/usr/share/icons/hicolor/256x256/apps/mediateca.png",
        "/usr/local/share/icons/hicolor/256x256/apps/mediateca.png",
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        if (std::filesystem::exists(c, ec)) {
            trySetIconFromFile(c);
            return;
        }
    }
    Gtk::Window::set_default_icon_name("mediateca");
}

} // namespace

Glib::RefPtr<Application> Application::create()
{
    return Glib::RefPtr<Application>(new Application());
}

Application::Application()
    : Gtk::Application("org.mediateca.app", Gio::APPLICATION_NON_UNIQUE)
{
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
        auto mainWindow = std::make_unique<ui::MainWindow>(config_);
        add_window(*mainWindow);
        mainWindow->show_all();
        mainWindow->present();
        mainWindow.release();
    } else {
        window->present();
    }
}

} // namespace mediateca::app
