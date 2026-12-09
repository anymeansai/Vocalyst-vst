#include "VocalystEditor.h"

namespace vocalyst
{

VocalystEditor::VocalystEditor (VocalystProcessor& p)
    : AudioProcessorEditor (p), vocalystProcessor (p),
      header (p), footer (p), presetsPanel (p), mixView (p), tuneView (p), community (p), analyze (p),
      settings (p.license()), activation (p.license(), "Vocalyst")
{
    auto& s = Settings::get();
    ui::setTheme ((ui::ThemeId) juce::jlimit (0, 2, s.theme()));
    lnf.applyTheme();
    setLookAndFeel (&lnf);

    addAndMakeVisible (content);
    content.addAndMakeVisible (header);
    content.addAndMakeVisible (footer);
    content.addAndMakeVisible (presetsPanel);
    content.addAndMakeVisible (mixView);
    content.addAndMakeVisible (tuneView);
    content.addAndMakeVisible (community);
    content.addChildComponent (analyze);
    content.addChildComponent (updateBanner);
    content.addChildComponent (settings);
    content.addChildComponent (activation);
    content.addChildComponent (tooltips);
    tooltips.setAlwaysOnTop (true);

    header.onTabChanged = [this] (int t) { showTab (t); };
    header.onAnalyze = [this] { analyze.open(); };
    header.onSettings = [this] { settings.open(); };
    analyze.onClose = [this] { analyze.setVisible (false); };
    settings.onClose = [this] { settings.setVisible (false); };
    settings.onLicenseChanged = [this] { settings.setVisible (false); activation.refresh(); };
    footer.onMetersToggled = [this] (bool on) { vocalystProcessor.setUiProperty ("meters", on); mixView.setMetersVisible (on); };

    // first-open defaults for a fresh instance (not for a session being reopened)
    if (! (bool) vocalystProcessor.getUiProperty ("seeded", false))
    {
        vocalystProcessor.setUiProperty ("seeded", true);
        if (s.metersOnOpen()) vocalystProcessor.setUiProperty ("meters", true);
        if (s.autoKeyLinkDefault()) vocalystProcessor.setAutoKeyLinked (true);
        if (s.gainMatchDefault())
            if (auto* mp = vocalystProcessor.apvts.getParameter (ids::match)) mp->setValueNotifyingHost (1.f);
        if (s.liveDefault())
            if (auto* lp = vocalystProcessor.apvts.getParameter (ids::live)) lp->setValueNotifyingHost (1.f);
    }
    if (s.defaultMode() != Settings::ModeLastUsed) vocalystProcessor.setSimpleMode (s.defaultMode() == Settings::ModeSimple);
    mixView.refreshMode();
    const bool metersOn = (bool) vocalystProcessor.getUiProperty ("meters", false);
    footer.setMetersActive (metersOn);
    mixView.setMetersVisible (metersOn);

    int tab = (int) vocalystProcessor.getUiProperty ("tab", 1);
    if (s.startPage() != Settings::PageLastUsed) tab = s.startPage();
    showTab (tab);

    s.addChangeListener (this);
    applyTheme();
    activation.refresh();
}

VocalystEditor::~VocalystEditor()
{
    Settings::get().removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void VocalystEditor::applyTheme()
{
    auto& s = Settings::get();
    ui::setTheme ((ui::ThemeId) juce::jlimit (0, 2, s.theme()));
    lnf.applyTheme();
    tooltips.setMillisecondsBeforeTipAppears (s.tooltips() ? 600 : 1000000);
    if (! s.updateCheck()) updateBanner.setVisible (false);
    const float newScale = juce::jlimit (0.75f, 2.f, s.uiScale());
    if (std::abs (newScale - scale) > 0.001f || getWidth() == 0)
    {
        scale = newScale;
        setSize ((int) std::round (baseWidth * scale), (int) std::round (baseHeight * scale));
    }
    sendLookAndFeelChange();
    repaint();
}

void VocalystEditor::showTab (int tab)
{
    tab = juce::jlimit (0, 3, tab);
    vocalystProcessor.setUiProperty ("tab", tab);
    header.setTab (tab);
    presetsPanel.setVisible (tab == ui::HeaderBar::Presets);
    mixView.setVisible (tab == ui::HeaderBar::Mix);
    tuneView.setVisible (tab == ui::HeaderBar::Tune);
    community.setVisible (tab == ui::HeaderBar::Community);
    if (tab == ui::HeaderBar::Community) community.refresh();
    if (tab == ui::HeaderBar::Presets) presetsPanel.refreshUserPresets();
}

void VocalystEditor::setSimpleMode (bool simple)
{
    vocalystProcessor.setSimpleMode (simple);
    mixView.refreshMode();
}

void VocalystEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, baseWidth, baseHeight);
    auto r = content.getLocalBounds();
    header.setBounds (r.removeFromTop (64));
    footer.setBounds (r.removeFromBottom (72));
    presetsPanel.setBounds (r);
    mixView.setBounds (r);
    tuneView.setBounds (r);
    community.setBounds (r);
    analyze.setBounds (content.getLocalBounds());
    settings.setBounds (content.getLocalBounds());
    activation.setBounds (content.getLocalBounds());
    updateBanner.setAnchor (baseWidth - 16, baseHeight - 72 - 12);   // bottom right, just above the footer
}

} // namespace vocalyst
