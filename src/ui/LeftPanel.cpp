#include "ui/LeftPanel.hpp"

#include <algorithm>
#include <cctype>
#include <system_error>

#include <gdkmm/pixbuf.h>
#include <libintl.h>

namespace mediateca::ui {

namespace {

std::string toLowerAscii(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

Glib::RefPtr<Gdk::Pixbuf> loadCoverScaled(const std::filesystem::path& path, int size)
{
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return {};
    }
    try {
        auto pixbuf = Gdk::Pixbuf::create_from_file(path.string());
        const int w = pixbuf->get_width();
        const int h = pixbuf->get_height();
        double scale = std::min(static_cast<double>(size) / w,
                                static_cast<double>(size) / h);
        scale = std::min(scale, 1.0);
        return pixbuf->scale_simple(static_cast<int>(w * scale),
                                    static_cast<int>(h * scale),
                                    Gdk::INTERP_BILINEAR);
    } catch (const Glib::Error&) {
        return {};
    }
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
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));

        auto* icon = Gtk::manage(new Gtk::Image());
        if (series_[idx].cover && !series_[idx].cover->empty()) {
            auto pixbuf = loadCoverScaled(*series_[idx].cover, 32);
            if (pixbuf) {
                icon->set(pixbuf);
            } else {
                icon->set_from_icon_name("video-x-generic", Gtk::ICON_SIZE_BUTTON);
                icon->set_pixel_size(32);
            }
        } else {
            icon->set_from_icon_name("video-x-generic", Gtk::ICON_SIZE_BUTTON);
            icon->set_pixel_size(32);
        }
        row->pack_start(*icon, Gtk::PACK_SHRINK);

        auto* label = Gtk::manage(new Gtk::Label(series_[idx].name));
        label->set_halign(Gtk::ALIGN_START);
        label->set_xalign(0.0);
        label->set_ellipsize(Pango::ELLIPSIZE_END);
        label->set_hexpand(true);
        row->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);

        listBox_.append(*row);
    }

    listBox_.show_all();
}

} // namespace mediateca::ui