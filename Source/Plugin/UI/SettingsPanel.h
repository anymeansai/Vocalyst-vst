#pragma once
#include "VocalystLookAndFeel.h"
#include "../../Core/Settings.h"
#include "../../Core/License.h"

namespace vocalyst::ui
{

// Overlay with the per-machine settings: theme, interface size, start page, default mode, meters, tooltips,
// and the license (deactivate to move to another computer). Shared by Vocalyst and Vocalyst Tune.
class SettingsPanel : public juce::Component
{
public:
    enum class Product { Vocalyst, Tune };
    explicit SettingsPanel (license::Manager&, Product product = Product::Vocalyst);
    std::function<void()> onClose;
    std::function<void()> onLicenseChanged;     // after a successful deactivation
    void open();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override {}
private:
    struct Row { juce::String title, help; juce::Component* control = nullptr; bool isLicense = false; };
    void refreshFromSettings();
    void addCombo (juce::ComboBox& box, const juce::StringArray& items, std::function<void (int)> onPick);
    juce::Rectangle<int> card() const;
    juce::String licenseHelp() const;

    license::Manager& licenseManager;
    Product product;
    juce::ComboBox themeBox, scaleBox, startBox, modeBox;
    PillButton metersBtn { "ON" }, tipsBtn { "ON" }, linkBtn { "ON" }, matchBtn { "ON" }, liveBtn { "ON" }, updatesBtn { "ON" };
    juce::TextButton presetsFolderBtn { "OPEN PRESETS FOLDER" }, communityFolderBtn { "OPEN COMMUNITY FOLDER" },
                     resetBtn { "RESET TO DEFAULTS" }, closeBtn { "DONE" }, deactivateBtn { "DEACTIVATE" };
    std::vector<Row> rows;
    juce::String licenseMessage;
    bool licenseMessageIsError = false;
    bool updating = false;
    static constexpr int rowH = 42;
};

} // namespace vocalyst::ui
