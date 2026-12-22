#include "ui/CopyView.hpp"

#include <algorithm>

#include <gtkmm/separator.h>
#include <libintl.h>

#include "util/Format.hpp"

namespace mediateca::ui {

CopyView::CopyView()
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    progressLabel_.set_halign(Gtk::ALIGN_START);
    pack_start(progressLabel_, Gtk::PACK_SHRINK);

    progressBar_.set_show_text(true);
    pack_start(progressBar_, Gtk::PACK_SHRINK);

    currentFileLabel_.set_halign(Gtk::ALIGN_START);
    currentFileLabel_.set_line_wrap(true);
    pack_start(currentFileLabel_, Gtk::PACK_SHRINK);

    countersBox_.pack_start(fileCounterLabel_, Gtk::PACK_SHRINK);
    countersBox_.pack_start(totalSizeLabel_, Gtk::PACK_SHRINK);
    pack_start(countersBox_, Gtk::PACK_SHRINK);

    copyingHeader_.set_text(gettext("Copying"));
    copyingHeader_.set_halign(Gtk::ALIGN_START);
    pack_start(copyingHeader_, Gtk::PACK_SHRINK);

    copyingScroll_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    copyingScroll_.add(copyingList_);
    copyingScroll_.set_min_content_height(60);
    pack_start(copyingScroll_, Gtk::PACK_EXPAND_WIDGET);

    copiedHeader_.set_text(gettext("Copied"));
    copiedHeader_.set_halign(Gtk::ALIGN_START);
    pack_start(copiedHeader_, Gtk::PACK_SHRINK);

    copiedScroll_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    copiedScroll_.add(copiedList_);
    copiedScroll_.set_min_content_height(60);
    pack_start(copiedScroll_, Gtk::PACK_EXPAND_WIDGET);

    auto* buttons = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
    cancelButton_.set_label(gettext("Cancel"));
    cancelButton_.signal_clicked().connect([this]() {
        if (onCancel) {
            onCancel();
        }
    });
    buttons->pack_start(cancelButton_, Gtk::PACK_SHRINK);

    closeButton_.set_label(gettext("Close"));
    closeButton_.set_sensitive(false);
    closeButton_.signal_clicked().connect([this]() {
        if (onClose) {
            onClose();
        }
    });
    buttons->pack_end(closeButton_, Gtk::PACK_SHRINK);
    pack_start(*buttons, Gtk::PACK_SHRINK);
}

void CopyView::start(const std::vector<std::string>& seriesNames)
{
    pending_ = seriesNames;
    copied_.clear();

    progressBar_.set_fraction(0.0);
    progressBar_.set_text("0/0");
    progressLabel_.set_text(gettext("Copying..."));
    currentFileLabel_.set_text("");
    fileCounterLabel_.set_text(std::string(gettext("Files:")) + " 0/0");
    totalSizeLabel_.set_text(std::string(gettext("Total Size:")) + " 0 B/0 B");

    setCancelEnabled(true);
    setCloseEnabled(false);

    rebuildCopyingList();
    rebuildCopiedList();
}

void CopyView::updateProgress(std::size_t seriesCompleted, std::size_t seriesTotal,
                              const std::string& currentSeries)
{
    if (seriesTotal > 0) {
        progressBar_.set_fraction(
            static_cast<double>(seriesCompleted) / static_cast<double>(seriesTotal));
    }
    progressBar_.set_text(std::to_string(seriesCompleted) + "/" + std::to_string(seriesTotal));
    progressLabel_.set_text(std::string(gettext("Copying")) + ": " + currentSeries);
}

void CopyView::setFileProgress(const std::string& currentFile,
                               std::size_t filesCopied, std::size_t filesTotal,
                               std::uintmax_t bytesCopied, std::uintmax_t bytesTotal)
{
    currentFileLabel_.set_text(std::string(gettext("File:")) + " " + currentFile);
    fileCounterLabel_.set_text(std::string(gettext("Files:")) + " "
                               + std::to_string(filesCopied) + "/"
                               + std::to_string(filesTotal));
    totalSizeLabel_.set_text(std::string(gettext("Total Size:")) + " "
                             + util::formatSize(bytesCopied) + "/"
                             + util::formatSize(bytesTotal));
}

void CopyView::markSeriesCopied(const std::string& seriesName)
{
    auto it = std::find(pending_.begin(), pending_.end(), seriesName);
    if (it != pending_.end()) {
        pending_.erase(it);
    }
    copied_.push_back(seriesName);
    rebuildCopyingList();
    rebuildCopiedList();
}

void CopyView::setCancelEnabled(bool enabled)
{
    cancelButton_.set_sensitive(enabled);
}

void CopyView::setCloseEnabled(bool enabled)
{
    closeButton_.set_sensitive(enabled);
}

void CopyView::rebuildCopyingList()
{
    for (auto* child : copyingList_.get_children()) {
        copyingList_.remove(*child);
    }
    for (const auto& name : pending_) {
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
        auto* icon = Gtk::manage(new Gtk::Image());
        icon->set_from_icon_name("video-x-generic", Gtk::ICON_SIZE_BUTTON);
        row->pack_start(*icon, Gtk::PACK_SHRINK);
        auto* label = Gtk::manage(new Gtk::Label(name));
        label->set_halign(Gtk::ALIGN_START);
        row->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);
        copyingList_.append(*row);
    }
    copyingList_.show_all();
}

void CopyView::rebuildCopiedList()
{
    for (auto* child : copiedList_.get_children()) {
        copiedList_.remove(*child);
    }
    for (const auto& name : copied_) {
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
        auto* icon = Gtk::manage(new Gtk::Image());
        icon->set_from_icon_name("video-x-generic", Gtk::ICON_SIZE_BUTTON);
        row->pack_start(*icon, Gtk::PACK_SHRINK);
        auto* label = Gtk::manage(new Gtk::Label(name));
        label->set_halign(Gtk::ALIGN_START);
        row->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);
        copiedList_.append(*row);
    }
    copiedList_.show_all();
}

} // namespace mediateca::ui
