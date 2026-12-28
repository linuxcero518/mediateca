#include "ui/CopyView.hpp"

#include <algorithm>
#include <cstdio>
#include <system_error>

#include <gdkmm/pixbuf.h>
#include <libintl.h>

#include "core/ThumbnailCache.hpp"
#include "core/Thumbnailer.hpp"
#include "util/Format.hpp"

namespace mediateca::ui {

namespace {

std::string formatEta(double seconds)
{
    if (seconds < 0.0 || seconds > 99 * 3600) {
        return "--:--";
    }
    const int total = static_cast<int>(seconds);
    const int h = total / 3600;
    const int m = (total % 3600) / 60;
    const int s = total % 60;
    char buf[32];
    if (h > 0) {
        std::snprintf(buf, sizeof(buf), "%d:%02d:%02d", h, m, s);
    } else {
        std::snprintf(buf, sizeof(buf), "%02d:%02d", m, s);
    }
    return std::string(buf);
}

} // namespace

CopyView::CopyView()
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    progressBar_.set_show_text(true);
    pack_start(progressBar_, Gtk::PACK_SHRINK);

    currentLabel_.set_halign(Gtk::ALIGN_START);
    currentLabel_.set_line_wrap(true);
    pack_start(currentLabel_, Gtk::PACK_SHRINK);

    countersBox_.pack_start(fileCounterLabel_, Gtk::PACK_SHRINK);
    countersBox_.pack_start(sizeCounterLabel_, Gtk::PACK_SHRINK);
    countersBox_.pack_start(speedLabel_, Gtk::PACK_SHRINK);
    countersBox_.pack_start(etaLabel_, Gtk::PACK_SHRINK);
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

    worker_ = std::thread([this]() { workerLoop(); });

    thumbReady_.connect([this]() {
        Glib::RefPtr<Gdk::Pixbuf> pixbuf;
        std::string key;
        {
            std::lock_guard<std::mutex> lock(thumbMutex_);
            key = lastThumb_.first;
            pixbuf = lastThumb_.second;
        }
        if (!pixbuf) {
            return;
        }
        for (std::size_t i = 0; i < pending_.size(); ++i) {
            if (pending_[i].path.string() == key && copyingRows_[i].icon) {
                copyingRows_[i].icon->set(pixbuf);
            }
        }
        for (std::size_t i = 0; i < copied_.size(); ++i) {
            if (copied_[i].path.string() == key && copiedRows_[i].icon) {
                copiedRows_[i].icon->set(pixbuf);
            }
        }
    });
}

CopyView::~CopyView()
{
    stopWorker();
}

void CopyView::stopWorker()
{
    stop_.store(true);
    workerCv_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
}

void CopyView::workerLoop()
{
    while (true) {
        std::filesystem::path task;
        {
            std::unique_lock<std::mutex> lock(workerMutex_);
            workerCv_.wait(lock, [this]() {
                return stop_.load() || !queue_.empty();
            });
            if (stop_.load() && queue_.empty()) {
                return;
            }
            task = queue_.front();
            queue_.pop_front();
        }

        auto pixbuf = core::Thumbnailer::generate(task, 64);
        if (pixbuf) {
            core::ThumbnailCache::instance().put(task, *pixbuf);
            {
                std::lock_guard<std::mutex> lock(thumbMutex_);
                lastThumb_ = {task.string(), *pixbuf};
            }
            thumbReady_.emit();
        } else {
            core::ThumbnailCache::instance().markFailed(task);
        }
    }
}

void CopyView::enqueueThumbnail(const std::filesystem::path& path)
{
    if (core::ThumbnailCache::instance().isFailed(path)) {
        return;
    }
    std::lock_guard<std::mutex> lock(workerMutex_);
    for (const auto& p : queue_) {
        if (p == path) {
            return;
        }
    }
    queue_.push_back(path);
    workerCv_.notify_one();
}

void CopyView::start(const std::vector<CopyFileEntry>& files)
{
    pending_ = files;
    copied_.clear();
    copyingRows_.clear();
    copiedRows_.clear();

    progressBar_.set_fraction(0.0);
    progressBar_.set_text("0%");
    currentLabel_.set_text("");
    fileCounterLabel_.set_text(std::string(gettext("Files:")) + " 0/0");
    sizeCounterLabel_.set_text(std::string(gettext("Total Size:")) + " 0 B/0 B");
    speedLabel_.set_text(std::string(gettext("Speed:")) + " 0 B/s");
    etaLabel_.set_text(std::string(gettext("ETA:")) + " --:--");

    setCancelEnabled(true);
    setCloseEnabled(false);

    rebuildCopyingList();
    rebuildCopiedList();
}

