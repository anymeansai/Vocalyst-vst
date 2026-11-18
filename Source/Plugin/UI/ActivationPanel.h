#pragma once
#include "VocalystLookAndFeel.h"
#include "../../Core/License.h"

namespace vocalyst::ui
{

// Shown over the whole editor while the product is not activated on this computer.
// Asks for the license key once; after that the plug-in runs offline.
class ActivationPanel : public juce::Component, private juce::Timer
{
public:
    // keyProductName: whose key unlocks it (Vocalyst Tune takes a Vocalyst key)
    ActivationPanel (license::Manager&, const juce::String& productName, const juce::String& keyProductName = {});
    void refresh();                       // re-read the license state, then show or hide
    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseDown (const juce::MouseEvent&) override {}
private:
    void timerCallback() override;
    void updateVisibility();
    void submit();
    void setStatus (const juce::String& text, bool isError);
    juce::Rectangle<int> card() const;

    license::Manager& manager;
    juce::String product, keyName;
    juce::TextEditor keyBox;
    juce::TextButton activateBtn { "ACTIVATE" }, pasteBtn { "PASTE" };
    juce::Label status;
    bool busy = false, statusIsError = false;
};

} // namespace vocalyst::ui
