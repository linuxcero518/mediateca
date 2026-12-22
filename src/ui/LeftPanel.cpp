#include "ui/LeftPanel.hpp"

#include <algorithm>
#include <cctype>

#include <libintl.h>

namespace mediateca::ui {

namespace {

std::string toLowerAscii(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

} // namespace

LeftPanel::LeftPanel()
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    searchEntry_.set_placeholder_text(gettext("Search series..."));
    searchEntry_.signal_search_changed().connect(
        sigc::mem_fun(*this, &LeftPanel::onSearchChanged));
    pack_start(searchEntry_, Gtk::PACK_SHRINK);

    scrolled_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    scrolled_.add(listBox_);
    pack_start(scrolled_, Gtk::PACK_EXPAND_WIDGET);

    listBox_.set_selection_mode(Gtk::SELECTION_SINGLE);
    listBox_.signal_row_activated().connect(
        [this](Gtk::ListBoxRow* row) {
            if (!row) {
                return;
            }
            const int pos = row->get_index();
            if (pos < 0) {
                return;
            }
            const auto idx = static_cast<std::size_t>(pos);
            if (idx < filtered_.size() && onSeriesSelected) {
                onSeriesSelected(filtered_[idx]);
            }
        });
}

void LeftPanel::setSeries(const std::vector<model::Series>& series)
{
    series_ = series;
    rebuildList();
}

void LeftPanel::clearSelection()
{
    listBox_.unselect_all();
}

void LeftPanel::onSearchChanged()
{
    rebuildList();
}

void LeftPanel::rebuildList()
{
    for (auto* child : listBox_.get_children()) {
        listBox_.remove(*child);
    }

    const std::string query = toLowerAscii(searchEntry_.get_text());
    filtered_.clear();

    for (std::size_t i = 0; i < series_.size(); ++i) {
        const std::string name = toLowerAscii(series_[i].name);
        if (query.empty() || name.find(query) != std::string::npos) {
            filtered_.push_back(i);
        }
    }

    std::sort(filtered_.begin(), filtered_.end(),
              [&](std::size_t a, std::size_t b) {
                  return toLowerAscii(series_[a].name) < toLowerAscii(series_[b].name);
              });

    for (const auto idx : filtered_) {
        auto* label = Gtk::manage(new Gtk::Label(series_[idx].name));
        label->set_halign(Gtk::ALIGN_START);
        label->set_margin_start(4);
        label->set_margin_end(4);
        label->set_margin_top(2);
        label->set_margin_bottom(2);
        listBox_.append(*label);
    }

    listBox_.show_all();
}

} // namespace mediateca::ui
