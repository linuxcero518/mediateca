#include "ui/FileSelectionView.hpp"

#include <algorithm>
#include <system_error>

#include <gdkmm/pixbuf.h>
#include <gdkmm/types.h>
#include <gtkmm/adjustment.h>
#include <gtkmm/eventbox.h>
#include <libintl.h>

#include "core/ThumbnailCache.hpp"
#include "core/Thumbnailer.hpp"
#include "util/Files.hpp"
#include "util/Format.hpp"

namespace mediateca::ui {

FileSelectionView::FileSelectionView()
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    titleLabel_.set_halign(Gtk::ALIGN_START);
    topBox_.pack_start(titleLabel_, Gtk::PACK_EXPAND_WIDGET);

    selectAllButton_.set_label(gettext("Select all"));
    selectAllButton_.signal_clicked().connect([this]() {
        const bool allSelected = !rows_.empty()
            && std::all_of(rows_.begin(), rows_.end(),
                           [](const VideoRow& r) { return r.check && r.check->get_active(); });
        setAllChecked(!allSelected);
        updateSelectedTotal();
    });
    topBox_.pack_start(selectAllButton_, Gtk::PACK_SHRINK);
    pack_start(topBox_, Gtk::PACK_SHRINK);

    scrolled_.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    scrolled_.set_hexpand(true);
    scrolled_.add(listBox_);
    scrolled_.get_vadjustment()->signal_value_changed().connect(
        sigc::mem_fun(*this, &FileSelectionView::onScrollChanged));
    pack_start(scrolled_, Gtk::PACK_EXPAND_WIDGET);

    listBox_.set_hexpand(true);

    backButton_.set_label(gettext("Back"));
    backButton_.signal_clicked().connect([this]() {
        if (onBack) {
            onBack();
        }
    });
    bottomBox_.pack_start(backButton_, Gtk::PACK_SHRINK);

    totalLabel_.set_halign(Gtk::ALIGN_CENTER);
    bottomBox_.pack_start(totalLabel_, Gtk::PACK_EXPAND_WIDGET);

    addButton_.set_label(gettext("Add to copy"));
    addButton_.set_sensitive(false);
    addButton_.signal_clicked().connect([this]() {
        std::vector<std::filesystem::path> selected;
        for (const auto& r : rows_) {
            if (r.check && r.check->get_active()) {
                selected.push_back(r.path);
            }
        }
        if (onAddToCopy) {
            onAddToCopy(selected);
        }
    });
    bottomBox_.pack_start(addButton_, Gtk::PACK_SHRINK);
    pack_start(bottomBox_, Gtk::PACK_SHRINK);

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
        for (auto& r : rows_) {
            if (r.path.string() == key && r.icon) {
                r.icon->set(pixbuf);
                break;
            }
        }
    });
}

FileSelectionView::~FileSelectionView()
{
    stopWorker();
}

void FileSelectionView::stopWorker()
{
    stop_.store(true);
    workerCv_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
}

void FileSelectionView::workerLoop()
{
    while (true) {
        std::pair<std::string, std::filesystem::path> task;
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

        auto pixbuf = core::Thumbnailer::generate(task.second, 64);
        if (pixbuf) {
            core::ThumbnailCache::instance().put(task.second, *pixbuf);
            {
                std::lock_guard<std::mutex> lock(thumbMutex_);
                lastThumb_ = {task.first, *pixbuf};
            }
            thumbReady_.emit();
        } else {
            core::ThumbnailCache::instance().markFailed(task.second);
        }
    }
}

