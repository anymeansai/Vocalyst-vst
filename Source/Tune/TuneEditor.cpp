#include "TuneEditor.h"
#include "../Plugin/UI/AutoKeyMenu.h"

namespace vocalyst
{
using namespace ui;

//==============================================================================
TuneEditor::Header::Header (TuneEditor& e) : editor (e)
{
    addAndMakeVisible (autoKeyBtn);
    autoKeyBtn.setTooltip ("Pull the song key from Vocalyst Auto Key, or detect it from this vocal");
    autoKeyBtn.onClick = [this] { showAutoKeyMenu (editor.tuneProcessor, autoKeyBtn, {}); };
    addAndMakeVisible (gearBtn);
    gearBtn.onClick = [this] { editor.openSettings(); };
}

void TuneEditor::Header::paint (juce::Graphics& g)
{
    auto& t = theme();
    drawBar (g, getLocalBounds(), true);
    auto logo = getLocalBounds().removeFromLeft (260).reduced (14, 15);
    drawLogoMark (g, logo.removeFromLeft (30).toFloat());
    logo.removeFromLeft (8);
    const auto brand = fontBold (17.f).withExtraKerningFactor (0.14f);
    const int w = (int) std::ceil (juce::GlyphArrangement::getStringWidth (brand, "VOCALYST")) + 10;
    drawText (g, "VOCALYST", logo.removeFromLeft (w), juce::Justification::centredLeft, t.text, brand);
    drawText (g, "TUNE", logo, juce::Justification::centredLeft, t.metal ? t.dim : t.accent2, brand);

    // current key, centred
    auto& p = editor.tuneProcessor;
    const juce::String key = scales::keyName (p.getKey(), p.getScale()) + (p.isAutoKeyLinked() ? "   (linked)" : "");
    auto mid = getLocalBounds().withTrimmedLeft (260).withTrimmedRight (160);
    drawText (g, "KEY", mid.removeFromLeft (mid.getWidth() / 2 - 6), juce::Justification::centredRight, t.dim, fontLabel (11.f));
    mid.removeFromLeft (12);
    drawText (g, key, mid, juce::Justification::centredLeft, t.text, font (17.f, true));
}

void TuneEditor::Header::resized()
{
    auto r = getLocalBounds().reduced (10, 10);
    gearBtn.setBounds (r.removeFromRight (34).reduced (0, 4));
    r.removeFromRight (8);
    autoKeyBtn.setBounds (r.removeFromRight (96).reduced (0, 4));
}

//==============================================================================
TuneEditor::Footer::Footer (TuneProcessor& p)
    : mixKnob ("Dry/Wet", p.apvts.getParameter (ids::mix)),
      outKnob ("Output", p.apvts.getParameter (ids::outGain))
{
    addAndMakeVisible (mixKnob); addAndMakeVisible (outKnob);
    addAndMakeVisible (inMeter); addAndMakeVisible (outMeter);
    for (auto* b : { &bypassBtn, &liveBtn }) { b->setClickingTogglesState (true); addAndMakeVisible (b); }
    bypassBtn.setTooltip ("Hear the uncorrected vocal (time-aligned with the corrected one)");
    liveBtn.setTooltip ("Live: zero-latency mode for tracking. Tune splices inside one pitch period instead of using its studio window, and reports no latency to the DAW.");
    mixKnob.slider.setTooltip ("Dry/Wet: 100 % = fully corrected. Lower it to blend in the original");
    outKnob.slider.setTooltip ("Output trim");
    if (auto* bp = p.apvts.getParameter (ids::bypass)) bypassAtt = std::make_unique<juce::ButtonParameterAttachment> (*bp, bypassBtn);
    if (auto* lp = p.apvts.getParameter (ids::live))   liveAtt   = std::make_unique<juce::ButtonParameterAttachment> (*lp, liveBtn);
    latencyLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (latencyLabel);
    hint.setJustificationType (juce::Justification::centred);
    hint.setText ("Set the key, pick the notes, choose how hard it corrects.", juce::dontSendNotification);
    addAndMakeVisible (hint);
    lookAndFeelChanged();
}

void TuneEditor::Footer::lookAndFeelChanged()
{
    auto& t = theme();
    latencyLabel.setFont (font (12.f)); latencyLabel.setColour (juce::Label::textColourId, t.dim);
    hint.setFont (font (12.f)); hint.setColour (juce::Label::textColourId, t.dim);
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, t.danger);
    repaint();
}

