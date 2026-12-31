#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/comboboxtext.h>
#include <gtkmm/entry.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/scrolledwindow.h>
#include <gtkmm/separator.h>
#include <gtkmm/spinbutton.h>
#include <gtkmm/stack.h>

#include <functional>
#include <vector>

#include "app/Config.hpp"

namespace mediateca::ui {

class SettingsView : public Gtk::Box {
public:
    explicit SettingsView(app::Config& config);

    void reload();

    bool windowSettingsChanged() const { return windowSettingsChanged_; }

    std::function<void()> onBack;
    std::function<void()> onApplied;

private:
    void buildGeneralTab();
    void buildRootsTab();
    void buildPricesTab();
    void rebuildRootsList();
    void rebuildPricesList();
    void applyCurrent();
    void applyGeneral();
    void applyRoots();
    void applyPrices();

    app::Config& config_;
    bool windowSettingsChanged_ = false;

    Gtk::Box contentBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Box selectorBox_{Gtk::ORIENTATION_VERTICAL, 6};
    Gtk::Button generalOptionButton_;
    Gtk::Button rootsOptionButton_;
    Gtk::Button pricesOptionButton_;
    Gtk::Stack stack_;

    // General tab.
    Gtk::Box generalBox_{Gtk::ORIENTATION_VERTICAL, 6};
    Gtk::Label screenResLabel_;
    Gtk::Separator screenResSeparator_;
    Gtk::Box widthBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label widthLabel_;
    Gtk::SpinButton widthSpin_;
    Gtk::Box heightBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label heightLabel_;
    Gtk::SpinButton heightSpin_;
    Gtk::CheckButton maximizedCheck_;
    Gtk::Box languageBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label languageLabel_;
    Gtk::ComboBoxText languageCombo_;

    // Roots tab.
    Gtk::Box rootsBox_{Gtk::ORIENTATION_VERTICAL, 6};
    Gtk::ScrolledWindow rootsScroll_;
    Gtk::ListBox rootsList_;
    Gtk::Box rootsButtons_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button addRootButton_;
    std::vector<std::filesystem::path> rootsDraft_;

    // Prices tab.
    Gtk::Box pricesBox_{Gtk::ORIENTATION_VERTICAL, 6};
    Gtk::Box currencyBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label currencyLabel_;
    Gtk::Entry currencyEntry_;
    Gtk::Box minPriceBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label minPriceLabel_;
    Gtk::Entry minPriceEntry_;
    Gtk::ScrolledWindow pricesScroll_;
    Gtk::ListBox pricesList_;
    Gtk::Box pricesButtons_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button addPriceButton_;
    std::vector<app::PriceEntry> pricesDraft_;

    Gtk::Box bottomBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button applyButton_;
    Gtk::Button backButton_;
};

} // namespace mediateca::ui