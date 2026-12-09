#pragma once
#include "VocalystLookAndFeel.h"
#include "../../Core/UpdateCheck.h"

namespace vocalyst::ui
{

// Small corner notice: "Vocalyst 1.4.0 is available  [DOWNLOAD] [x]". Hidden unless there is an update
// the user has not dismissed. Checks the store about 1.5 s after the editor opens, at most once a day.
class UpdateBanner : public juce::Component, private juce::Timer
{
public:
    explicit UpdateBanner (const juce::String& productId, const juce::String& currentVersion = update::THIS_VERSION);
    void show (const update::Info&);      // also used by the screenshot tool
    void setAnchor (int right, int bottom); // where its bottom-right corner sits in the parent
    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    int preferredWidth() const;
    static constexpr int height = 40;

private:
    void timerCallback() override;
    void place();

    update::Checker checker;
    int anchorRight = 0, anchorBottom = 0;
    update::Info info;
    juce::Label text;
    juce::TextButton downloadBtn { "DOWNLOAD" }, closeBtn { juce::String::fromUTF8 ("\xc3\x97") };
};

} // namespace vocalyst::ui
