#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/listbox.h>
#include <gtkmm/scrolledwindow.h>

#include "app/Config.hpp"

namespace mediateca::ui {

// Editable list of root folders, operating on a Config's roots field.
class RootsEditor : public Gtk::Box {
public:
    explicit RootsEditor(app::Config& config);

    // Reloads the list from config.roots.
    void reload();

private:
    void rebuildList();
    void onAddRoot();

    app::Config& config_;
    std::vector<std::filesystem::path> rootsDraft_;

    Gtk::ScrolledWindow scrolled_;
    Gtk::ListBox listBox_;
    Gtk::Box buttonsBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button addButton_;
};

} // namespace mediateca::ui