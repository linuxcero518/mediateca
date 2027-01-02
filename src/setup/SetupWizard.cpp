#include "setup/SetupWizard.hpp"

#include <libintl.h>

namespace mediateca::setup {

SetupWizard::SetupWizard(app::Config& config)
    : Gtk::Box(Gtk::ORIENTATION_VERTICAL, 6),
      appConfig_(config),
      step2RootsEditor_(wizardConfig_),
      step3PricesEditor_(wizardConfig_)
{
    set_margin_start(12);
    set_margin_end(12);
    set_margin_top(12);
    set_margin_bottom(12);

    stack_.set_transition_type(Gtk::STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    stack_.set_transition_duration(200);
    pack_start(stack_, Gtk::PACK_EXPAND_WIDGET);

    buildStep1();
    buildStep2();
    buildStep3();
    buildStep4();
    stack_.add(step1Box_, "step1");
    stack_.add(step2Box_, "step2");
    stack_.add(step3Box_, "step3");
    stack_.add(step4Box_, "step4");

    backButton_.set_label(gettext("Back"));
    backButton_.signal_clicked().connect([this]() { onBack(); });
    bottomBox_.pack_start(backButton_, Gtk::PACK_SHRINK);

    nextButton_.set_label(gettext("Next"));
    nextButton_.signal_clicked().connect([this]() { onNext(); });
    bottomBox_.pack_end(nextButton_, Gtk::PACK_SHRINK);

    pack_start(bottomBox_, Gtk::PACK_SHRINK);

    showStep(0);
}

void SetupWizard::buildStep1()
{
    step1Box_.set_halign(Gtk::ALIGN_CENTER);
    step1Box_.set_valign(Gtk::ALIGN_CENTER);

    step1Title_.set_markup("<span size='xx-large' weight='bold'>"
                           + std::string(gettext("Welcome to Mediateca!"))
                           + "</span>");
    step1Title_.set_halign(Gtk::ALIGN_CENTER);
    step1Box_.pack_start(step1Title_, Gtk::PACK_SHRINK);

    step1Subtitle_.set_text(gettext("Please select your language before continuing"));
    step1Subtitle_.set_halign(Gtk::ALIGN_CENTER);
    step1Subtitle_.set_line_wrap(true);
    step1Box_.pack_start(step1Subtitle_, Gtk::PACK_SHRINK);

    step1LanguageLabel_.set_text(gettext("Select your language"));
    step1LanguageLabel_.set_halign(Gtk::ALIGN_CENTER);
    step1Box_.pack_start(step1LanguageLabel_, Gtk::PACK_SHRINK);

    step1LanguageCombo_.append("system", gettext("System (auto)"));
    step1LanguageCombo_.append("en", gettext("English"));
    step1LanguageCombo_.append("es", gettext("Español"));
    step1LanguageCombo_.set_active_id("system");
    step1LanguageCombo_.set_halign(Gtk::ALIGN_CENTER);
    step1LanguageCombo_.signal_changed().connect([this]() {
        wizardConfig_.language = step1LanguageCombo_.get_active_id();
    });
    step1Box_.pack_start(step1LanguageCombo_, Gtk::PACK_SHRINK);

    step1Footer_.set_text(gettext("We will guide you through Mediateca's configuration. "
                                  "When you are ready to continue, press Next."));
    step1Footer_.set_halign(Gtk::ALIGN_CENTER);
    step1Footer_.set_line_wrap(true);
    step1Box_.pack_start(step1Footer_, Gtk::PACK_SHRINK);
}

void SetupWizard::buildStep2()
{
    step2Box_.set_margin_start(12);
    step2Box_.set_margin_end(12);

    step2Title_.set_markup("<span size='xx-large' weight='bold'>"
                           + std::string(gettext("Configure your roots"))
                           + "</span>");
    step2Title_.set_halign(Gtk::ALIGN_START);
    step2Box_.pack_start(step2Title_, Gtk::PACK_SHRINK);

    step2Subtitle_.set_text(gettext("Mediateca uses roots to look for videos inside them. "
                                    "Choose the directories you want. Remember you can edit "
                                    "them later in settings -> roots."));
    step2Subtitle_.set_halign(Gtk::ALIGN_START);
    step2Subtitle_.set_line_wrap(true);
    step2Box_.pack_start(step2Subtitle_, Gtk::PACK_SHRINK);

    step2Box_.pack_start(step2RootsEditor_, Gtk::PACK_EXPAND_WIDGET);
}

void SetupWizard::buildStep3()
{
    step3Box_.set_margin_start(12);
    step3Box_.set_margin_end(12);

    step3Title_.set_markup("<span size='xx-large' weight='bold'>"
                           + std::string(gettext("Configure prices"))
                           + "</span>");
    step3Title_.set_halign(Gtk::ALIGN_START);
    step3Box_.pack_start(step3Title_, Gtk::PACK_SHRINK);

    step3Subtitle_.set_text(gettext("This program is oriented to selling video packages, "
                                    "so you need to define prices. Remember, like roots, "
                                    "these settings can be edited later in settings -> price table."));
    step3Subtitle_.set_halign(Gtk::ALIGN_START);
    step3Subtitle_.set_line_wrap(true);
    step3Box_.pack_start(step3Subtitle_, Gtk::PACK_SHRINK);

    step3Box_.pack_start(step3PricesEditor_, Gtk::PACK_EXPAND_WIDGET);
}

void SetupWizard::buildStep4()
{
    step4Box_.set_halign(Gtk::ALIGN_CENTER);
    step4Box_.set_valign(Gtk::ALIGN_CENTER);

    step4Title_.set_markup("<span size='xx-large' weight='bold'>"
                           + std::string(gettext("Configuration complete!"))
                           + "</span>");
    step4Title_.set_halign(Gtk::ALIGN_CENTER);
    step4Box_.pack_start(step4Title_, Gtk::PACK_SHRINK);

    step4Summary_.set_halign(Gtk::ALIGN_CENTER);
    step4Summary_.set_line_wrap(true);
    step4Summary_.set_margin_top(12);
    step4Box_.pack_start(step4Summary_, Gtk::PACK_SHRINK);

    step4Subtitle_.set_text(gettext("Everything is ready to start using Mediateca. "
                                    "When you are ready, press Finish. If you want to change "
                                    "any previous value, press Back."));
    step4Subtitle_.set_halign(Gtk::ALIGN_CENTER);
    step4Subtitle_.set_line_wrap(true);
    step4Box_.pack_start(step4Subtitle_, Gtk::PACK_SHRINK);
}

void SetupWizard::showStep(int index)
{
    currentStep_ = index;
    stack_.set_visible_child("step" + std::to_string(index + 1));
    if (index == 3) {
        rebuildSummary();
    }
    updateButtons();
}

void SetupWizard::updateButtons()
{
    backButton_.set_visible(currentStep_ > 0);
    if (currentStep_ == 3) {
        nextButton_.set_label(gettext("Finish"));
    } else {
        nextButton_.set_label(gettext("Next"));
    }
}

void SetupWizard::rebuildSummary()
{
    std::string summary;

    summary += std::string(gettext("Language:")) + " " + wizardConfig_.language + "\n";
    summary += std::string(gettext("Roots:")) + "\n";
    if (wizardConfig_.roots.empty()) {
        summary += "  " + std::string(gettext("None")) + "\n";
    } else {
        for (const auto& r : wizardConfig_.roots) {
            summary += "  " + r.string() + "\n";
        }
    }
    summary += std::string(gettext("Price table:")) + "\n";
    if (wizardConfig_.priceTable.empty()) {
        summary += "  " + std::string(gettext("None")) + "\n";
    } else {
        for (const auto& e : wizardConfig_.priceTable) {
            summary += "  " + std::to_string(e.gb) + " GB = "
                       + std::to_string(e.price) + " " + wizardConfig_.currency + "\n";
        }
    }
    summary += std::string(gettext("Min price (under 1 GB):")) + " "
               + std::to_string(wizardConfig_.minPrice) + " " + wizardConfig_.currency;

    step4Summary_.set_text(summary);
}

void SetupWizard::onNext()
{
    if (currentStep_ == 3) {
        onFinish();
    } else {
        showStep(currentStep_ + 1);
    }
}

void SetupWizard::onBack()
{
    if (currentStep_ > 0) {
        showStep(currentStep_ - 1);
    }
}

void SetupWizard::onFinish()
{
    wizardConfig_.language = step1LanguageCombo_.get_active_id();
    step3PricesEditor_.applyToConfig();
    appConfig_ = wizardConfig_;
    if (appConfig_.saveDefault()) {
        if (onFinished) {
            onFinished();
        }
    }
}

} // namespace mediateca::setup