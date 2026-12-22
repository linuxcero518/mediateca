#pragma once

#include <gtkmm/application.h>

#include "app/Config.hpp"

namespace mediateca::app {

// Gtk::Application subclass. Owns the Config and creates the main window.
class Application : public Gtk::Application {
public:
    static Glib::RefPtr<Application> create();

    Application();

protected:
    void on_startup() override;
    void on_activate() override;

private:
    Config config_;
};

} // namespace mediateca::app
