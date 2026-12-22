#pragma once

#include <gtkmm/box.h>
#include <gtkmm/listbox.h>
#include <gtkmm/scrolledwindow.h>
#include <gtkmm/searchentry.h>

#include <functional>
#include <string>
#include <vector>

#include "model/Series.hpp"

namespace mediateca::ui {

class LeftPanel : public Gtk::Box {
public:
    LeftPanel();

    void setSeries(const std::vector<model::Series>& series);
    void clearSelection();

    std::function<void(std::size_t)> onSeriesSelected;

private:
    void onSearchChanged();
    void rebuildList();

    Gtk::SearchEntry searchEntry_;
    Gtk::ScrolledWindow scrolled_;
    Gtk::ListBox listBox_;

    std::vector<model::Series> series_;
    std::vector<std::size_t> filtered_;
};

} // namespace mediateca::ui
