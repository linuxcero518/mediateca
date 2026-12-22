#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/listbox.h>
#include <gtkmm/progressbar.h>
#include <gtkmm/scrolledwindow.h>

#include <functional>
#include <string>
#include <vector>

namespace mediateca::ui {

class CopyView : public Gtk::Box {
public:
    CopyView();

    void start(const std::vector<std::string>& seriesNames);

    void updateProgress(std::size_t seriesCompleted, std::size_t seriesTotal,
                        const std::string& currentSeries);

    void setFileProgress(const std::string& currentFile,
                         std::size_t filesCopied, std::size_t filesTotal,
                         std::uintmax_t bytesCopied, std::uintmax_t bytesTotal);

    void markSeriesCopied(const std::string& seriesName);

    void setCancelEnabled(bool enabled);
    void setCloseEnabled(bool enabled);

    std::function<void()> onCancel;
    std::function<void()> onClose;

private:
    void rebuildCopyingList();
    void rebuildCopiedList();

    Gtk::ProgressBar progressBar_;
    Gtk::Label progressLabel_;
    Gtk::Label currentFileLabel_;
    Gtk::Box countersBox_{Gtk::ORIENTATION_HORIZONTAL, 12};
    Gtk::Label fileCounterLabel_;
    Gtk::Label totalSizeLabel_;

    Gtk::Label copyingHeader_;
    Gtk::ScrolledWindow copyingScroll_;
    Gtk::ListBox copyingList_;

    Gtk::Label copiedHeader_;
    Gtk::ScrolledWindow copiedScroll_;
    Gtk::ListBox copiedList_;

    Gtk::Button cancelButton_;
    Gtk::Button closeButton_;

    std::vector<std::string> pending_;
    std::vector<std::string> copied_;
};

} // namespace mediateca::ui
