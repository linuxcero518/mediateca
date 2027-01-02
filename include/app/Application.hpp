#pragma once

#include <gtkmm/application.h>

#include "app/Config.hpp"

namespace mediateca::app {

class Application : public Gtk::Application {
public:
    static Glib::RefPtr<Application> create();

    Application();
    ~Application() override;

protected:
    void on_startup() override;
    void on_activate() override;
    int on_command_line(const Glib::RefPtr<Gio::ApplicationCommandLine>& commandLine) override;

private:
    Config config_;
    bool launchSetup_ = false;
};

} // namespace mediateca::app