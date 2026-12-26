#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/scrolledwindow.h>

#include <glibmm/dispatcher.h>

#include <atomic>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace mediateca::ui {

class FileSelectionView : public Gtk::Box {
public:
    FileSelectionView();
    ~FileSelectionView() override;

    void setSeries(const std::string& seriesName,
                   const std::filesystem::path& seriesPath);

    std::function<void()> onBack;
    std::function<void(const std::vector<std::filesystem::path>&)> onAddToCopy;

private:
    struct VideoRow {
        std::filesystem::path path;
        std::uintmax_t sizeBytes = 0;
        Gtk::CheckButton* check = nullptr;
        Gtk::Image* icon = nullptr;
        Gtk::Label* nameLabel = nullptr;
    };

    void rebuildList();
    void updateSelectedTotal();
    void setAllChecked(bool checked);
    void onScrollChanged();
    void enqueueVisibleThumbnails();

    void workerLoop();
    void stopWorker();

    std::string seriesName_;
    std::filesystem::path seriesPath_;
    std::vector<VideoRow> rows_;

    Gtk::Box topBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label titleLabel_;
    Gtk::Button selectAllButton_;

    Gtk::ScrolledWindow scrolled_;
    Gtk::ListBox listBox_;

    Gtk::Box bottomBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button backButton_;
    Gtk::Label totalLabel_;
    Gtk::Button addButton_;

    std::thread worker_;
    std::mutex workerMutex_;
    std::condition_variable workerCv_;
    std::deque<std::pair<std::string, std::filesystem::path>> queue_;
    std::atomic<bool> stop_{false};

    Glib::Dispatcher thumbReady_;
    std::pair<std::string, Glib::RefPtr<Gdk::Pixbuf>> lastThumb_;
    std::mutex thumbMutex_;
};

} // namespace mediateca::ui