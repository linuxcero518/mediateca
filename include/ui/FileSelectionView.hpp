#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/scrolledwindow.h>

#include <filesystem>
#include <functional>
#include <vector>

namespace mediateca::ui {

// Flat list of videos in a series folder, with checkboxes and selection.
class FileSelectionView : public Gtk::Box {
public:
    FileSelectionView();

    // Loads the videos found directly in `seriesPath`.
    void setSeries(const std::string& seriesName,
                   const std::filesystem::path& seriesPath);

    // Callbacks.
    std::function<void()> onBack;
    std::function<void(const std::vector<std::filesystem::path>&)> onAddToCopy;

private:
    struct VideoRow {
        std::filesystem::path path;
        std::uintmax_t sizeBytes = 0;
        Gtk::CheckButton* check = nullptr;
    };

    void rebuildList();
    void updateSelectedTotal();
    void setAllChecked(bool checked);

    std::string seriesName_;
    std::filesystem::path seriesPath_;
    std::vector<VideoRow> rows_;

    // Top bar.
    Gtk::Box topBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Label titleLabel_;
    Gtk::Button selectAllButton_;

    // List.
    Gtk::ScrolledWindow scrolled_;
    Gtk::ListBox listBox_;

    // Bottom bar.
    Gtk::Box bottomBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button backButton_;
    Gtk::Label totalLabel_;
    Gtk::Button addButton_;
};

} // namespace mediateca::ui
