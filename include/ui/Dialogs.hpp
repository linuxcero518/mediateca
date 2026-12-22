#pragma once

#include <gtkmm/window.h>

#include <filesystem>
#include <string>
#include <vector>

namespace mediateca::ui::dialogs {

void showSpaceLimitReached(Gtk::Window& parent);
bool showDuplicatesWarning(Gtk::Window& parent, const std::vector<std::string>& names);
bool showOverwriteQuestion(Gtk::Window& parent, const std::filesystem::path& destination);
bool showCancelCopyConfirmation(Gtk::Window& parent);
void showCopyCompleted(Gtk::Window& parent, const std::string& sizeText,
                       const std::string& priceText);

// Informs the user that the language change will take effect after restart.
void showRestartToApplyLanguage(Gtk::Window& parent);

} // namespace mediateca::ui::dialogs
