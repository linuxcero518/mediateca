#pragma once

#include <gtkmm/window.h>

#include <filesystem>
#include <string>
#include <vector>

namespace mediateca::ui::dialogs {

// Shows a modal error dialog: "Space limit reached".
void showSpaceLimitReached(Gtk::Window& parent);

// Shows a modal warning about duplicate files. Returns true to add anyway,
// false to skip.
bool showDuplicatesWarning(Gtk::Window& parent, const std::vector<std::string>& names);

// Shows a modal question about an existing destination file.
// Returns true to overwrite, false to skip.
bool showOverwriteQuestion(Gtk::Window& parent, const std::filesystem::path& destination);

// Shows a modal confirmation to cancel the copy.
bool showCancelCopyConfirmation(Gtk::Window& parent);

// Shows a modal info dialog when the copy completes, with size and price.
void showCopyCompleted(Gtk::Window& parent, const std::string& sizeText,
                       const std::string& priceText);

} // namespace mediateca::ui::dialogs
