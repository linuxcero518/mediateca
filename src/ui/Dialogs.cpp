#include "ui/Dialogs.hpp"

#include <gtkmm/messagedialog.h>
#include <libintl.h>

namespace mediateca::ui::dialogs {

void showSpaceLimitReached(Gtk::Window& parent)
{
    Gtk::MessageDialog dlg(parent, gettext("Space limit reached"), false,
                           Gtk::MESSAGE_ERROR, Gtk::BUTTONS_OK, true);
    dlg.set_secondary_text(gettext("The selected files exceed the free space on the destination device."));
    dlg.run();
}

bool showDuplicatesWarning(Gtk::Window& parent, const std::vector<std::string>& names)
{
    std::string list;
    for (const auto& n : names) {
        list += n + "\n";
    }
    Gtk::MessageDialog dlg(parent, gettext("Some files are already in the copy queue"), false,
                           Gtk::MESSAGE_WARNING, Gtk::BUTTONS_NONE, true);
    dlg.set_secondary_text(list + "\n" + gettext("Do you want to add them anyway?"));
    dlg.add_button(gettext("Skip"), Gtk::RESPONSE_NO);
    dlg.add_button(gettext("Add anyway"), Gtk::RESPONSE_YES);
    const int resp = dlg.run();
    return resp == Gtk::RESPONSE_YES;
}

bool showOverwriteQuestion(Gtk::Window& parent, const std::filesystem::path& destination)
{
    Gtk::MessageDialog dlg(parent,
                           gettext("File already exists in destination"),
                           false, Gtk::MESSAGE_QUESTION,
                           Gtk::BUTTONS_NONE, true);
    dlg.set_secondary_text(destination.string() + "\n" + gettext("Do you want to overwrite it?"));
    dlg.add_button(gettext("Skip"), Gtk::RESPONSE_NO);
    dlg.add_button(gettext("Overwrite"), Gtk::RESPONSE_YES);
    const int resp = dlg.run();
    return resp == Gtk::RESPONSE_YES;
}

bool showCancelCopyConfirmation(Gtk::Window& parent)
{
    Gtk::MessageDialog dlg(parent,
                           gettext("Cancel copy?"),
                           false, Gtk::MESSAGE_QUESTION,
                           Gtk::BUTTONS_NONE, true);
    dlg.set_secondary_text(gettext("Everything copied so far will be deleted."));
    dlg.add_button(gettext("Keep copying"), Gtk::RESPONSE_NO);
    dlg.add_button(gettext("Cancel copy"), Gtk::RESPONSE_YES);
    const int resp = dlg.run();
    return resp == Gtk::RESPONSE_YES;
}

void showCopyCompleted(Gtk::Window& parent, const std::string& sizeText,
                       const std::string& priceText)
{
    Gtk::MessageDialog dlg(parent, gettext("Copy completed"), false,
                           Gtk::MESSAGE_INFO, Gtk::BUTTONS_OK, true);
    dlg.set_secondary_text(std::string(gettext("Size:")) + " " + sizeText
                           + "\n" + gettext("Price:") + " " + priceText);
    dlg.run();
}

void showRestartToApplyLanguage(Gtk::Window& parent)
{
    Gtk::MessageDialog dlg(parent,
                           gettext("Restart required"),
                           false, Gtk::MESSAGE_INFO,
                           Gtk::BUTTONS_OK, true);
    dlg.set_secondary_text(gettext("The language change will take effect after restarting the application."));
    dlg.run();
}

} // namespace mediateca::ui::dialogs
