#include "ui/MainWindow.hpp"

#include <thread>

#include <gtkmm/button.h>
#include <gtkmm/image.h>
#include <gtkmm/messagedialog.h>

#include <libintl.h>

#include "model/PriceCalculator.hpp"
#include "setup/SetupWizard.hpp"
#include "ui/Dialogs.hpp"
#include "util/Format.hpp"

#if defined(_WIN32)
#include <windows.h>
#include <mmsystem.h>
#else
#include <cstdlib>
#endif

namespace mediateca::ui {

namespace {

void playCompletionSound()
{
#if defined(_WIN32)
    PlaySoundA("SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC);
#else
    if (std::system("canberra-gtk-play -i complete >/dev/null 2>&1") == 0) {
        return;
    }
    if (std::system("paplay /usr/share/sounds/freedesktop/stereo/complete.oga >/dev/null 2>&1") == 0) {
        return;
    }
    std::system("aplay /usr/share/sounds/alsa/Front_Center.wav >/dev/null 2>&1");
#endif
}

} // namespace

MainWindow::MainWindow(app::Config& config, bool launchSetup)
    : config_(config)
{
    set_title(gettext("Mediateca"));
    set_default_size(config_.window.width, config_.window.height);
    if (config_.window.maximized) {
        maximize();
    }

    buildHeaderBar();
    buildStack();

    add(stack_);
    show_all();

    backButton_->set_visible(false);

    const bool firstRun = !std::filesystem::exists(app::Config::defaultPath());
    if (launchSetup || firstRun) {
        stack_.set_visible_child(*setupWizard_);
    } else {
        stack_.set_visible_child(*mainView_);
        mainView_->startInitialScan();
    }
}

void MainWindow::buildHeaderBar()
{
    headerBar_.set_title(gettext("Mediateca"));
    headerBar_.set_show_close_button(true);

    settingsButton_ = Gtk::manage(new Gtk::Button());
    settingsButton_->set_image_from_icon_name("emblem-system", Gtk::ICON_SIZE_BUTTON);
    settingsButton_->set_tooltip_text(gettext("Settings"));
    settingsButton_->signal_clicked().connect(
        sigc::mem_fun(*this, &MainWindow::onSettingsClicked));
    headerBar_.pack_end(*settingsButton_);

    backButton_ = Gtk::manage(new Gtk::Button());
    backButton_->set_image_from_icon_name("go-previous", Gtk::ICON_SIZE_BUTTON);
    backButton_->set_tooltip_text(gettext("Back"));
    backButton_->signal_clicked().connect(
        sigc::mem_fun(*this, &MainWindow::onSettingsBack));
    headerBar_.pack_end(*backButton_);
    backButton_->set_no_show_all(true);
    backButton_->set_visible(false);

    set_titlebar(headerBar_);
}

void MainWindow::buildStack()
{
    stack_.set_transition_type(Gtk::STACK_TRANSITION_TYPE_CROSSFADE);
    stack_.set_transition_duration(200);

    mainView_ = std::make_unique<MainView>(*this, config_);
    mainView_->onCopyFinished = [this]() {
        stack_.set_visible_child(*mainView_);
        headerBar_.set_visible(true);
    };
    mainView_->onRequestCopyView = [this](const std::vector<std::string>& names) {
        onRequestCopyView(names);
    };
    stack_.add(*mainView_, "main");

    settingsView_ = std::make_unique<SettingsView>(config_);
    settingsView_->onBack = [this]() { onSettingsBack(); };
    settingsView_->onApplied = [this]() { onSettingsApplied(); };
    stack_.add(*settingsView_, "settings");

    copyView_ = std::make_unique<CopyView>();
    copyView_->onCancel = [this]() { onCopyCancelRequested(); };
    copyView_->onClose = [this]() { onCopyCloseRequested(); };
    stack_.add(*copyView_, "copy");

    setupWizard_ = std::make_unique<setup::SetupWizard>(config_);
    setupWizard_->onFinished = [this]() {
        stack_.set_visible_child(*mainView_);
        mainView_->startInitialScan();
    };
    stack_.add(*setupWizard_, "setup");

    copyProgressDispatcher_.connect([this]() {
        const auto& p = lastProgress_;
        copyView_->updateProgress(p.bytesCopied, p.bytesTotal,
                                  p.bytesPerSecond, p.etaSeconds,
                                  p.filesCopied, p.filesTotal,
                                  p.seriesCompleted, p.seriesTotal,
                                  p.currentSeries, p.currentFile);

        if (!lastMarkedFile_.empty() && lastMarkedFile_ != p.currentFile) {
            copyView_->markFileCopied(lastMarkedFile_);
        }
        if (!p.currentFile.empty()) {
            lastMarkedFile_ = p.currentFile;
        }
    });

    copyFinishedDispatcher_.connect([this]() {
        onCopyFinished(copyFinalStatus_);
    });

    overwriteRequestDispatcher_.connect([this]() {
        if (overwritePromise_) {
            const bool answer = dialogs::showOverwriteQuestion(
                *this, std::filesystem::path(overwriteDestination_));
            overwritePromise_->set_value(answer);
            overwritePromise_.reset();
        }
    });
}

void MainWindow::onSettingsClicked()
{
    settingsView_->reload();
    stack_.set_visible_child(*settingsView_);
    settingsButton_->set_visible(false);
    backButton_->set_visible(true);
}

void MainWindow::onSettingsBack()
{
    stack_.set_visible_child(*mainView_);
    settingsButton_->set_visible(true);
    backButton_->set_visible(false);
}

void MainWindow::onSettingsApplied()
{
    if (settingsView_->windowSettingsChanged()) {
        resize(config_.window.width, config_.window.height);
        if (config_.window.maximized) {
            maximize();
        } else {
            unmaximize();
        }
    }
    mainView_->updatePriceCalculator();
    mainView_->startInitialScan();
}

void MainWindow::onRequestCopyView(const std::vector<std::string>& seriesNames)
{
    (void)seriesNames;

    std::vector<CopyFileEntry> files;
    for (const auto& item : mainView_->queue().items()) {
        for (const auto& f : item.files) {
            if (mainView_->queue().isExcluded(f)) {
                continue;
            }
            CopyFileEntry e;
            e.name = f.name;
            e.path = f.path;
            e.sizeBytes = f.sizeBytes;
            files.push_back(std::move(e));
        }
    }

    copyView_->start(files);
    stack_.set_visible_child(*copyView_);
    settingsButton_->set_visible(false);
    backButton_->set_visible(false);

    copyQueue_ = std::make_shared<model::CopyQueue>(mainView_->queue());
    const auto dest = mainView_->selectedDevice();

    copySizeText_ = util::formatSize(copyQueue_->totalBytes());
    const model::PriceCalculator pc(mainView_->config().priceTable,
                                    mainView_->config().minPrice);
    copyPriceText_ = util::formatPrice(pc.priceForBytes(copyQueue_->totalBytes()),
                                       mainView_->config().currency);
    copyDestination_ = dest.string();

    copyCancel_.store(false);
    copyRunning_.store(true);
    lastSeriesCompleted_ = 0;
    lastMarkedFile_.clear();

    auto queuePtr = copyQueue_;
    std::thread([this, queuePtr, dest]() {
        core::CopyManager manager;
        auto status = manager.run(
            *queuePtr, dest,
            [this](const core::CopyProgress& p) {
                lastProgress_ = p;
                copyProgressDispatcher_.emit();
            },
            [this](const std::filesystem::path& dst) {
                return requestOverwriteOnMainThread(dst);
            },
            &copyCancel_);
        copyFinalStatus_ = status;
        copyFinishedDispatcher_.emit();
    }).detach();
}

bool MainWindow::requestOverwriteOnMainThread(const std::filesystem::path& destination)
{
    auto promise = std::make_shared<std::promise<bool>>();
    overwriteDestination_ = destination.string();
    overwritePromise_ = promise;
    overwriteRequestDispatcher_.emit();
    auto future = promise->get_future();
    return future.get();
}

void MainWindow::onCopyProgress(const core::CopyProgress& progress)
{
    lastProgress_ = progress;
    copyProgressDispatcher_.emit();
}

void MainWindow::onCopyFinished(core::CopyStatus status)
{
    copyRunning_.store(false);
    copyCancel_.store(false);

    if (status == core::CopyStatus::Completed) {
        playCompletionSound();
        dialogs::showCopyCompleted(*this, copySizeText_, copyPriceText_);
    } else if (status == core::CopyStatus::Cancelled) {
        Gtk::MessageDialog dlg(*this, gettext("Copy cancelled"), false,
                               Gtk::MESSAGE_INFO, Gtk::BUTTONS_OK, true);
        dlg.run();
    } else {
        showCopyError(status, lastProgress_.lastErrorPath.string());
    }

    mainView_->clearQueue();
    mainView_->showEmptyCentral();
    stack_.set_visible_child(*mainView_);
    settingsButton_->set_visible(true);
    backButton_->set_visible(false);
}

void MainWindow::showCopyError(core::CopyStatus status, const std::string& path)
{
    std::string title;
    std::string message;

    switch (status) {
    case core::CopyStatus::ErrorNotFound:
        title = gettext("File not found");
        message = gettext("A file could not be found during the copy:");
        break;
    case core::CopyStatus::ErrorPermission:
        title = gettext("Permission denied");
        message = gettext("Permission was denied while copying:");
        break;
    case core::CopyStatus::ErrorNoSpace:
        title = gettext("No space left on device");
        message = gettext("The destination device ran out of space while copying:");
        break;
    default:
        title = gettext("Copy failed");
        message = gettext("An error occurred while copying:");
        break;
    }

    Gtk::MessageDialog dlg(*this, title, false,
                           Gtk::MESSAGE_ERROR, Gtk::BUTTONS_OK, true);
    if (!path.empty()) {
        dlg.set_secondary_text(message + "\n" + path);
    } else {
        dlg.set_secondary_text(message);
    }
    dlg.run();
}

void MainWindow::onCopyCancelRequested()
{
    if (!copyRunning_.load()) {
        return;
    }
    if (dialogs::showCancelCopyConfirmation(*this)) {
        copyCancel_.store(true);
    }
}

void MainWindow::onCopyCloseRequested()
{
    mainView_->clearQueue();
    mainView_->showEmptyCentral();
    stack_.set_visible_child(*mainView_);
    settingsButton_->set_visible(true);
    backButton_->set_visible(false);
}

} // namespace mediateca::ui