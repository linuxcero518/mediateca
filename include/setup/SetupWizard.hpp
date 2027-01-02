#pragma once

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/comboboxtext.h>
#include <gtkmm/label.h>
#include <gtkmm/stack.h>

#include <functional>

#include "app/Config.hpp"
#include "ui/PricesEditor.hpp"
#include "ui/RootsEditor.hpp"

namespace mediateca::setup {

class SetupWizard : public Gtk::Box {
public:
    explicit SetupWizard(app::Config& config);

    // Callback invoked when the user finishes the wizard.
    std::function<void()> onFinished;

private:
    void buildStep1();
    void buildStep2();
    void buildStep3();
    void buildStep4();
    void showStep(int index);
    void updateButtons();
    void rebuildSummary();
    void onNext();
    void onBack();
    void onFinish();

    app::Config& appConfig_;
    app::Config wizardConfig_;

    Gtk::Stack stack_;
    Gtk::Box bottomBox_{Gtk::ORIENTATION_HORIZONTAL, 6};
    Gtk::Button backButton_;
    Gtk::Button nextButton_;

    // Step 1: language.
    Gtk::Box step1Box_{Gtk::ORIENTATION_VERTICAL, 8};
    Gtk::Label step1Title_;
    Gtk::Label step1Subtitle_;
    Gtk::Label step1LanguageLabel_;
    Gtk::ComboBoxText step1LanguageCombo_;
    Gtk::Label step1Footer_;

    // Step 2: roots.
    Gtk::Box step2Box_{Gtk::ORIENTATION_VERTICAL, 8};
    Gtk::Label step2Title_;
    Gtk::Label step2Subtitle_;
    ui::RootsEditor step2RootsEditor_;

    // Step 3: prices.
    Gtk::Box step3Box_{Gtk::ORIENTATION_VERTICAL, 8};
    Gtk::Label step3Title_;
    Gtk::Label step3Subtitle_;
    ui::PricesEditor step3PricesEditor_;

    // Step 4: summary.
    Gtk::Box step4Box_{Gtk::ORIENTATION_VERTICAL, 8};
    Gtk::Label step4Title_;
    Gtk::Label step4Summary_;
    Gtk::Label step4Subtitle_;

    int currentStep_ = 0;
};

} // namespace mediateca::setup