void CopyView::updateProgress(std::uintmax_t bytesCopied, std::uintmax_t bytesTotal,
                              double bytesPerSecond, double etaSeconds,
                              std::size_t filesCopied, std::size_t filesTotal,
                              std::size_t seriesCompleted, std::size_t seriesTotal,
                              const std::string& currentSeries,
                              const std::string& currentFile)
{
    const double fraction = (bytesTotal > 0)
        ? static_cast<double>(bytesCopied) / static_cast<double>(bytesTotal)
        : 0.0;
    progressBar_.set_fraction(fraction);
    progressBar_.set_text(std::to_string(static_cast<int>(fraction * 100.0)) + "%");

    currentLabel_.set_text(std::string(gettext("Copying")) + ": " + currentSeries
                           + " — " + currentFile);

    fileCounterLabel_.set_text(std::string(gettext("Files:")) + " "
                               + std::to_string(filesCopied) + "/"
                               + std::to_string(filesTotal));
    sizeCounterLabel_.set_text(std::string(gettext("Total Size:")) + " "
                               + util::formatSize(bytesCopied) + "/"
                               + util::formatSize(bytesTotal));
    speedLabel_.set_text(std::string(gettext("Speed:")) + " "
                         + util::formatSize(static_cast<std::uintmax_t>(bytesPerSecond)) + "/s");
    etaLabel_.set_text(std::string(gettext("ETA:")) + " " + formatEta(etaSeconds));

    (void)seriesCompleted;
    (void)seriesTotal;
}

void CopyView::markFileCopied(const std::string& fileName)
{
    auto it = std::find_if(pending_.begin(), pending_.end(),
                           [&](const CopyFileEntry& e) { return e.name == fileName; });
    if (it != pending_.end()) {
        copied_.push_back(*it);
        pending_.erase(it);
    }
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

void CopyView::attachIcon(Gtk::Box* row, const CopyFileEntry& entry, RowWidgets& out)
{
    auto* icon = Gtk::manage(new Gtk::Image());
    auto cached = core::ThumbnailCache::instance().get(entry.path);
    if (cached) {
        icon->set(*cached);
    } else {
        icon->set_from_icon_name("video-x-generic", Gtk::ICON_SIZE_BUTTON);
        icon->set_pixel_size(64);
        enqueueThumbnail(entry.path);
    }
    row->pack_start(*icon, Gtk::PACK_SHRINK);
    out.icon = icon;
}

void CopyView::rebuildCopyingList()
{
    for (auto* child : copyingList_.get_children()) {
        copyingList_.remove(*child);
    }
    copyingRows_.clear();

    for (const auto& entry : pending_) {
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
        RowWidgets widgets;
        attachIcon(row, entry, widgets);
        auto* label = Gtk::manage(new Gtk::Label(entry.name));
        label->set_halign(Gtk::ALIGN_START);
        label->set_xalign(0.0);
        row->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);
        auto* sizeLabel = Gtk::manage(new Gtk::Label(util::formatSize(entry.sizeBytes)));
        row->pack_start(*sizeLabel, Gtk::PACK_SHRINK);
        copyingList_.append(*row);
        copyingRows_.push_back(widgets);
    }
    copyingList_.show_all();
}

void CopyView::rebuildCopiedList()
{
    for (auto* child : copiedList_.get_children()) {
        copiedList_.remove(*child);
    }
    copiedRows_.clear();

    for (const auto& entry : copied_) {
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
        RowWidgets widgets;
        attachIcon(row, entry, widgets);
        auto* label = Gtk::manage(new Gtk::Label(entry.name));
        label->set_halign(Gtk::ALIGN_START);
        label->set_xalign(0.0);
        row->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);
        auto* sizeLabel = Gtk::manage(new Gtk::Label(util::formatSize(entry.sizeBytes)));
        row->pack_start(*sizeLabel, Gtk::PACK_SHRINK);
        copiedList_.append(*row);
        copiedRows_.push_back(widgets);
    }
    copiedList_.show_all();
}

} // namespace mediateca::ui