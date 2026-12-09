#include "SettingsPanel.h"
#include "../../Core/SharedKey.h"

namespace vocalyst::ui
{

SettingsPanel::SettingsPanel (license::Manager& lm, Product p) : licenseManager (lm), product (p)
{
    auto& s = Settings::get();
    addCombo (themeBox, themeNames(), [&s] (int i) { s.setTheme (i); });
    addCombo (scaleBox, { "90 %", "100 %", "110 %", "125 %", "150 %" }, [&s] (int i) { static const float f[5] = { 0.9f, 1.f, 1.1f, 1.25f, 1.5f }; s.setUiScale (f[juce::jlimit (0, 4, i)]); });

    auto setupToggle = [this] (PillButton& b, std::function<void (bool)> onChange)
    {
        addAndMakeVisible (b);
        b.onClick = [&b, onChange] { const bool on = ! b.isActive(); b.setActive (on); b.setButtonText (on ? "ON" : "OFF"); onChange (on); };
    };
    setupToggle (tipsBtn, [&s] (bool on) { s.setTooltips (on); });
    setupToggle (linkBtn, [&s] (bool on) { s.setAutoKeyLinkDefault (on); });
    setupToggle (liveBtn, [&s] (bool on) { s.setLiveDefault (on); });
    setupToggle (updatesBtn, [&s] (bool on) { s.setUpdateCheck (on); });

    rows.push_back ({ "Theme",          "Brushed Metal, White or Dark. Applies to every Vocalyst window.", &themeBox });
    rows.push_back ({ "Interface size", "Scale the whole plugin window.",                                  &scaleBox });
    if (product == Product::Vocalyst)
    {
        addCombo (startBox, { "Presets", "Mix", "Tune", "Last used" }, [&s] (int i) { s.setStartPage (i); });
        addCombo (modeBox, { "Simple", "Advanced", "Last used" }, [&s] (int i) { s.setDefaultMode (i); });
        setupToggle (metersBtn, [&s] (bool on) { s.setMetersOnOpen (on); });
        setupToggle (matchBtn,  [&s] (bool on) { s.setGainMatchDefault (on); });
        rows.push_back ({ "Open on",             "Which page shows when the plugin window opens.",                      &startBox });
        rows.push_back ({ "Default mode",        "Simple (six macros) or Advanced (full chain) when the window opens.", &modeBox });
        rows.push_back ({ "Show meters on open", "Spectrum analyzer and stereo width strip visible from the start.",    &metersBtn });
        rows.push_back ({ "Gain match on open",  "A/B at equal loudness is switched on for new instances.",             &matchBtn });
    }
    rows.push_back ({ "Live mode on open", "Zero-latency tracking mode is switched on for new instances.", &liveBtn });
    rows.push_back ({ "Auto Key link",     "New instances follow Vocalyst Auto Key automatically.",        &linkBtn });
    rows.push_back ({ "Tooltips",          "Show hints when hovering over controls.",                      &tipsBtn });
    rows.push_back ({ "Check for updates", "Once a day, ask the AnyMeans store whether a newer version is out.", &updatesBtn });
    if (licenseManager.enabled())
    {
        addAndMakeVisible (deactivateBtn);
        deactivateBtn.setTooltip ("Free this license so it can be activated on another computer");
        deactivateBtn.onClick = [this]
        {
            deactivateBtn.setEnabled (false);
            licenseMessage = "Contacting the server..."; licenseMessageIsError = false; repaint();
            juce::Component::SafePointer<SettingsPanel> safe (this);
            licenseManager.deactivate ([safe] (license::Result r)
            {
                if (safe == nullptr) return;
                safe->licenseMessage = r.message; safe->licenseMessageIsError = ! r.ok;
                safe->refreshFromSettings();
                if (r.ok && safe->onLicenseChanged) safe->onLicenseChanged();
            });
        };
        rows.push_back ({ "License", {}, &deactivateBtn, true });
    }

    for (auto* b : { &resetBtn, &closeBtn }) addAndMakeVisible (b);
    if (product == Product::Vocalyst)
    {
        for (auto* b : { &presetsFolderBtn, &communityFolderBtn }) addAndMakeVisible (b);
        presetsFolderBtn.onClick = [] { sharedkey::presetsDirectory().revealToUser(); };
        communityFolderBtn.onClick = [] { sharedkey::communityDirectory().revealToUser(); };
    }
    resetBtn.onClick = [this] { Settings::get().resetToDefaults(); refreshFromSettings(); };   // the license lives in its own file and is not touched
    closeBtn.getProperties().set ("primary", true);
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    setVisible (false);
}

void SettingsPanel::addCombo (juce::ComboBox& box, const juce::StringArray& items, std::function<void (int)> onPick)
{
    for (int i = 0; i < items.size(); ++i) box.addItem (items[i], i + 1);
    box.onChange = [this, &box, onPick] { if (! updating && box.getSelectedId() > 0) onPick (box.getSelectedId() - 1); };
    addAndMakeVisible (box);
}

void SettingsPanel::open()
{
    licenseMessage.clear();
    refreshFromSettings();
    resized();
    setVisible (true);
    toFront (true);
}

void SettingsPanel::refreshFromSettings()
{
    auto& s = Settings::get();
    updating = true;
    themeBox.setSelectedId (juce::jlimit (0, 2, s.theme()) + 1, juce::dontSendNotification);
    const float sc = s.uiScale();
    int scaleIdx = 1;
    if (sc < 0.95f) scaleIdx = 0; else if (sc < 1.05f) scaleIdx = 1; else if (sc < 1.2f) scaleIdx = 2; else if (sc < 1.4f) scaleIdx = 3; else scaleIdx = 4;
    scaleBox.setSelectedId (scaleIdx + 1, juce::dontSendNotification);
    startBox.setSelectedId (juce::jlimit (0, 3, s.startPage()) + 1, juce::dontSendNotification);
    modeBox.setSelectedId (juce::jlimit (0, 2, s.defaultMode()) + 1, juce::dontSendNotification);
    auto setT = [] (PillButton& b, bool on) { b.setActive (on); b.setButtonText (on ? "ON" : "OFF"); };
    setT (metersBtn, s.metersOnOpen()); setT (tipsBtn, s.tooltips()); setT (linkBtn, s.autoKeyLinkDefault()); setT (matchBtn, s.gainMatchDefault()); setT (liveBtn, s.liveDefault()); setT (updatesBtn, s.updateCheck());
    deactivateBtn.setEnabled (licenseManager.hasOwnActivation());
    updating = false;
    repaint();
}

juce::String SettingsPanel::licenseHelp() const
{
    if (licenseMessage.isNotEmpty()) return licenseMessage;
    if (licenseManager.hasOwnActivation())
        return product == Product::Tune ? "Vocalyst key " + licenseManager.maskedKey() + ". Deactivating also frees it from Vocalyst on this computer."
                                        : "Key " + licenseManager.maskedKey() + ". Deactivate to move it to another computer.";
    if (licenseManager.unlocked()) return "Unlocked by your Vocalyst license on this computer.";
    return "Not activated on this computer.";
}

juce::Rectangle<int> SettingsPanel::card() const
{
    const int wanted = 44 + 54 + (int) rows.size() * rowH + 12 + 16 + 8 + 36;
    return getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 40, 720), juce::jmin (getHeight() - 24, wanted));
}

