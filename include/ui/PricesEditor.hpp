#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/entry.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/scrolledwindow.h>

#include "app/Config.hpp"

namespace mediateca::ui {

// Editable price table + currency + min price, operating on a Config.
class PricesEditor : public Gtk::Box {
public:
    explicit PricesEditor(app::Config& config);

    // Reloads the editor from config.
    void reload();

    // Applies the currency, min price and price table to config.
    void applyToConfig();

private:
    void rebuildList();
    void onAddPrice();

    app::Config& config_;
    std::vector<app::PriceEntry> pricesDraft_;

    Gtk::Box currencyBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label currencyLabel_;
    Gtk::Entry currencyEntry_;

    Gtk::Box minPriceBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label minPriceLabel_;
    Gtk::Entry minPriceEntry_;

    Gtk::ScrolledWindow scrolled_;
    Gtk::ListBox listBox_;

    Gtk::Box buttonsBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button addButton_;
};

} // namespace mediateca::ui