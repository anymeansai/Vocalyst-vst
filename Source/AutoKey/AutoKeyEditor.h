#pragma once
#include "AutoKeyProcessor.h"
#include "../Core/Settings.h"
#include "../Plugin/UI/VocalystLookAndFeel.h"

namespace vocalyst
{

class AutoKeyEditor final : public juce::AudioProcessorEditor,
                            private juce::Timer,
                            private juce::ChangeListener
{
public:
    explicit AutoKeyEditor (AutoKeyProcessor&);
    ~AutoKeyEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { applyTheme(); }
    void applyTheme();
    AutoKeyProcessor& keyProcessor;
    ui::VocalystLookAndFeel lnf;
    KeyDetector::Result result;
    juce::TextButton sendBtn { "SEND TO VOCALYST" }, resetBtn { "RESET" };
    ui::PillButton autoBtn { "AUTO SEND" };
    juce::Label status;
};

} // namespace vocalyst
