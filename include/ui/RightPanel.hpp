#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/menu.h>
#include <gtkmm/scrolledwindow.h>

#include <functional>
#include <memory>
#include <vector>

#include "core/Devices.hpp"
#include "model/CopyQueue.hpp"

namespace mediateca::ui {

class RightPanel : public Gtk::Box {
public:
    RightPanel();

    void setDevices(const std::vector<core::Device>& devices);
    void setQueue(const model::CopyQueue& queue, const std::string& currency);
    void setTotalPrice(double price, const std::string& currency);

    std::filesystem::path selectedDeviceMountPoint() const;

    std::function<std::vector<core::Device>()> onRequestDeviceList;

    std::function<void()> onExclude;
    std::function<void()> onClearQueue;
    std::function<void()> onStartCopy;
    std::function<void(const model::QueueFile&, bool)> onToggleExcluded;

private:
    void buildDeviceSelector();
    void buildQueueArea();
    void buildTotalsArea();
    void rebuildDeviceMenu();
    void updateExcludeButton();

    Gtk::Box deviceBox_{Gtk::ORIENTATION_VERTICAL, 2};
    Gtk::Box deviceButtonBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label deviceLabel_;
    Gtk::Button deviceButton_;
    Gtk::Label deviceNameLabel_;
    Gtk::Label deviceFreeLabel_;
    Gtk::Menu deviceMenu_;

    std::vector<core::Device> devices_;
    std::size_t selectedDeviceIndex_ = static_cast<std::size_t>(-1);

    Gtk::ScrolledWindow scrolled_;
    Gtk::ListBox listBox_;

    Gtk::Box totalsBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label totalSizeLabel_;
    Gtk::Label totalPriceLabel_;
    Gtk::Button excludeButton_;
    Gtk::Button clearButton_;
    Gtk::Button startButton_;

    struct RowInfo {
        std::size_t itemIndex = 0;
        std::size_t fileIndex = 0;
        model::QueueFile file;
    };
    std::vector<RowInfo> rowInfo_;
};

} // namespace mediateca::ui
