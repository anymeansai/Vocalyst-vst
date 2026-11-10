#include "HeaderBar.h"

namespace vocalyst::ui
{

void GearButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto& t = theme();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float rad = juce::jmin (t.pillRadius, r.getHeight() * 0.5f);
    if (t.metal)
    {
        g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xffd5d8dc) : juce::Colour (0xfff2f3f5), 0.f, r.getY(), juce::Colour (0xffcfd3d8), 0.f, r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawRoundedRectangle (r, rad, 1.f);
    }
    else
    {
        g.setColour (down ? t.surface2.contrasting (0.08f) : (highlighted ? t.surface2.contrasting (0.04f) : t.surface2));
        g.fillRoundedRectangle (r, rad);
        g.setColour (t.border);
        g.drawRoundedRectangle (r, rad, 1.f);
    }
    // gear
    auto c = r.getCentre();
    const float R = r.getHeight() * 0.26f, rIn = R * 0.55f;
    juce::Path gear;
    for (int i = 0; i < 8; ++i)
    {
        const float a0 = (float) i / 8.f * juce::MathConstants<float>::twoPi;
        const float a1 = a0 + 0.22f, a2 = a0 + 0.39f, a3 = a0 + 0.61f;
        auto pt = [&] (float a, float rad2) { return juce::Point<float> (c.x + rad2 * std::cos (a), c.y + rad2 * std::sin (a)); };
        if (i == 0) gear.startNewSubPath (pt (a0, R * 0.78f)); else gear.lineTo (pt (a0, R * 0.78f));
        gear.lineTo (pt (a1, R)); gear.lineTo (pt (a2, R)); gear.lineTo (pt (a3, R * 0.78f));
    }
    gear.closeSubPath();
    gear.addEllipse (c.x - rIn, c.y - rIn, rIn * 2.f, rIn * 2.f);
    gear.setUsingNonZeroWinding (false);
    g.setColour (t.metal ? juce::Colour (0xff1b1e22) : t.text);
    g.fillPath (gear);
}

HeaderBar::HeaderBar (VocalystProcessor& p) : processor (p)
{
    for (auto* b : { &prevBtn, &nextBtn }) addAndMakeVisible (b);
    prevBtn.onClick = [this] { processor.prevPreset(); };
    nextBtn.onClick = [this] { processor.nextPreset(); };

    presetName.setJustificationType (juce::Justification::centredLeft);
    presetMeta.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (presetName);
    addAndMakeVisible (presetMeta);

    auto setupTab = [this] (PillButton& b, int tab)
    {
        b.getProperties().set ("segment", true);
        addAndMakeVisible (b);
        b.onClick = [this, tab] { setTab (tab); if (onTabChanged) onTabChanged (tab); };
    };
    setupTab (tabPresets, Presets);
    setupTab (tabMix, Mix);
    setupTab (tabTune, Tune);
    setupTab (tabCommunity, Community);

    keyLabel.setText ("KEY", juce::dontSendNotification);
    keyLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (keyLabel);

    for (int i = 0; i < scales::keyNames().size(); ++i) keyBox.addItem (scales::keyNames()[i], i + 1);
    for (int i = 0; i < scales::scaleNames().size(); ++i) scaleBox.addItem (scales::scaleNames()[i], i + 1);
    addAndMakeVisible (keyBox);
    addAndMakeVisible (scaleBox);
    if (auto* kp = processor.apvts.getParameter (ids::key))   keyAtt   = std::make_unique<juce::ComboBoxParameterAttachment> (*kp, keyBox);
    if (auto* sp = processor.apvts.getParameter (ids::scale)) scaleAtt = std::make_unique<juce::ComboBoxParameterAttachment> (*sp, scaleBox);

    addAndMakeVisible (autoKeyBtn);
    autoKeyBtn.setTooltip ("Pull the song key from Vocalyst Auto Key, or detect it from this vocal");
    autoKeyBtn.onClick = [this] { showAutoKeyMenu(); };
    addAndMakeVisible (analyzeBtn);
    analyzeBtn.getProperties().set ("primary", true);
    analyzeBtn.setTooltip ("Listen to the vocal and propose a starting mix");
    analyzeBtn.onClick = [this] { if (onAnalyze) onAnalyze(); };
    addAndMakeVisible (gearBtn);
    gearBtn.onClick = [this] { if (onSettings) onSettings(); };

    processor.addVocalystListener (this);
    refresh();
    startTimerHz (4);
}

HeaderBar::~HeaderBar()
{
    processor.removeVocalystListener (this);
}

void HeaderBar::setTab (int tab)
{
    currentTab = tab;
    tabPresets.setActive (tab == Presets);
    tabMix.setActive (tab == Mix);
    tabTune.setActive (tab == Tune);
    tabCommunity.setActive (tab == Community);
}

void HeaderBar::presetChanged() { refresh(); }
void HeaderBar::keyChanged() { refresh(); }
void HeaderBar::timerCallback() { refresh(); }

