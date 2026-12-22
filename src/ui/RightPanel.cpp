#include "ui/RightPanel.hpp"

#include <gtkmm/separator.h>
#include <libintl.h>

#include "util/Format.hpp"

namespace mediateca::ui {

RightPanel::RightPanel()
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    buildDeviceSelector();
    buildQueueArea();
    buildTotalsArea();

    deviceMenu_.signal_show().connect([this]() {
        if (onRequestDeviceList) {
            const auto fresh = onRequestDeviceList();
            setDevices(fresh);
        } else {
            rebuildDeviceMenu();
        }
    });
}

void RightPanel::buildDeviceSelector()
{
    deviceLabel_.set_text(gettext("Destination:"));
    deviceLabel_.set_halign(Gtk::ALIGN_START);
    deviceBox_.pack_start(deviceLabel_, Gtk::PACK_SHRINK);

    deviceNameLabel_.set_ellipsize(Pango::ELLIPSIZE_END);
    deviceNameLabel_.set_max_width_chars(18);
    deviceNameLabel_.set_halign(Gtk::ALIGN_START);
    deviceButton_.add(deviceNameLabel_);
    deviceButton_.set_halign(Gtk::ALIGN_FILL);
    deviceButton_.signal_clicked().connect([this]() {
        deviceMenu_.popup_at_widget(&deviceButton_, Gdk::GRAVITY_SOUTH_WEST,
                                    Gdk::GRAVITY_NORTH_WEST, nullptr);
    });
    deviceButtonBox_.pack_start(deviceButton_, Gtk::PACK_EXPAND_WIDGET);

    deviceBox_.pack_start(deviceButtonBox_, Gtk::PACK_SHRINK);

    deviceFreeLabel_.set_halign(Gtk::ALIGN_START);
    deviceBox_.pack_start(deviceFreeLabel_, Gtk::PACK_SHRINK);

    pack_start(deviceBox_, Gtk::PACK_SHRINK);
}

void RightPanel::buildQueueArea()
{
    scrolled_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    scrolled_.add(listBox_);
    pack_start(scrolled_, Gtk::PACK_EXPAND_WIDGET);
}

void RightPanel::buildTotalsArea()
{
    totalsBox_.pack_start(totalSizeLabel_, Gtk::PACK_SHRINK);
    totalsBox_.pack_start(totalPriceLabel_, Gtk::PACK_SHRINK);
    pack_start(totalsBox_, Gtk::PACK_SHRINK);

    excludeButton_.set_label(gettext("Exclude"));
    excludeButton_.set_sensitive(false);
    excludeButton_.signal_clicked().connect([this]() {
        if (onExclude) {
            onExclude();
        }
    });
    pack_start(excludeButton_, Gtk::PACK_SHRINK);

    clearButton_.set_label(gettext("Clear queue"));
    clearButton_.set_sensitive(false);
    clearButton_.signal_clicked().connect([this]() {
        if (onClearQueue) {
            onClearQueue();
        }
    });
    pack_start(clearButton_, Gtk::PACK_SHRINK);

    startButton_.set_label(gettext("Start copy"));
    startButton_.set_sensitive(false);
    startButton_.signal_clicked().connect([this]() {
        if (onStartCopy) {
            onStartCopy();
        }
    });
    pack_start(startButton_, Gtk::PACK_SHRINK);
}

void RightPanel::setDevices(const std::vector<core::Device>& devices)
{
    devices_ = devices;
    selectedDeviceIndex_ = devices_.empty() ? static_cast<std::size_t>(-1) : 0;

    rebuildDeviceMenu();

    if (devices_.empty()) {
        deviceNameLabel_.set_text(gettext("No device"));
        deviceFreeLabel_.set_text("");
    } else {
        const auto& d = devices_[selectedDeviceIndex_];
        deviceNameLabel_.set_text(d.name);
        deviceFreeLabel_.set_text(util::formatSize(d.freeBytes) + " " + gettext("free"));
    }
}

