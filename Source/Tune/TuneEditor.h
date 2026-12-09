#pragma once
#include "TuneProcessor.h"
#include "../Core/Settings.h"
#include "../Plugin/UI/VocalystLookAndFeel.h"
#include "../Plugin/UI/TuneView.h"
#include "../Plugin/UI/SettingsPanel.h"
#include "../Plugin/UI/ActivationPanel.h"
#include "../Plugin/UI/UpdateBanner.h"

namespace vocalyst
{

class TuneEditor final : public juce::AudioProcessorEditor,
                         private juce::ChangeListener,
                         private juce::Timer
{
public:
    explicit TuneEditor (TuneProcessor&);
    ~TuneEditor() override;
    void resized() override;
    void applyTheme();                      // re-read Settings: theme, scale, tooltips
    void openSettings()                     { settings.open(); }
    void showUpdateNotice (const update::Info& i) { updateBanner.show (i); }

    static constexpr int baseWidth = 1100, baseHeight = 640, headerH = 60, footerH = 68;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { applyTheme(); }
    void timerCallback() override;

    // Declared first so the saved theme is active before any child component reads it.
    struct ThemeInit { ThemeInit() { ui::setTheme ((ui::ThemeId) juce::jlimit (0, 2, Settings::get().theme())); } } themeInit;

    struct Content : juce::Component
    {
        void paint (juce::Graphics& g) override { ui::drawWindowBackground (g, getLocalBounds(), headerH, footerH); }
    };
    struct Header : juce::Component
    {
        explicit Header (TuneEditor& e);
        void paint (juce::Graphics&) override;
        void resized() override;
        TuneEditor& editor;
        juce::TextButton autoKeyBtn { "AUTO KEY" };
        ui::GearButton gearBtn;
    };
    struct Footer : juce::Component
    {
        explicit Footer (TuneProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;
        void lookAndFeelChanged() override;
        ui::Knob mixKnob, outKnob;
        ui::LevelMeter inMeter, outMeter;
        ui::PillButton bypassBtn { "BYPASS" }, liveBtn { "LIVE" };
        std::unique_ptr<juce::ButtonParameterAttachment> bypassAtt, liveAtt;
        juce::Label latencyLabel, hint;
    };

    TuneProcessor& tuneProcessor;
    ui::VocalystLookAndFeel lnf;
    Content content;
    Header header;
    Footer footer;
    ui::TuneView tuneView;
    ui::UpdateBanner updateBanner { license::PRODUCT_ID };   // ships in the Vocalyst installer, same version
    ui::SettingsPanel settings;
    ui::ActivationPanel activation;
    juce::TooltipWindow tooltips { nullptr, 600 };
    float scale = 1.f;
};

} // namespace vocalyst