void HeaderBar::refresh()
{
    auto& t = theme();
    presetName.setFont (font (14.5f, true));
    presetName.setColour (juce::Label::textColourId, t.text);
    presetMeta.setFont (font (11.f));
    presetMeta.setColour (juce::Label::textColourId, t.dim);
    keyLabel.setFont (fontLabel (10.5f));
    keyLabel.setColour (juce::Label::textColourId, t.dim);

    presetName.setText (processor.getCurrentPresetName(), juce::dontSendNotification);
    const auto genre = processor.getUiProperty ("presetGenre", "").toString();
    const bool adlib = (bool) processor.getUiProperty ("presetAdlib", false);
    juce::String meta = genre.isNotEmpty() ? genre + "  -  " + (adlib ? "Ad-lib" : "Main Vocal") : "User preset";
    const int idx = processor.getCurrentFactoryIndex();
    if (idx >= 0) meta += "  -  " + juce::String (idx + 1) + "/" + juce::String ((int) presets::factory().size());
    presetMeta.setText (meta, juce::dontSendNotification);
    autoKeyBtn.setToggleState (processor.isAutoKeyLinked(), juce::dontSendNotification);
    autoKeyBtn.setButtonText (processor.isAutoKeyLinked() ? "AUTO KEY  *" : "AUTO KEY");
    repaint();
}

void HeaderBar::showAutoKeyMenu()
{
    juce::PopupMenu m;
    auto shared = sharedkey::read();
    juce::String sharedText = "Pull key from Vocalyst Auto Key";
    if (shared.valid)
        sharedText += " (" + scales::keyName (shared.key, shared.scale) + ", " + juce::String ((int) (shared.confidence * 100.f)) + "%)";
    m.addSectionHeader ("Auto Key");
    m.addItem (1, sharedText, shared.valid);
    m.addItem (2, "Link: follow Vocalyst Auto Key automatically", true, processor.isAutoKeyLinked());
    m.addSeparator();
    auto est = processor.inputKeyDetector().estimate();
    juce::String detText = "Detect key from this vocal";
    if (est.valid) detText += " (" + scales::keyName (est.key, est.scale) + ", " + juce::String ((int) (est.confidence * 100.f)) + "%)";
    else detText += " (listening... play some audio)";
    m.addItem (3, detText, est.valid);
    m.addItem (4, "Reset vocal key detection");
    m.addSeparator();
    m.addItem (5, "Scale: Chromatic (no key)");
    juce::Component::SafePointer<HeaderBar> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (autoKeyBtn), [safe] (int r)
    {
        if (safe == nullptr) return;
        auto* self = safe.getComponent();
        auto& proc = self->processor;
        switch (r)
        {
            case 1: proc.applySharedKey(); break;
            case 2: proc.setAutoKeyLinked (! proc.isAutoKeyLinked()); if (proc.isAutoKeyLinked()) proc.applySharedKey(); break;
            case 3: { auto e = proc.inputKeyDetector().estimate(); if (e.valid) proc.setKey (e.key, e.scale); break; }
            case 4: proc.inputKeyDetector().reset(); break;
            case 5: proc.setKey (proc.getKey(), scales::Chromatic); break;
            default: break;
        }
        self->refresh();
    });
}

void HeaderBar::paint (juce::Graphics& g)
{
    drawBar (g, getLocalBounds(), true);
    auto logo = getLocalBounds().removeFromLeft (180).reduced (14, 17);
    drawLogoMark (g, logo.removeFromLeft (30).toFloat());
    drawText (g, "VOCALYST", logo.withTrimmedLeft (8), juce::Justification::centredLeft, theme().text, fontBold (16.f).withExtraKerningFactor (0.12f));
    if (! tabsArea.isEmpty()) drawSegmentTrack (g, tabsArea.toFloat());
}

void HeaderBar::resized()
{
    auto r = getLocalBounds().reduced (10, 10);
    r.removeFromLeft (170);

    prevBtn.setBounds (r.removeFromLeft (30).reduced (0, 6));
    r.removeFromLeft (4);
    auto nameArea = r.removeFromLeft (172);
    presetName.setBounds (nameArea.removeFromTop (nameArea.getHeight() / 2 + 2));
    presetMeta.setBounds (nameArea);
    r.removeFromLeft (4);
    nextBtn.setBounds (r.removeFromLeft (30).reduced (0, 6));

    gearBtn.setBounds (r.removeFromRight (34).reduced (0, 6));
    r.removeFromRight (8);
    analyzeBtn.setBounds (r.removeFromRight (80).reduced (0, 6));
    r.removeFromRight (8);
    autoKeyBtn.setBounds (r.removeFromRight (86).reduced (0, 6));
    r.removeFromRight (8);
    scaleBox.setBounds (r.removeFromRight (102).reduced (0, 6));
    r.removeFromRight (4);
    keyBox.setBounds (r.removeFromRight (56).reduced (0, 6));
    keyLabel.setBounds (r.removeFromRight (30).reduced (0, 6));
    r.removeFromRight (8);

    tabsArea = r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 8, 380), r.getHeight()).reduced (0, 6);
    auto tabs = tabsArea.reduced (3, 3);
    const int w = tabs.getWidth() / 4;
    tabPresets.setBounds (tabs.removeFromLeft (w));
    tabMix.setBounds (tabs.removeFromLeft (w));
    tabTune.setBounds (tabs.removeFromLeft (w));
    tabCommunity.setBounds (tabs);
}

} // namespace vocalyst::ui
