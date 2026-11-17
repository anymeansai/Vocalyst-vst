#include "HeaderBar.h"
#include "AutoKeyMenu.h"

namespace vocalyst::ui
{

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
    presetName.setFont (font (17.f, true));
    presetName.setColour (juce::Label::textColourId, t.text);
    presetMeta.setFont (font (12.5f));
    presetMeta.setColour (juce::Label::textColourId, t.dim);
    keyLabel.setFont (fontLabel (11.f));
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
    juce::Component::SafePointer<HeaderBar> safe (this);
    ui::showAutoKeyMenu (processor, autoKeyBtn, [safe] { if (safe != nullptr) safe->refresh(); });
}

void HeaderBar::paint (juce::Graphics& g)
{
    drawBar (g, getLocalBounds(), true);
    auto logo = getLocalBounds().removeFromLeft (180).reduced (14, 17);
    drawLogoMark (g, logo.removeFromLeft (30).toFloat());
    drawText (g, "VOCALYST", logo.withTrimmedLeft (8), juce::Justification::centredLeft, theme().text, fontBold (17.f).withExtraKerningFactor (0.14f));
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
