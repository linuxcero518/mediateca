#include "ui/SettingsView.hpp"

#include <libintl.h>

#include "ui/Dialogs.hpp"

namespace mediateca::ui {

SettingsView::SettingsView(app::Config& config)
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6),
      config_(config),
      rootsEditor_(config),
      pricesEditor_(config)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    selectorBox_.set_size_request(140, -1);

    generalOptionButton_.set_label(gettext("General"));
    generalOptionButton_.signal_clicked().connect([this]() {
        stack_.set_visible_child("general");
    });
    selectorBox_.pack_start(generalOptionButton_, Gtk::PACK_SHRINK);

    rootsOptionButton_.set_label(gettext("Roots"));
    rootsOptionButton_.signal_clicked().connect([this]() {
        stack_.set_visible_child("roots");
    });
    selectorBox_.pack_start(rootsOptionButton_, Gtk::PACK_SHRINK);

    pricesOptionButton_.set_label(gettext("Price table"));
    pricesOptionButton_.signal_clicked().connect([this]() {
        stack_.set_visible_child("prices");
    });
    selectorBox_.pack_start(pricesOptionButton_, Gtk::PACK_SHRINK);

    contentBox_.pack_start(selectorBox_, Gtk::PACK_SHRINK);

    stack_.set_transition_type(Gtk::STACK_TRANSITION_TYPE_CROSSFADE);
    stack_.set_transition_duration(150);
    buildGeneralTab();
    stack_.add(generalBox_, "general");
    stack_.add(rootsEditor_, "roots");
    stack_.add(pricesEditor_, "prices");
    stack_.set_visible_child("general");

    contentBox_.pack_start(stack_, Gtk::PACK_EXPAND_WIDGET);
    pack_start(contentBox_, Gtk::PACK_EXPAND_WIDGET);

    applyButton_.set_label(gettext("Apply"));
    applyButton_.signal_clicked().connect([this]() {
        applyCurrent();
    });
    backButton_.set_label(gettext("Back"));
    backButton_.signal_clicked().connect([this]() {
        if (onBack) {
            onBack();
        }
    });

    auto* buttonRow = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
    buttonRow->pack_end(applyButton_, Gtk::PACK_SHRINK);
    buttonRow->pack_end(backButton_, Gtk::PACK_SHRINK);
    bottomBox_.pack_end(*buttonRow, Gtk::PACK_SHRINK);
    pack_start(bottomBox_, Gtk::PACK_SHRINK);

    reload();
}

void SettingsView::reload()
{
    windowSettingsChanged_ = false;
    widthSpin_.set_value(config_.window.width);
    heightSpin_.set_value(config_.window.height);
    maximizedCheck_.set_active(config_.window.maximized);
    languageCombo_.set_active_id(config_.language.empty() ? "system" : config_.language);
    rootsEditor_.reload();
    pricesEditor_.reload();
}

void SettingsView::buildGeneralTab()
{
    generalBox_.set_margin_start(12);
    generalBox_.set_margin_end(12);

    screenResLabel_.set_text(gettext("Screen Resolution"));
    screenResLabel_.set_halign(Gtk::ALIGN_START);
    Pango::AttrList attrs;
    auto attr = Pango::Attribute::create_attr_weight(Pango::WEIGHT_BOLD);
    attr.set_start_index(0);
    attr.set_end_index(1);
    attrs.insert(attr);
    screenResLabel_.set_attributes(attrs);
    generalBox_.pack_start(screenResLabel_, Gtk::PACK_SHRINK);

    screenResSeparator_.set_orientation(Gtk::ORIENTATION_HORIZONTAL);
    generalBox_.pack_start(screenResSeparator_, Gtk::PACK_SHRINK);

    widthLabel_.set_text(gettext("Screen Width"));
    widthBox_.pack_start(widthLabel_, Gtk::PACK_SHRINK);
    widthSpin_.set_range(400, 3840);
    widthSpin_.set_increments(10, 100);
    widthSpin_.set_numeric(true);
    widthBox_.pack_start(widthSpin_, Gtk::PACK_SHRINK);
    generalBox_.pack_start(widthBox_, Gtk::PACK_SHRINK);

    heightLabel_.set_text(gettext("Screen Height"));
    heightBox_.pack_start(heightLabel_, Gtk::PACK_SHRINK);
    heightSpin_.set_range(300, 2160);
    heightSpin_.set_increments(10, 100);
    heightSpin_.set_numeric(true);
    heightBox_.pack_start(heightSpin_, Gtk::PACK_SHRINK);
    generalBox_.pack_start(heightBox_, Gtk::PACK_SHRINK);

    maximizedCheck_.set_label(gettext("Window maximized"));
    generalBox_.pack_start(maximizedCheck_, Gtk::PACK_SHRINK);

    languageLabel_.set_text(gettext("Language"));
    languageBox_.pack_start(languageLabel_, Gtk::PACK_SHRINK);
    languageCombo_.append("system", gettext("System (auto)"));
    languageCombo_.append("en", gettext("English"));
    languageCombo_.append("es", gettext("Español"));
    languageCombo_.set_active_id("system");
    languageBox_.pack_start(languageCombo_, Gtk::PACK_SHRINK);
    generalBox_.pack_start(languageBox_, Gtk::PACK_SHRINK);
}

void SettingsView::applyCurrent()
{
    const auto visible = stack_.get_visible_child_name();
    if (visible == "general") {
        applyGeneral();
    } else if (visible == "roots") {
        applyRoots();
    } else if (visible == "prices") {
        applyPrices();
    }
}

void SettingsView::applyGeneral()
{
    const std::string oldLanguage = config_.language;
    const std::string newLanguage = languageCombo_.get_active_id();

    const int newWidth = widthSpin_.get_value_as_int();
    const int newHeight = heightSpin_.get_value_as_int();
    const bool newMaximized = maximizedCheck_.get_active();

    windowSettingsChanged_ =
        (newWidth != config_.window.width)
        || (newHeight != config_.window.height)
        || (newMaximized != config_.window.maximized);

    config_.window.width = newWidth;
    config_.window.height = newHeight;
    config_.window.maximized = newMaximized;
    config_.language = newLanguage;

    if (config_.saveDefault()) {
        if (oldLanguage != newLanguage) {
            dialogs::showRestartToApplyLanguage(*dynamic_cast<Gtk::Window*>(get_toplevel()));
        }
        if (onApplied) {
            onApplied();
        }
    }
}

void SettingsView::applyRoots()
{
    windowSettingsChanged_ = false;
    if (config_.saveDefault()) {
        if (onApplied) {
            onApplied();
        }
    }
}

void SettingsView::applyPrices()
{
    windowSettingsChanged_ = false;
    if (config_.saveDefault()) {
        if (onApplied) {
            onApplied();
        }
    }
}

} // namespace mediateca::ui