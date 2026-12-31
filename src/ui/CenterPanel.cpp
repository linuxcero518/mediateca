#include "ui/CenterPanel.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>

#include <gdkmm/pixbuf.h>
#include <gtkmm/enums.h>
#include <libintl.h>

#include "util/Format.hpp"

namespace mediateca::ui {

CenterPanel::CenterPanel()
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    stack_.set_transition_type(Gtk::STACK_TRANSITION_TYPE_CROSSFADE);
    stack_.set_transition_duration(200);
    pack_start(stack_, Gtk::PACK_EXPAND_WIDGET);

    emptyLabel_.set_text(gettext("Select something to start"));
    emptyLabel_.set_halign(Gtk::ALIGN_CENTER);
    emptyLabel_.set_valign(Gtk::ALIGN_CENTER);
    stack_.add(emptyLabel_, "empty");

    buildScanningView();
    stack_.add(scanningBox_, "scanning");

    buildInfoView();
    stack_.add(infoBox_, "info");

    selectionView_.onBack = [this]() {
        stack_.set_visible_child("info");
    };
    selectionView_.onAddToCopy = [this](const std::vector<std::filesystem::path>& paths) {
        if (onAddToCopy) {
            onAddToCopy(current_, paths);
        }
    };
    stack_.add(selectionView_, "selection");

    stack_.set_visible_child("empty");
}

void CenterPanel::buildScanningView()
{
    scanningBox_.set_halign(Gtk::ALIGN_CENTER);
    scanningBox_.set_valign(Gtk::ALIGN_CENTER);

    spinner_.set_size_request(48, 48);
    spinner_.set_halign(Gtk::ALIGN_CENTER);
    scanningBox_.pack_start(spinner_, Gtk::PACK_SHRINK);

    scanningLabel_.set_text(gettext("Scanning..."));
    scanningLabel_.set_halign(Gtk::ALIGN_CENTER);
    scanningBox_.pack_start(scanningLabel_, Gtk::PACK_SHRINK);

    cancelScanButton_.set_label(gettext("Cancel"));
    cancelScanButton_.set_halign(Gtk::ALIGN_CENTER);
    cancelScanButton_.signal_clicked().connect([this]() {
        if (onCancelScan) {
            onCancelScan();
        }
    });
    scanningBox_.pack_start(cancelScanButton_, Gtk::PACK_SHRINK);
}

void CenterPanel::buildInfoView()
{
    infoBox_.set_margin_start(12);
    infoBox_.set_margin_end(12);
    infoBox_.set_margin_top(12);
    infoBox_.set_margin_bottom(12);

    coverImage_.set_halign(Gtk::ALIGN_CENTER);
    infoBox_.pack_start(coverImage_, Gtk::PACK_SHRINK);

    nameLabel_.set_halign(Gtk::ALIGN_CENTER);
    nameLabel_.set_margin_top(8);
    Pango::AttrList attrs;
    auto attr = Pango::Attribute::create_attr_weight(Pango::WEIGHT_BOLD);
    attr.set_start_index(0);
    attr.set_end_index(1);
    attrs.insert(attr);
    nameLabel_.set_attributes(attrs);
    infoBox_.pack_start(nameLabel_, Gtk::PACK_SHRINK);

    synopsisLabel_.set_halign(Gtk::ALIGN_START);
    synopsisLabel_.set_line_wrap(true);
    synopsisLabel_.set_max_width_chars(60);
    infoBox_.pack_start(synopsisLabel_, Gtk::PACK_SHRINK);

    sizeLabel_.set_halign(Gtk::ALIGN_START);
    sizeLabel_.set_margin_top(8);
    infoBox_.pack_start(sizeLabel_, Gtk::PACK_SHRINK);

    priceLabel_.set_halign(Gtk::ALIGN_START);
    infoBox_.pack_start(priceLabel_, Gtk::PACK_SHRINK);

    openFolderButton_.set_label(gettext("Open in file manager"));
    openFolderButton_.signal_clicked().connect([this]() {
        if (onOpenFolder) {
            onOpenFolder();
        }
    });
    infoBox_.pack_start(openFolderButton_, Gtk::PACK_SHRINK);

    selectFilesButton_.set_label(gettext("Select files"));
    selectFilesButton_.signal_clicked().connect([this]() {
        if (onSelectFiles) {
            onSelectFiles(current_);
        }
    });
    infoBox_.pack_start(selectFilesButton_, Gtk::PACK_SHRINK);
}

void CenterPanel::showEmpty()
{
    emptyLabel_.show();
    spinner_.stop();
    stack_.set_visible_child("empty");
}

void CenterPanel::showScanning()
{
    emptyLabel_.hide();
    spinner_.start();
    stack_.set_visible_child("scanning");
}

void CenterPanel::showSeries(const model::Series& series)
{
    current_ = series;

    nameLabel_.set_text(series.name);

    if (series.cover && std::filesystem::exists(*series.cover)) {
        try {
            auto pixbuf = Gdk::Pixbuf::create_from_file(series.cover->string());
            const int maxW = 140;
            const int maxH = 180;
            double scale = std::min(static_cast<double>(maxW) / pixbuf->get_width(),
                                    static_cast<double>(maxH) / pixbuf->get_height());
            scale = std::min(scale, 1.0);
            auto scaled = pixbuf->scale_simple(
                static_cast<int>(pixbuf->get_width() * scale),
                static_cast<int>(pixbuf->get_height() * scale),
                Gdk::INTERP_BILINEAR);
            coverImage_.set(scaled);
        } catch (const Glib::Error&) {
            coverImage_.set_from_icon_name("image-missing", Gtk::ICON_SIZE_DIALOG);
        }
    } else {
        coverImage_.set_from_icon_name("image-missing", Gtk::ICON_SIZE_DIALOG);
    }

    if (series.synopsis && std::filesystem::exists(*series.synopsis)) {
        std::ifstream in(*series.synopsis);
        std::string content((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());
        synopsisLabel_.set_text(std::string(gettext("Description:")) + " " + content);
        synopsisLabel_.show();
    } else {
        synopsisLabel_.hide();
    }

    sizeLabel_.set_text(std::string(gettext("Size:")) + " " + util::formatSize(series.sizeBytes));
    priceLabel_.set_text(std::string(gettext("Price:")) + " " + util::formatPrice(series.price, "$"));

    stack_.set_visible_child("info");
}

void CenterPanel::showSelection(const model::Series& series)
{
    current_ = series;
    selectionView_.setSeries(series.name, series.path);
    stack_.set_visible_child("selection");
}

} // namespace mediateca::ui