void TuneEditor::Footer::paint (juce::Graphics& g) { drawBar (g, getLocalBounds(), false); }

void TuneEditor::Footer::resized()
{
    auto r = getLocalBounds().reduced (12, 4);
    inMeter.setBounds (r.removeFromLeft (110).reduced (6, 20));
    r.removeFromLeft (8);
    auto buttons = r.removeFromLeft (160).withSizeKeepingCentre (160, 30);
    bypassBtn.setBounds (buttons.removeFromLeft (84)); buttons.removeFromLeft (6);
    liveBtn.setBounds (buttons);
    latencyLabel.setBounds (r.removeFromRight (120));
    outMeter.setBounds (r.removeFromRight (110).reduced (6, 20));
    outKnob.setBounds (r.removeFromRight (66));
    mixKnob.setBounds (r.removeFromRight (66));
    hint.setBounds (r);
}

//==============================================================================
TuneEditor::TuneEditor (TuneProcessor& p)
    : AudioProcessorEditor (p), tuneProcessor (p), header (*this), footer (p), tuneView (p),
      settings (p.license(), SettingsPanel::Product::Tune), activation (p.license(), "Vocalyst Tune", "Vocalyst")
{
    auto& s = Settings::get();
    lnf.applyTheme();
    setLookAndFeel (&lnf);

    addAndMakeVisible (content);
    content.addAndMakeVisible (header);
    content.addAndMakeVisible (footer);
    content.addAndMakeVisible (tuneView);
    content.addChildComponent (updateBanner);
    content.addChildComponent (settings);
    content.addChildComponent (activation);
    content.addChildComponent (tooltips);
    tooltips.setAlwaysOnTop (true);
    settings.onClose = [this] { settings.setVisible (false); };
    settings.onLicenseChanged = [this] { settings.setVisible (false); activation.refresh(); };

    // first-open defaults for a fresh instance (not for a session being reopened)
    if (! (bool) tuneProcessor.getUiProperty ("seeded", false))
    {
        tuneProcessor.setUiProperty ("seeded", true);
        if (s.autoKeyLinkDefault()) tuneProcessor.setAutoKeyLinked (true);
        if (s.liveDefault())
            if (auto* lp = tuneProcessor.apvts.getParameter (ids::live)) lp->setValueNotifyingHost (1.f);
    }

    s.addChangeListener (this);
    applyTheme();
    activation.refresh();
    timerCallback();
    startTimerHz (8);
}

TuneEditor::~TuneEditor()
{
    Settings::get().removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void TuneEditor::timerCallback()
{
    footer.inMeter.setLevels (tuneProcessor.inputLevel (0), tuneProcessor.inputLevel (1));
    footer.outMeter.setLevels (tuneProcessor.outputLevel (0), tuneProcessor.outputLevel (1));
    const int lat = tuneProcessor.currentLatencySamples();
    footer.latencyLabel.setText (tuneProcessor.isLiveMode() && lat == 0 ? "Live  -  0 latency" : (lat > 0 ? "Latency " + juce::String (lat) + " smp" : "Zero latency"),
                                 juce::dontSendNotification);
    header.autoKeyBtn.setToggleState (tuneProcessor.isAutoKeyLinked(), juce::dontSendNotification);
    header.repaint();
}

void TuneEditor::applyTheme()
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
        setSize ((int) std::round ((float) baseWidth * scale), (int) std::round ((float) baseHeight * scale));
    }
    sendLookAndFeelChange();
    repaint();
}

void TuneEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, baseWidth, baseHeight);
    auto r = content.getLocalBounds();
    header.setBounds (r.removeFromTop (headerH));
    footer.setBounds (r.removeFromBottom (footerH));
    tuneView.setBounds (r);
    settings.setBounds (content.getLocalBounds());
    activation.setBounds (content.getLocalBounds());
    updateBanner.setAnchor (baseWidth - 16, baseHeight - footerH - 12);
}

} // namespace vocalyst
