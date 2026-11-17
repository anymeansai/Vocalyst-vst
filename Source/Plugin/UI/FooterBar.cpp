#include "FooterBar.h"

namespace vocalyst::ui
{

FooterBar::FooterBar (VocalystProcessor& p)
    : processor (p),
      inKnob ("Input", p.apvts.getParameter (ids::inGain)),
      mixKnob ("Dry/Wet", p.apvts.getParameter (ids::mix)),
      outKnob ("Output", p.apvts.getParameter (ids::outGain))
{
    addAndMakeVisible (inKnob); addAndMakeVisible (mixKnob); addAndMakeVisible (outKnob);
    addAndMakeVisible (inMeter); addAndMakeVisible (outMeter);
    latencyLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (latencyLabel);
    hint.setJustificationType (juce::Justification::centred);
    hint.setText ("Pick a preset, set the key, press Analyze.", juce::dontSendNotification);
    addAndMakeVisible (hint);
    for (auto* b : { &bypassBtn, &matchBtn, &liveBtn }) { b->setClickingTogglesState (true); addAndMakeVisible (b); }
    liveBtn.setTooltip ("Live: zero-latency mode for tracking. Tune splices inside one pitch period (under 5 ms, about 0 when on pitch) instead of its 20 ms window, and the plugin reports no latency to the DAW.");
    mixKnob.slider.setTooltip ("Dry/Wet: 100 % = the whole vocal goes through the chain (normal insert). Lower it only for parallel blends.");
    inKnob.slider.setTooltip ("Input trim before the chain");
    outKnob.slider.setTooltip ("Output trim after the chain");
    bypassBtn.setTooltip ("Hear the dry vocal (time-aligned with the processed signal)");
    matchBtn.setTooltip ("Gain match: compare processed and dry at the same loudness");
    metersBtn.setTooltip ("Show the spectrum analyzer and stereo width meters");
    if (auto* bp = processor.apvts.getParameter (ids::bypass)) bypassAtt = std::make_unique<juce::ButtonParameterAttachment> (*bp, bypassBtn);
    if (auto* mp = processor.apvts.getParameter (ids::match))  matchAtt  = std::make_unique<juce::ButtonParameterAttachment> (*mp, matchBtn);
    if (auto* lp = processor.apvts.getParameter (ids::live))   liveAtt   = std::make_unique<juce::ButtonParameterAttachment> (*lp, liveBtn);
    addAndMakeVisible (metersBtn);
    metersBtn.onClick = [this] { metersBtn.setActive (! metersBtn.isActive()); if (onMetersToggled) onMetersToggled (metersBtn.isActive()); };
    matchLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (matchLabel);
    lookAndFeelChanged();
    timerCallback();
    startTimerHz (30);
}

void FooterBar::lookAndFeelChanged()
{
    auto& t = theme();
    latencyLabel.setFont (font (12.f)); latencyLabel.setColour (juce::Label::textColourId, t.dim);
    hint.setFont (font (12.f)); hint.setColour (juce::Label::textColourId, t.dim);
    matchLabel.setFont (font (11.f)); matchLabel.setColour (juce::Label::textColourId, t.dim);
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, t.danger);
    repaint();
}

void FooterBar::timerCallback()
{
    inMeter.setLevels (processor.inputLevel (0), processor.inputLevel (1));
    outMeter.setLevels (processor.outputLevel (0), processor.outputLevel (1));
    const int lat = (int) processor.currentLatencySamples();
    latencyLabel.setText (processor.isLiveMode() ? "Live  -  0 latency" : (lat > 0 ? "Latency " + juce::String (lat) + " smp" : "Zero latency"), juce::dontSendNotification);
    const float mg = processor.matchGainDbNow();
    matchLabel.setText (processor.isMatchOn() ? "match " + juce::String (mg >= 0.f ? "+" : "") + juce::String (mg, 1) + " dB" : "A/B at equal loudness", juce::dontSendNotification);
}

void FooterBar::paint (juce::Graphics& g)
{
    drawBar (g, getLocalBounds(), false);
}

void FooterBar::resized()
{
    auto r = getLocalBounds().reduced (12, 4);
    inKnob.setBounds (r.removeFromLeft (66));
    inMeter.setBounds (r.removeFromLeft (110).reduced (6, 22));
    r.removeFromLeft (8);
    auto ctl = r.removeFromLeft (366);
    auto row1 = ctl.removeFromTop (ctl.getHeight() / 2 + 2).reduced (0, 6);
    bypassBtn.setBounds (row1.removeFromLeft (84)); row1.removeFromLeft (6);
    matchBtn.setBounds (row1.removeFromLeft (112)); row1.removeFromLeft (6);
    liveBtn.setBounds (row1.removeFromLeft (66)); row1.removeFromLeft (6);
    metersBtn.setBounds (row1.removeFromLeft (84));
    matchLabel.setBounds (ctl.withTrimmedLeft (90).withWidth (112).reduced (0, 2));
    r.removeFromLeft (6);
    latencyLabel.setBounds (r.removeFromRight (100));
    outMeter.setBounds (r.removeFromRight (110).reduced (6, 22));
    outKnob.setBounds (r.removeFromRight (66));
    mixKnob.setBounds (r.removeFromRight (66));
    hint.setBounds (r);
}

} // namespace vocalyst::ui
