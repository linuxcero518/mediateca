#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/progressbar.h>
#include <gtkmm/scrolledwindow.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace mediateca::ui {

class CopyView : public Gtk::Box {
public:
    CopyView();

    // Initializes the view with the list of files to copy (name + size).
    void start(const std::vector<std::pair<std::string, std::uintmax_t>>& files);

    // Updates the byte-based progress.
    void updateProgress(std::uintmax_t bytesCopied, std::uintmax_t bytesTotal,
                        double bytesPerSecond, double etaSeconds,
                        std::size_t filesCopied, std::size_t filesTotal,
                        std::size_t seriesCompleted, std::size_t seriesTotal,
                        const std::string& currentSeries,
                        const std::string& currentFile);

    // Moves a file from "copying" to "copied" (by name).
    void markFileCopied(const std::string& fileName);

    void setCancelEnabled(bool enabled);
    void setCloseEnabled(bool enabled);

    std::function<void()> onCancel;
    std::function<void()> onClose;

private:
    void rebuildCopyingList();
    void rebuildCopiedList();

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

    std::vector<std::pair<std::string, std::uintmax_t>> pending_;
    std::vector<std::pair<std::string, std::uintmax_t>> copied_;
};

} // namespace mediateca::ui
