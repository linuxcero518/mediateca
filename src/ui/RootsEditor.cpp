#include "ui/RootsEditor.hpp"

#include <gtkmm/filechooserdialog.h>
#include <gtkmm/label.h>
#include <gtkmm/window.h>
#include <libintl.h>

namespace mediateca::ui {

RootsEditor::RootsEditor(app::Config& config)
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6),
      config_(config)
{
    scrolled_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    scrolled_.add(listBox_);
    pack_start(scrolled_, Gtk::PACK_EXPAND_WIDGET);

    addButton_.set_label(gettext("Add root"));
    addButton_.signal_clicked().connect([this]() { onAddRoot(); });
    buttonsBox_.pack_start(addButton_, Gtk::PACK_SHRINK);
    pack_start(buttonsBox_, Gtk::PACK_SHRINK);

    reload();
}

void RootsEditor::reload()
{
    rootsDraft_ = config_.roots;
    rebuildList();
}

void RootsEditor::rebuildList()
{
    for (auto* child : listBox_.get_children()) {
        listBox_.remove(*child);
    }

    for (std::size_t i = 0; i < rootsDraft_.size(); ++i) {
        auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 6));
        auto* label = Gtk::manage(new Gtk::Label(rootsDraft_[i].string()));
        label->set_halign(Gtk::ALIGN_START);
        row->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);

        auto* remove = Gtk::manage(new Gtk::Button(gettext("Remove")));
        remove->signal_clicked().connect([this, i]() {
            if (i < rootsDraft_.size()) {
                rootsDraft_.erase(rootsDraft_.begin() + static_cast<std::ptrdiff_t>(i));
                config_.roots = rootsDraft_;
                rebuildList();
            }
        });
        row->pack_start(*remove, Gtk::PACK_SHRINK);

        listBox_.append(*row);
    }
    listBox_.show_all();
}

void RootsEditor::onAddRoot()
{
    Gtk::FileChooserDialog dlg(gettext("Select root folder"),
                               Gtk::FILE_CHOOSER_ACTION_SELECT_FOLDER);
    dlg.set_transient_for(*dynamic_cast<Gtk::Window*>(get_toplevel()));
    dlg.add_button(gettext("Cancel"), Gtk::RESPONSE_CANCEL);
    dlg.add_button(gettext("Select"), Gtk::RESPONSE_OK);
    if (dlg.run() == Gtk::RESPONSE_OK) {
        auto path = dlg.get_filename();
        if (!path.empty()) {
            rootsDraft_.emplace_back(path);
            config_.roots = rootsDraft_;
            rebuildList();
        }
    }
}

} // namespace mediateca::ui