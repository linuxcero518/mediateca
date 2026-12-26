#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/progressbar.h>
#include <gtkmm/scrolledwindow.h>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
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
    void rebuildCopyingList();
    void rebuildCopiedList();
    void attachIcon(Gtk::Box* row, const CopyFileEntry& entry);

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
};

} // namespace mediateca::ui
