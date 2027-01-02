#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/comboboxtext.h>
#include <gtkmm/label.h>
#include <gtkmm/separator.h>
#include <gtkmm/spinbutton.h>
#include <gtkmm/stack.h>

#include <functional>

#include "app/Config.hpp"
#include "ui/PricesEditor.hpp"
#include "ui/RootsEditor.hpp"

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

    // Shared editors.
    RootsEditor rootsEditor_;
    PricesEditor pricesEditor_;

    Gtk::Box bottomBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button applyButton_;
    Gtk::Button backButton_;
};

} // namespace mediateca::ui