void FileSelectionView::setSeries(const std::string& seriesName,
                                  const std::filesystem::path& seriesPath)
{
    seriesName_ = seriesName;
    seriesPath_ = seriesPath;
    rows_.clear();

    for (auto* child : listBox_.get_children()) {
        listBox_.remove(*child);
    }

    titleLabel_.set_text(std::string(gettext("Select files from:")) + " " + seriesName_);

    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(seriesPath_, ec)) {
        if (ec) {
            break;
        }
        if (!entry.is_regular_file(ec) || ec) {
            continue;
        }
        if (!util::isVideoFile(entry.path())) {
            continue;
        }

        VideoRow row;
        row.path = entry.path();
        row.sizeBytes = entry.file_size(ec);
        if (ec) {
            row.sizeBytes = 0;
            ec.clear();
        }

        auto* rowBox = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
        rowBox->set_margin_start(4);
        rowBox->set_margin_end(4);
        rowBox->set_margin_top(2);
        rowBox->set_margin_bottom(2);
        rowBox->set_hexpand(true);

        auto* icon = Gtk::manage(new Gtk::Image());
        icon->set_from_icon_name("video-x-generic", Gtk::ICON_SIZE_BUTTON);
        icon->set_pixel_size(64);
        rowBox->pack_start(*icon, Gtk::PACK_SHRINK);

        auto* nameLabel = Gtk::manage(new Gtk::Label(row.path.filename().string()));
        nameLabel->set_halign(Gtk::ALIGN_FILL);
        nameLabel->set_xalign(0.0);
        nameLabel->set_hexpand(true);
        nameLabel->set_ellipsize(Pango::ELLIPSIZE_END);
        rowBox->pack_start(*nameLabel, Gtk::PACK_EXPAND_WIDGET);

        auto* sizeLabel = Gtk::manage(new Gtk::Label(util::formatSize(row.sizeBytes)));
        rowBox->pack_start(*sizeLabel, Gtk::PACK_SHRINK);

        auto* check = Gtk::manage(new Gtk::CheckButton());
        check->set_active(false);
        check->signal_toggled().connect([this]() {
            updateSelectedTotal();
        });
        rowBox->pack_start(*check, Gtk::PACK_SHRINK);

        auto* eventBox = Gtk::manage(new Gtk::EventBox());
        eventBox->add(*rowBox);
        eventBox->set_visible_window(false);
        eventBox->set_hexpand(true);
        eventBox->signal_button_press_event().connect(
            [check](GdkEventButton* event) -> bool {
                if (event->type == GDK_BUTTON_PRESS && event->button == 1) {
                    check->set_active(!check->get_active());
                    return true;
                }
                return false;
            });

        row.check = check;
        row.icon = icon;
        row.nameLabel = nameLabel;
        rows_.push_back(row);

        listBox_.append(*eventBox);
    }

    listBox_.show_all();
    updateSelectedTotal();

    enqueueVisibleThumbnails();
}

void FileSelectionView::onScrollChanged()
{
    enqueueVisibleThumbnails();
}

void FileSelectionView::enqueueVisibleThumbnails()
{
    const auto adj = scrolled_.get_vadjustment();
    const double top = adj->get_value();
    const double bottom = top + adj->get_page_size();

    for (std::size_t i = 0; i < rows_.size(); ++i) {
        Gtk::Widget* child = listBox_.get_children()[i];
        const int y = child->get_allocation().get_y();
        const int h = child->get_allocation().get_height();
        if (y + h < top || y > bottom) {
            continue;
        }

        const auto& path = rows_[i].path;
        const auto key = path.string();

        if (auto cached = core::ThumbnailCache::instance().get(path)) {
            rows_[i].icon->set(*cached);
            continue;
        }
        if (core::ThumbnailCache::instance().isFailed(path)) {
            continue;
        }

        std::lock_guard<std::mutex> lock(workerMutex_);
        bool alreadyQueued = false;
        for (const auto& t : queue_) {
            if (t.second == path) {
                alreadyQueued = true;
                break;
            }
        }
        if (!alreadyQueued) {
            queue_.emplace_back(key, path);
        }
    }
    workerCv_.notify_one();
}

void FileSelectionView::setAllChecked(bool checked)
{
    for (auto& r : rows_) {
        if (r.check) {
            r.check->set_active(checked);
        }
    }
}

void FileSelectionView::updateSelectedTotal()
{
    std::uintmax_t total = 0;
    std::size_t count = 0;
    for (const auto& r : rows_) {
        if (r.check && r.check->get_active()) {
            total += r.sizeBytes;
            ++count;
        }
    }
    totalLabel_.set_text(
        std::to_string(count) + " " + gettext("selected") + ", " + util::formatSize(total));
    addButton_.set_sensitive(count > 0);

    const bool allSelected = !rows_.empty()
        && std::all_of(rows_.begin(), rows_.end(),
                       [](const VideoRow& r) { return r.check && r.check->get_active(); });
    selectAllButton_.set_label(allSelected ? gettext("Deselect all") : gettext("Select all"));
}

} // namespace mediateca::ui