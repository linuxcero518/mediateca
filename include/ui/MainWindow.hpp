#pragma once

#include <gtkmm/headerbar.h>
#include <gtkmm/stack.h>
#include <gtkmm/window.h>

#include <glibmm/dispatcher.h>

#include <atomic>
#include <future>
#include <memory>
#include <string>
#include <vector>

#include "app/Config.hpp"
#include "core/CopyManager.hpp"
#include "model/CopyQueue.hpp"
#include "setup/SetupWizard.hpp"
#include "ui/CopyView.hpp"
#include "ui/MainView.hpp"
#include "ui/SettingsView.hpp"

namespace mediateca::ui {

class MainWindow : public Gtk::Window {
public:
    explicit MainWindow(app::Config& config, bool launchSetup);

private:
    void buildHeaderBar();
    void buildStack();

    void onSettingsClicked();
    void onSettingsBack();
    void onSettingsApplied();

    void onRequestCopyView(const std::vector<std::string>& seriesNames);
    void onCopyProgress(const core::CopyProgress& progress);
    void onCopyFinished(core::CopyStatus status);
    void onCopyCancelRequested();
    void onCopyCloseRequested();

    void showCopyError(core::CopyStatus status, const std::string& path);
    bool requestOverwriteOnMainThread(const std::filesystem::path& destination);

    app::Config& config_;

    Gtk::HeaderBar headerBar_;
    Gtk::Button* settingsButton_ = nullptr;
    Gtk::Button* backButton_ = nullptr;
    Gtk::Stack stack_;

    std::unique_ptr<MainView> mainView_;
    std::unique_ptr<SettingsView> settingsView_;
    std::unique_ptr<CopyView> copyView_;
    std::unique_ptr<setup::SetupWizard> setupWizard_;

    std::atomic<bool> copyCancel_{false};
    std::atomic<bool> copyRunning_{false};
    core::CopyProgress lastProgress_;
    std::size_t lastSeriesCompleted_ = 0;
    std::string lastMarkedFile_;
    std::string copyDestination_;
    std::string copySizeText_;
    std::string copyPriceText_;
    std::shared_ptr<model::CopyQueue> copyQueue_;

    Glib::Dispatcher copyProgressDispatcher_;
    Glib::Dispatcher copyFinishedDispatcher_;
    Glib::Dispatcher overwriteRequestDispatcher_;

    std::string overwriteDestination_;
    std::shared_ptr<std::promise<bool>> overwritePromise_;

    core::CopyStatus copyFinalStatus_ = core::CopyStatus::Completed;
};

} // namespace mediateca::ui