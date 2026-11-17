#pragma once
#include "VocalystLookAndFeel.h"
#include "../VocalystProcessor.h"

namespace vocalyst::ui
{

class FooterBar : public juce::Component, private juce::Timer
{
public:
    explicit FooterBar (VocalystProcessor&);
    std::function<void (bool)> onMetersToggled;
    void setMetersActive (bool on) { metersBtn.setActive (on); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
private:
    void timerCallback() override;
    VocalystProcessor& processor;
    Knob inKnob, mixKnob, outKnob;
    LevelMeter inMeter, outMeter;
    juce::Label latencyLabel, hint, matchLabel;
    PillButton bypassBtn { "BYPASS" }, matchBtn { "GAIN MATCH" }, liveBtn { "LIVE" }, metersBtn { "METERS" };
    std::unique_ptr<juce::ButtonParameterAttachment> bypassAtt, matchAtt, liveAtt;
};

} // namespace vocalyst::ui
