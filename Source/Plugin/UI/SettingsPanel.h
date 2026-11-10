#pragma once
#include "VocalystLookAndFeel.h"
#include "../VocalystProcessor.h"
#include "../../Core/Settings.h"

namespace vocalyst::ui
{

// Overlay with the per-machine settings: theme, interface size, start page, default mode, meters, tooltips ...
class SettingsPanel : public juce::Component
{
public:
    explicit SettingsPanel (VocalystProcessor&);
    std::function<void()> onClose;
    void open();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override {}
private:
    struct Row { juce::String title, help; juce::Component* control = nullptr; };
    void refreshFromSettings();
    void addCombo (juce::ComboBox& box, const juce::StringArray& items, std::function<void (int)> onPick);
    juce::Rectangle<int> card() const;

    VocalystProcessor& processor;
    juce::ComboBox themeBox, scaleBox, startBox, modeBox;
    PillButton metersBtn { "ON" }, tipsBtn { "ON" }, linkBtn { "ON" }, matchBtn { "ON" }, liveBtn { "ON" };
    juce::TextButton presetsFolderBtn { "OPEN PRESETS FOLDER" }, communityFolderBtn { "OPEN COMMUNITY FOLDER" },
                     resetBtn { "RESET TO DEFAULTS" }, closeBtn { "DONE" };
    std::vector<Row> rows;
    bool updating = false;
};

} // namespace vocalyst::ui
