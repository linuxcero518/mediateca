#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include <gtkmm/application.h>

// Initialize gtkmm (and GDK) once for all tests that use Gdk::Pixbuf.
struct GtkInit {
    GtkInit() {
        app = Gtk::Application::create("org.mediateca.tests", Gio::APPLICATION_NON_UNIQUE);
    }
    Glib::RefPtr<Gtk::Application> app;
};
static GtkInit gtkInit;