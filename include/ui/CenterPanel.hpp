#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/spinner.h>
#include <gtkmm/stack.h>

#include <filesystem>
#include <functional>
#include <vector>

#include "model/Series.hpp"
#include "ui/FileSelectionView.hpp"

namespace mediateca::ui {

class CenterPanel : public Gtk::Box {
public:
    CenterPanel();

    void showEmpty();
    void showScanning();
    void showSeries(const model::Series& series);
    void showSelection(const model::Series& series);

    // Callbacks.
    std::function<void()> onOpenFolder;
    std::function<void(const model::Series&)> onSelectFiles;
    std::function<void(const model::Series&, const std::vector<std::filesystem::path>&)> onAddToCopy;
    std::function<void()> onCancelScan;

private:
    void buildInfoView();
    void buildScanningView();

    Gtk::Stack stack_;

    Gtk::Label emptyLabel_;

    // Scanning view.
    Gtk::Box scanningBox_{Gtk::ORIENTATION_VERTICAL, 8};
    Gtk::Spinner spinner_;
    Gtk::Label scanningLabel_;
    Gtk::Button cancelScanButton_;

    // Info view.
    Gtk::Box infoBox_{Gtk::ORIENTATION_VERTICAL, 8};
    Gtk::Image coverImage_;
    Gtk::Label nameLabel_;
    Gtk::Label synopsisLabel_;
    Gtk::Label sizeLabel_;
    Gtk::Label priceLabel_;
    Gtk::Button openFolderButton_;
    Gtk::Button selectFilesButton_;

    FileSelectionView selectionView_;

    model::Series current_;
};

} // namespace mediateca::ui
