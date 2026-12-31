#pragma once

#include <gtkmm/box.h>
#include <gtkmm/paned.h>
#include <gtkmm/window.h>

#include <glibmm/dispatcher.h>

#include <atomic>
#include <functional>
#include <vector>

#include "app/Config.hpp"
#include "model/CopyQueue.hpp"
#include "model/PriceCalculator.hpp"
#include "model/Series.hpp"
#include "ui/CenterPanel.hpp"
#include "ui/LeftPanel.hpp"
#include "ui/RightPanel.hpp"

namespace mediateca::ui {

class MainView : public Gtk::Box {
public:
    MainView(Gtk::Window& window, app::Config& config);
    ~MainView() override;

    void startInitialScan();
    void clearQueue();
    void showEmptyCentral();
    void updatePriceCalculator();

    const model::CopyQueue& queue() const { return queue_; }
    std::filesystem::path selectedDevice() const {
        return rightPanel_.selectedDeviceMountPoint();
    }
    const app::Config& config() const { return config_; }

    std::function<void()> onCopyFinished;
    std::function<void(const std::vector<std::string>&)> onRequestCopyView;

private:
    void scanAsync();
    void onSeriesSelected(std::size_t index);
    void onSelectFiles(const model::Series& series);
    void onAddToCopy(const model::Series& series,
                     const std::vector<std::filesystem::path>& paths);
    void refreshQueueUI();
    void onExclude();
    void onClearQueue();
    void onStartCopy();

    Gtk::Window& window_;
    app::Config& config_;

    Gtk::Paned panedLeft_;
    Gtk::Paned panedRight_;

    LeftPanel leftPanel_;
    CenterPanel centerPanel_;
    RightPanel rightPanel_;

    std::vector<model::Series> series_;
    model::CopyQueue queue_;
    model::PriceCalculator priceCalc_;

    std::size_t lastSelectedIndex_ = static_cast<std::size_t>(-1);

    std::atomic<bool> scanCancel_{false};
    std::atomic<bool> scanning_{false};

    Glib::Dispatcher scanDone_;
    std::vector<model::Series> scanResult_;

    Glib::Dispatcher queueChanged_;
};

} // namespace mediateca::ui