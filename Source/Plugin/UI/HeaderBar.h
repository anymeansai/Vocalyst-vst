#pragma once
#include "VocalystLookAndFeel.h"
#include "../VocalystProcessor.h"

namespace vocalyst::ui
{

// Small square button with a drawn gear glyph
class GearButton : public juce::Button
{
public:
    GearButton() : juce::Button ("Settings") { setTooltip ("Settings: theme, interface size, start page ..."); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class HeaderBar : public juce::Component,
                  private VocalystProcessor::Listener,
                  private juce::Timer
{
public:
    enum Tab { Presets = 0, Mix = 1, Tune = 2, Community = 3 };

    explicit HeaderBar (VocalystProcessor&);
    ~HeaderBar() override;

    std::function<void (int)> onTabChanged;
    std::function<void()>     onAnalyze;
    std::function<void()>     onSettings;

    void setTab (int tab);
    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override { refresh(); }

private:
    void presetChanged() override;
    void keyChanged() override;
    void timerCallback() override;
    void refresh();
    void showAutoKeyMenu();

    VocalystProcessor& processor;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::Label presetName, presetMeta;
    PillButton tabPresets { "PRESETS" }, tabMix { "MIX" }, tabTune { "TUNE" }, tabCommunity { "COMMUNITY" };
    juce::Label keyLabel;
    juce::ComboBox keyBox, scaleBox;
    std::unique_ptr<juce::ComboBoxParameterAttachment> keyAtt, scaleAtt;
    juce::TextButton autoKeyBtn { "AUTO KEY" }, analyzeBtn { "ANALYZE" };
    GearButton gearBtn;
    juce::Rectangle<int> tabsArea;
    int currentTab = 0;
};

} // namespace vocalyst::ui