void SettingsPanel::paint (juce::Graphics& g)
{
    auto& t = theme();
    g.fillAll ((t.light ? juce::Colours::white : juce::Colours::black).withAlpha (t.light ? 0.55f : 0.7f));
    auto c = card();
    drawPanel (g, c.toFloat(), true);
    auto r = c.reduced (28, 22);
    drawText (g, "SETTINGS", r.removeFromTop (26), juce::Justification::centredLeft, t.text, fontBold (20.f));
    drawText (g, "Saved for this computer, shared by every Vocalyst window.", r.removeFromTop (18), juce::Justification::centredLeft, t.dim, font (12.f));
    r.removeFromTop (10);
    for (auto& row : rows)
    {
        auto line = r.removeFromTop (rowH);
        auto textArea = line.withTrimmedRight (210);
        drawText (g, row.title, textArea.removeFromTop (20), juce::Justification::centredLeft, t.text, font (13.5f, true));
        if (row.isLicense)
            drawText (g, licenseHelp(), textArea, juce::Justification::topLeft, licenseMessageIsError && licenseMessage.isNotEmpty() ? t.danger : t.dim, font (11.5f));
        else
            drawText (g, row.help, textArea, juce::Justification::topLeft, t.dim, font (11.5f));
        g.setColour (t.border.withAlpha (0.6f));
        g.drawHorizontalLine (line.getBottom() - 1, (float) line.getX(), (float) line.getRight());
    }
    r.removeFromBottom (36 + 8);
    const juce::String name = product == Product::Tune ? "Vocalyst Tune " : "Vocalyst ";
    drawText (g, name + juce::String (JucePlugin_VersionString) + "   -   settings file: " + Settings::get().file().getFullPathName(),
              r.removeFromBottom (16), juce::Justification::centredLeft, t.dim, font (10.5f));
}

void SettingsPanel::resized()
{
    auto c = card();
    auto r = c.reduced (28, 22);
    r.removeFromTop (54);
    for (auto& row : rows)
    {
        auto line = r.removeFromTop (rowH);
        auto ctl = line.removeFromRight (200).withSizeKeepingCentre (200, 30);
        if (dynamic_cast<juce::ComboBox*> (row.control) != nullptr) row.control->setBounds (ctl);
        else row.control->setBounds (ctl.removeFromRight (row.isLicense ? 116 : 72));
    }
    auto bottom = r.removeFromBottom (36);
    closeBtn.setBounds (bottom.removeFromRight (100));
    bottom.removeFromRight (8);
    resetBtn.setBounds (bottom.removeFromRight (160));
    presetsFolderBtn.setBounds (bottom.removeFromLeft (170));
    bottom.removeFromLeft (8);
    communityFolderBtn.setBounds (bottom.removeFromLeft (190));
}

} // namespace vocalyst::ui
