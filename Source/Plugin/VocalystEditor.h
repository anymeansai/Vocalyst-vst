#pragma once
#include "VocalystProcessor.h"
#include "../Core/Settings.h"
#include "UI/VocalystLookAndFeel.h"
#include "UI/HeaderBar.h"
#include "UI/FooterBar.h"
#include "UI/PresetBrowserPanel.h"
#include "UI/MixView.h"
#include "UI/TuneView.h"
#include "UI/CommunityPanel.h"
#include "UI/AnalyzePanel.h"
#include "UI/SettingsPanel.h"
#include "UI/ActivationPanel.h"
#include "UI/UpdateBanner.h"

namespace vocalyst
{

class VocalystEditor final : public juce::AudioProcessorEditor,
                             private juce::ChangeListener
{
public:
    explicit VocalystEditor (VocalystProcessor&);
    ~VocalystEditor() override;
    void resized() override;
    void showTab (int tab);
    void setSimpleMode (bool simple);
    void openAnalyze()  { analyze.open(); }
    void openSettings() { settings.open(); }
    void setMetersVisible (bool on) { footer.setMetersActive (on); mixView.setMetersVisible (on); }
    void applyTheme();   // re-read Settings: theme, scale, tooltips
    void showUpdateNotice (const update::Info& i) { updateBanner.show (i); }

    static constexpr int baseWidth = 1160, baseHeight = 680;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { applyTheme(); }

    // Everything lives in a content component so the whole UI can be scaled by the interface-size setting.
    struct Content : juce::Component
    {
        void paint (juce::Graphics& g) override { ui::drawWindowBackground (g, getLocalBounds(), 64, 72); }
    };

    // Declared first so the saved theme is active before any child component reads it.
    struct ThemeInit { ThemeInit() { ui::setTheme ((ui::ThemeId) juce::jlimit (0, 2, Settings::get().theme())); } } themeInit;

    VocalystProcessor& vocalystProcessor;
    ui::VocalystLookAndFeel lnf;
    Content content;
    ui::HeaderBar header;
    ui::FooterBar footer;
    ui::PresetBrowserPanel presetsPanel;
    ui::MixView mixView;
    ui::TuneView tuneView;
    ui::CommunityPanel community;
    ui::AnalyzePanel analyze;
    ui::UpdateBanner updateBanner { license::PRODUCT_ID };
    ui::SettingsPanel settings;
    ui::ActivationPanel activation;
    juce::TooltipWindow tooltips { nullptr, 600 };
    float scale = 1.f;
};

} // namespace vocalyst
