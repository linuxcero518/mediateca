#include "ui/MainView.hpp"

#include <thread>

#include <giomm/appinfo.h>
#include <glibmm.h>
#include <gtkmm/messagedialog.h>

#include "core/Devices.hpp"
#include "core/Scanner.hpp"
#include "ui/Dialogs.hpp"
#include "util/Files.hpp"
#include "util/Format.hpp"

namespace mediateca::ui {

MainView::MainView(Gtk::Window& window, app::Config& config)
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL),
      window_(window),
      config_(config),
      priceCalc_(config.priceTable, config.minPrice)
{
    set_margin_start(6);
    set_margin_end(6);
    set_margin_top(6);
    set_margin_bottom(6);

    panedLeft_.set_orientation(Gtk::ORIENTATION_HORIZONTAL);
    panedRight_.set_orientation(Gtk::ORIENTATION_HORIZONTAL);

    leftPanel_.set_size_request(140, -1);
    rightPanel_.set_size_request(180, -1);
    centerPanel_.set_size_request(260, -1);

    panedLeft_.pack1(leftPanel_, true, true);
    panedLeft_.pack2(centerPanel_, true, true);

    panedRight_.pack1(panedLeft_, true, true);
    panedRight_.pack2(rightPanel_, true, true);

    panedLeft_.set_position(180);
    panedRight_.set_position(620);

    pack_start(panedRight_, Gtk::PACK_EXPAND_WIDGET);

    leftPanel_.onSeriesSelected = [this](std::size_t idx) {
        onSeriesSelected(idx);
    };

    centerPanel_.onOpenFolder = [this]() {
        if (lastSelectedIndex_ >= series_.size()) {
            return;
        }
        const auto& path = series_[lastSelectedIndex_].path;
        try {
            const auto uri = Glib::filename_to_uri(path.string());
            Gio::AppInfo::launch_default_for_uri(uri);
        } catch (const Glib::Error&) {
        }
    };

    centerPanel_.onSelectFiles = [this](const model::Series& s) {
        onSelectFiles(s);
    };

    centerPanel_.onAddToCopy = [this](const model::Series& s,
                                      const std::vector<std::filesystem::path>& paths) {
        onAddToCopy(s, paths);
    };

    centerPanel_.onCancelScan = [this]() {
        scanCancel_.store(true);
    };

    rightPanel_.onExclude = [this]() { onExclude(); };
    rightPanel_.onClearQueue = [this]() { onClearQueue(); };
    rightPanel_.onStartCopy = [this]() { onStartCopy(); };
    rightPanel_.onToggleExcluded = [this](const model::QueueFile& f, bool excluded) {
        queue_.setExcluded(f, excluded);
        refreshQueueUI();
    };
    rightPanel_.onRequestDeviceList = []() {
        return core::listRemovableDevices();
    };

    scanDone_.connect([this]() {
        scanning_.store(false);
        series_ = std::move(scanResult_);
        scanResult_.clear();
        for (auto& s : series_) {
            s.price = priceCalc_.priceForBytes(s.sizeBytes);
        }
        leftPanel_.setSeries(series_);
        centerPanel_.showEmpty();
        lastSelectedIndex_ = static_cast<std::size_t>(-1);
    });

    queueChanged_.connect([this]() {
        refreshQueueUI();
    });

    rightPanel_.setDevices(core::listRemovableDevices());
    centerPanel_.showEmpty();
}

MainView::~MainView()
{
    scanCancel_.store(true);
}

void MainView::startInitialScan()
{
    scanAsync();
}

void MainView::clearQueue()
{
    queue_.clear();
    refreshQueueUI();
}

void MainView::showEmptyCentral()
{
    centerPanel_.showEmpty();
    leftPanel_.clearSelection();
    lastSelectedIndex_ = static_cast<std::size_t>(-1);
}

void MainView::updatePriceCalculator()
{
    priceCalc_ = model::PriceCalculator(config_.priceTable, config_.minPrice);
    for (auto& s : series_) {
        s.price = priceCalc_.priceForBytes(s.sizeBytes);
    }
    refreshQueueUI();
}

void MainView::scanAsync()
{
    if (scanning_.load()) {
        return;
    }
    scanning_.store(true);
    scanCancel_.store(false);

    centerPanel_.showScanning();

    std::thread([this]() {
        core::Scanner scanner;
        auto result = scanner.scan(config_.roots, &scanCancel_);
        scanResult_ = std::move(result);
        scanDone_.emit();
    }).detach();
}

void MainView::onSeriesSelected(std::size_t index)
{
    if (index >= series_.size()) {
        return;
    }
    lastSelectedIndex_ = index;
    series_[index].price = priceCalc_.priceForBytes(series_[index].sizeBytes);
    centerPanel_.showSeries(series_[index]);
}

void MainView::onSelectFiles(const model::Series& series)
{
    centerPanel_.showSelection(series);
}

void MainView::onAddToCopy(const model::Series& series,
                           const std::vector<std::filesystem::path>& paths)
{
    std::vector<model::QueueFile> files;
    files.reserve(paths.size());
    for (const auto& p : paths) {
        model::QueueFile f;
        f.name = p.filename().string();
        f.path = util::canonicalPath(p);
        std::error_code ec;
        f.sizeBytes = std::filesystem::file_size(p, ec);
        if (ec) {
            f.sizeBytes = 0;
        }
        files.push_back(f);
    }

    std::vector<std::string> dupNames;
    for (const auto& f : files) {
        if (queue_.contains(f)) {
            dupNames.push_back(f.name);
        }
    }

    if (!dupNames.empty()) {
        const bool addAnyway = dialogs::showDuplicatesWarning(window_, dupNames);
        if (!addAnyway) {
            std::vector<model::QueueFile> filtered;
            for (const auto& f : files) {
                if (!queue_.contains(f)) {
                    filtered.push_back(f);
                }
            }
            queue_.addFiles(series.name, series.path, filtered);
        } else {
            queue_.addFiles(series.name, series.path, files);
        }
    } else {
        queue_.addFiles(series.name, series.path, files);
    }

    refreshQueueUI();
}

void MainView::refreshQueueUI()
{
    rightPanel_.setQueue(queue_, config_.currency);
    const double price = priceCalc_.priceForBytes(queue_.totalBytes());
    rightPanel_.setTotalPrice(price, config_.currency);
}

void MainView::onExclude()
{
    queue_.removeExcluded();
    refreshQueueUI();
}

void MainView::onClearQueue()
{
    queue_.clear();
    refreshQueueUI();
}

void MainView::onStartCopy()
{
    const auto dest = rightPanel_.selectedDeviceMountPoint();
    if (dest.empty()) {
        Gtk::MessageDialog dlg(window_, gettext("Select a destination device first"),
                               false, Gtk::MESSAGE_WARNING, Gtk::BUTTONS_OK, true);
        dlg.run();
        return;
    }

    const auto freeBytes = core::freeSpaceAt(dest);
    const auto totalBytes = queue_.totalBytes();
    if (totalBytes > freeBytes) {
        dialogs::showSpaceLimitReached(window_);
        return;
    }

    std::vector<std::string> names;
    for (const auto& item : queue_.items()) {
        names.push_back(item.seriesName);
    }

    if (onRequestCopyView) {
        onRequestCopyView(names);
    }
}

} // namespace mediateca::ui