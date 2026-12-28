#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/progressbar.h>
#include <gtkmm/scrolledwindow.h>

#include <glibmm/dispatcher.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace mediateca::ui {

struct CopyFileEntry {
    std::string name;
    std::filesystem::path path;
    std::uintmax_t sizeBytes = 0;
};

class CopyView : public Gtk::Box {
public:
    CopyView();
    ~CopyView() override;

    void start(const std::vector<CopyFileEntry>& files);

    void updateProgress(std::uintmax_t bytesCopied, std::uintmax_t bytesTotal,
                        double bytesPerSecond, double etaSeconds,
                        std::size_t filesCopied, std::size_t filesTotal,
                        std::size_t seriesCompleted, std::size_t seriesTotal,
                        const std::string& currentSeries,
                        const std::string& currentFile);

    void markFileCopied(const std::string& fileName);

    void setCancelEnabled(bool enabled);
    void setCloseEnabled(bool enabled);

    std::function<void()> onCancel;
    std::function<void()> onClose;

private:
    struct RowWidgets {
        Gtk::Image* icon = nullptr;
        Gtk::Label* nameLabel = nullptr;
    };

    void rebuildCopyingList();
    void rebuildCopiedList();
    void attachIcon(Gtk::Box* row, const CopyFileEntry& entry, RowWidgets& out);
    void enqueueThumbnail(const std::filesystem::path& path);
    void workerLoop();
    void stopWorker();

    Gtk::ProgressBar progressBar_;
    Gtk::Label currentLabel_;
    Gtk::Box countersBox_{Gtk::ORIENTATION_HORIZONTAL, 12};
    Gtk::Label fileCounterLabel_;
    Gtk::Label sizeCounterLabel_;
    Gtk::Label speedLabel_;
    Gtk::Label etaLabel_;

    Gtk::Label copyingHeader_;
    Gtk::ScrolledWindow copyingScroll_;
    Gtk::ListBox copyingList_;

    Gtk::Label copiedHeader_;
    Gtk::ScrolledWindow copiedScroll_;
    Gtk::ListBox copiedList_;

    Gtk::Button cancelButton_;
    Gtk::Button closeButton_;

    std::vector<CopyFileEntry> pending_;
    std::vector<CopyFileEntry> copied_;
    std::vector<RowWidgets> copyingRows_;
    std::vector<RowWidgets> copiedRows_;

    // Thumbnail worker.
    std::thread worker_;
    std::mutex workerMutex_;
    std::condition_variable workerCv_;
    std::deque<std::filesystem::path> queue_;
    std::atomic<bool> stop_{false};

    Glib::Dispatcher thumbReady_;
    std::pair<std::string, Glib::RefPtr<Gdk::Pixbuf>> lastThumb_;
    std::mutex thumbMutex_;
};

} // namespace mediateca::ui