void RightPanel::rebuildDeviceMenu()
{
    for (auto* child : deviceMenu_.get_children()) {
        deviceMenu_.remove(*child);
    }

    for (std::size_t i = 0; i < devices_.size(); ++i) {
        const auto& d = devices_[i];
        auto* item = Gtk::manage(new Gtk::MenuItem(
            d.name + " (" + util::formatSize(d.freeBytes) + " " + gettext("free") + ")"));
        item->signal_activate().connect([this, i]() {
            selectedDeviceIndex_ = i;
            const auto& dev = devices_[i];
            deviceNameLabel_.set_text(dev.name);
            deviceFreeLabel_.set_text(util::formatSize(dev.freeBytes) + " " + gettext("free"));
        });
        deviceMenu_.append(*item);
    }
    deviceMenu_.show_all();
}

void RightPanel::setQueue(const model::CopyQueue& queue, const std::string& currency)
{
    for (auto* child : listBox_.get_children()) {
        listBox_.remove(*child);
    }
    rowInfo_.clear();

    for (std::size_t itemIdx = 0; itemIdx < queue.items().size(); ++itemIdx) {
        const auto& item = queue.items()[itemIdx];

        auto* header = Gtk::manage(new Gtk::Label(item.seriesName));
        header->set_halign(Gtk::ALIGN_START);
        header->set_margin_top(4);
        listBox_.append(*header);

        for (std::size_t fileIdx = 0; fileIdx < item.files.size(); ++fileIdx) {
            const auto& f = item.files[fileIdx];

            auto* rowBox = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
            rowBox->set_margin_start(12);

            auto* nameLabel = Gtk::manage(new Gtk::Label(f.name));
            nameLabel->set_halign(Gtk::ALIGN_START);
            rowBox->pack_start(*nameLabel, Gtk::PACK_EXPAND_WIDGET);

            auto* sizeLabel = Gtk::manage(new Gtk::Label(util::formatSize(f.sizeBytes)));
            rowBox->pack_start(*sizeLabel, Gtk::PACK_SHRINK);

            auto* check = Gtk::manage(new Gtk::CheckButton());
            check->set_active(queue.isExcluded(f));
            check->signal_toggled().connect([this, check, f]() {
                if (onToggleExcluded) {
                    onToggleExcluded(f, check->get_active());
                }
                updateExcludeButton();
            });
            rowBox->pack_start(*check, Gtk::PACK_SHRINK);

            listBox_.append(*rowBox);

            RowInfo info;
            info.itemIndex = itemIdx;
            info.fileIndex = fileIdx;
            info.file = f;
            rowInfo_.push_back(info);
        }
    }

    listBox_.show_all();
    totalSizeLabel_.set_text(std::string(gettext("Total:")) + " " + util::formatSize(queue.totalBytes()));
    const bool hasItems = !queue.empty();
    startButton_.set_sensitive(hasItems);
    clearButton_.set_sensitive(hasItems);
    updateExcludeButton();
    (void)currency;
}

void RightPanel::setTotalPrice(double price, const std::string& currency)
{
    totalPriceLabel_.set_text(util::formatPrice(price, currency));
}

void RightPanel::updateExcludeButton()
{
    bool anyChecked = false;
    for (auto* child : listBox_.get_children()) {
        if (auto* box = dynamic_cast<Gtk::Box*>(child)) {
            for (auto* inner : box->get_children()) {
                if (auto* check = dynamic_cast<Gtk::CheckButton*>(inner)) {
                    if (check->get_active()) {
                        anyChecked = true;
                        break;
                    }
                }
            }
        }
        if (anyChecked) {
            break;
        }
    }
    excludeButton_.set_sensitive(anyChecked);
}

std::filesystem::path RightPanel::selectedDeviceMountPoint() const
{
    if (selectedDeviceIndex_ >= devices_.size()) {
        return {};
    }
    return devices_[selectedDeviceIndex_].mountPoint;
}

} // namespace mediateca::ui
