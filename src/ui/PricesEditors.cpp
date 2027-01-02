#include "ui/PricesEditor.hpp"

#include <libintl.h>

namespace mediateca::ui {

PricesEditor::PricesEditor(app::Config& config)
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6),
      config_(config)
{
    currencyLabel_.set_text(gettext("Currency:"));
    currencyBox_.pack_start(currencyLabel_, Gtk::PACK_SHRINK);
    currencyEntry_.set_width_chars(4);
    currencyBox_.pack_start(currencyEntry_, Gtk::PACK_SHRINK);
    pack_start(currencyBox_, Gtk::PACK_SHRINK);

    minPriceLabel_.set_text(gettext("Min price (under 1 GB):"));
    minPriceBox_.pack_start(minPriceLabel_, Gtk::PACK_SHRINK);
    minPriceEntry_.set_width_chars(8);
    minPriceBox_.pack_start(minPriceEntry_, Gtk::PACK_SHRINK);
    pack_start(minPriceBox_, Gtk::PACK_SHRINK);

    scrolled_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    scrolled_.add(listBox_);
    pack_start(scrolled_, Gtk::PACK_EXPAND_WIDGET);

    addButton_.set_label(gettext("Add price"));
    addButton_.signal_clicked().connect([this]() { onAddPrice(); });
    buttonsBox_.pack_start(addButton_, Gtk::PACK_SHRINK);
    pack_start(buttonsBox_, Gtk::PACK_SHRINK);

    reload();
}

void PricesEditor::reload()
{
    pricesDraft_ = config_.priceTable;
    currencyEntry_.set_text(config_.currency);
    minPriceEntry_.set_text(std::to_string(config_.minPrice));
    rebuildList();
}

void PricesEditor::rebuildList()
{
    for (auto* child : listBox_.get_children()) {
        listBox_.remove(*child);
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
                config_.priceTable = pricesDraft_;
                rebuildList();
            }
        });
        row->pack_start(*remove, Gtk::PACK_SHRINK);

        listBox_.append(*row);
    }
    listBox_.show_all();
}

void PricesEditor::onAddPrice()
{
    pricesDraft_.push_back(app::PriceEntry{1, 0.0});
    config_.priceTable = pricesDraft_;
    rebuildList();
}

void PricesEditor::applyToConfig()
{
    config_.currency = currencyEntry_.get_text();
    try {
        config_.minPrice = std::stod(minPriceEntry_.get_text());
    } catch (...) {
        config_.minPrice = 0.0;
    }
    config_.priceTable = pricesDraft_;
    config_.normalize();
}

} // namespace mediateca::ui