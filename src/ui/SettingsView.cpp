#include "ui/SettingsView.hpp"

#include <gtkmm/filechooserdialog.h>
#include <gtkmm/separator.h>

#include <libintl.h>

#include "ui/Dialogs.hpp"

namespace mediateca::ui {

SettingsView::SettingsView(app::Config& config)
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6),
      config_(config)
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
    buildRootsTab();
    buildPricesTab();
    stack_.add(generalBox_, "general");
    stack_.add(rootsBox_, "roots");
    stack_.add(pricesBox_, "prices");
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

    rootsDraft_ = config_.roots;
    pricesDraft_ = config_.priceTable;
    currencyEntry_.set_text(config_.currency);
    minPriceEntry_.set_text(std::to_string(config_.minPrice));
    rebuildRootsList();
    rebuildPricesList();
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

void SettingsView::buildRootsTab()
{
    rootsScroll_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    rootsScroll_.add(rootsList_);
    rootsBox_.pack_start(rootsScroll_, Gtk::PACK_EXPAND_WIDGET);

    addRootButton_.set_label(gettext("Add root"));
    addRootButton_.signal_clicked().connect([this]() {
        Gtk::FileChooserDialog dlg(gettext("Select root folder"),
                                   Gtk::FILE_CHOOSER_ACTION_SELECT_FOLDER);
        dlg.set_transient_for(*dynamic_cast<Gtk::Window*>(get_toplevel()));
        dlg.add_button(gettext("Cancel"), Gtk::RESPONSE_CANCEL);
        dlg.add_button(gettext("Select"), Gtk::RESPONSE_OK);
        if (dlg.run() == Gtk::RESPONSE_OK) {
            auto path = dlg.get_filename();
            if (!path.empty()) {
                rootsDraft_.emplace_back(path);
                rebuildRootsList();
            }
        }
    });
    rootsButtons_.pack_start(addRootButton_, Gtk::PACK_SHRINK);
    rootsBox_.pack_start(rootsButtons_, Gtk::PACK_SHRINK);
}

void SettingsView::buildPricesTab()
{
    currencyLabel_.set_text(gettext("Currency:"));
    currencyBox_.pack_start(currencyLabel_, Gtk::PACK_SHRINK);
    currencyEntry_.set_width_chars(4);
    currencyBox_.pack_start(currencyEntry_, Gtk::PACK_SHRINK);
    pricesBox_.pack_start(currencyBox_, Gtk::PACK_SHRINK);

    minPriceLabel_.set_text(gettext("Min price (under 1 GB):"));
    minPriceBox_.pack_start(minPriceLabel_, Gtk::PACK_SHRINK);
    minPriceEntry_.set_width_chars(8);
    minPriceBox_.pack_start(minPriceEntry_, Gtk::PACK_SHRINK);
    pricesBox_.pack_start(minPriceBox_, Gtk::PACK_SHRINK);

    pricesScroll_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    pricesScroll_.add(pricesList_);
    pricesBox_.pack_start(pricesScroll_, Gtk::PACK_EXPAND_WIDGET);

    addPriceButton_.set_label(gettext("Add price"));
    addPriceButton_.signal_clicked().connect([this]() {
        pricesDraft_.push_back(app::PriceEntry{1, 0.0});
        rebuildPricesList();
    });
    pricesButtons_.pack_start(addPriceButton_, Gtk::PACK_SHRINK);
    pricesBox_.pack_start(pricesButtons_, Gtk::PACK_SHRINK);
}

void SettingsView::rebuildRootsList()
{
    for (auto* child : rootsList_.get_children()) {
        rootsList_.remove(*child);
    }

    for (std::size_t i = 0; i < rootsDraft_.size(); ++i) {
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
        auto* label = Gtk::manage(new Gtk::Label(rootsDraft_[i].string()));
        label->set_halign(Gtk::ALIGN_START);
        row->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);

        auto* remove = Gtk::manage(new Gtk::Button(gettext("Remove")));
        remove->signal_clicked().connect([this, i]() {
            if (i < rootsDraft_.size()) {
                rootsDraft_.erase(rootsDraft_.begin() + static_cast<std::ptrdiff_t>(i));
                rebuildRootsList();
            }
        });
        row->pack_start(*remove, Gtk::PACK_SHRINK);

        rootsList_.append(*row);
    }
    rootsList_.show_all();
}

void SettingsView::rebuildPricesList()
{
    for (auto* child : pricesList_.get_children()) {
        pricesList_.remove(*child);
    }

    for (std::size_t i = 0; i < pricesDraft_.size(); ++i) {
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));

        auto* gbLabel = Gtk::manage(new Gtk::Label(gettext("GB:")));
        row->pack_start(*gbLabel, Gtk::PACK_SHRINK);

        auto* gbEntry = Gtk::manage(new Gtk::Entry());
        gbEntry->set_width_chars(6);
        gbEntry->set_text(std::to_string(pricesDraft_[i].gb));
        gbEntry->signal_changed().connect([this, i, gbEntry]() {
            if (i < pricesDraft_.size()) {
                try {
                    pricesDraft_[i].gb = std::stoull(gbEntry->get_text());
                } catch (...) {
                }
            }
        });
        row->pack_start(*gbEntry, Gtk::PACK_SHRINK);

        auto* priceLabel = Gtk::manage(new Gtk::Label(gettext("Price:")));
        row->pack_start(*priceLabel, Gtk::PACK_SHRINK);

        auto* priceEntry = Gtk::manage(new Gtk::Entry());
        priceEntry->set_width_chars(8);
        priceEntry->set_text(std::to_string(pricesDraft_[i].price));
        priceEntry->signal_changed().connect([this, i, priceEntry]() {
            if (i < pricesDraft_.size()) {
                try {
                    pricesDraft_[i].price = std::stod(priceEntry->get_text());
                } catch (...) {
                }
            }
        });
        row->pack_start(*priceEntry, Gtk::PACK_SHRINK);

        auto* remove = Gtk::manage(new Gtk::Button(gettext("Remove")));
        remove->signal_clicked().connect([this, i]() {
            if (i < pricesDraft_.size()) {
                pricesDraft_.erase(pricesDraft_.begin() + static_cast<std::ptrdiff_t>(i));
                rebuildPricesList();
            }
        });
        row->pack_start(*remove, Gtk::PACK_SHRINK);

        pricesList_.append(*row);
    }
    pricesList_.show_all();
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
    config_.roots = rootsDraft_;
    if (config_.saveDefault()) {
        if (onApplied) {
            onApplied();
        }
    }
}

void SettingsView::applyPrices()
{
    windowSettingsChanged_ = false;
    config_.currency = currencyEntry_.get_text();
    try {
        config_.minPrice = std::stod(minPriceEntry_.get_text());
    } catch (...) {
        config_.minPrice = 0.0;
    }
    config_.priceTable = pricesDraft_;
    config_.normalize();
    if (config_.saveDefault()) {
        if (onApplied) {
            onApplied();
        }
    }
}

} // namespace mediateca::ui