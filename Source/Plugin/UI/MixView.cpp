#include "MixView.h"

namespace vocalyst::ui
{

MixView::MixView (VocalystProcessor& p) : processor (p), chain (p), modulePanel (p), macros (p), meterStrip (p)
{
    addChildComponent (meterStrip);
    for (auto* b : { &modeSimple, &modeAdvanced }) { b->getProperties().set ("segment", true); addAndMakeVisible (b); }
    modeSimple.onClick   = [this] { processor.setSimpleMode (true);  refreshMode(); };
    modeAdvanced.onClick = [this] { processor.setSimpleMode (false); refreshMode(); };
    addAndMakeVisible (modeLabel);
    addAndMakeVisible (chain);
    addAndMakeVisible (modulePanel);
    addAndMakeVisible (macros);
    chain.onSelect = [this] (ModuleId id) { modulePanel.setModule (id); processor.setUiProperty ("selectedModule", (int) id); };
    const int sel = (int) processor.getUiProperty ("selectedModule", -1);
    if (sel >= 0 && sel < kNumModules && processor.isInChain ((ModuleId) sel)) { chain.setSelected ((ModuleId) sel); modulePanel.setModule ((ModuleId) sel); }
    else modulePanel.setModule (chain.getSelected());
    lookAndFeelChanged();
    refreshMode();
}

void MixView::lookAndFeelChanged()
{
    modeLabel.setFont (fontLabel (12.f));
    modeLabel.getProperties().set ("section", true);
    modeLabel.setColour (juce::Label::textColourId, theme().dim);
    repaint();
}

void MixView::setMetersVisible (bool on)
{
    metersVisible = on;
    meterStrip.setVisible (on);
    resized();
    repaint();
}

void MixView::refreshMode()
{
    const bool simple = processor.isSimpleMode();
    modeSimple.setActive (simple);
    modeAdvanced.setActive (! simple);
    modeLabel.setText (simple ? "SIMPLE MODE  -  six macros shape the preset" : "ADVANCED MODE  -  full control of every effect", juce::dontSendNotification);
    macros.setVisible (simple);
    chain.setVisible (! simple);
    modulePanel.setVisible (! simple);
    repaint();
}

void MixView::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    auto top = r.removeFromTop (28);
    modeTrack = top.removeFromRight (190);
    auto seg = modeTrack.reduced (3, 3);
    modeSimple.setBounds (seg.removeFromLeft (seg.getWidth() * 42 / 100));
    modeAdvanced.setBounds (seg);
    modeLabel.setBounds (top);
    r.removeFromTop (8);
    if (metersVisible) { meterStrip.setBounds (r.removeFromBottom (168)); r.removeFromBottom (8); }
    macros.setBounds (r);
    chain.setBounds (r.removeFromTop (ChainStrip::stripH));
    r.removeFromTop (10);
    modulePanel.setBounds (r);
}

void MixView::paint (juce::Graphics& g)
{
    // cards behind the child panels (drawn here so their shadows are not clipped by the children)
    drawSegmentTrack (g, modeTrack.toFloat());
    const juce::Component* panels[] = { &chain, &modulePanel, &macros };
    for (auto* c : panels)
        if (c->isVisible()) drawPanel (g, c->getBounds().toFloat(), true);
    if (meterStrip.isVisible()) drawPanel (g, meterStrip.getBounds().toFloat());
}

} // namespace vocalyst::ui
