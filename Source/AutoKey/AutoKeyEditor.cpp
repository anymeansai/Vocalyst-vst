#include "AutoKeyEditor.h"

namespace vocalyst
{
using namespace ui;

AutoKeyEditor::AutoKeyEditor (AutoKeyProcessor& p) : AudioProcessorEditor (p), keyProcessor (p)
{
    applyTheme();
    setLookAndFeel (&lnf);
    addAndMakeVisible (sendBtn); addAndMakeVisible (resetBtn); addAndMakeVisible (autoBtn);
    sendBtn.getProperties().set ("primary", true);
    sendBtn.onClick = [this] { keyProcessor.sendToVocalyst(); timerCallback(); };
    resetBtn.onClick = [this] { keyProcessor.detector().reset(); timerCallback(); };
    autoBtn.setActive (keyProcessor.isAutoSend());
    autoBtn.onClick = [this] { keyProcessor.setAutoSend (! keyProcessor.isAutoSend()); autoBtn.setActive (keyProcessor.isAutoSend()); };
    status.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (status);
    lookAndFeelChanged();
    setSize (420, 330);
    Settings::get().addChangeListener (this);
    timerCallback();
    startTimerHz (8);
}

AutoKeyEditor::~AutoKeyEditor()
{
    Settings::get().removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void AutoKeyEditor::applyTheme()
{
    ui::setTheme ((ui::ThemeId) juce::jlimit (0, 2, Settings::get().theme()));
    lnf.applyTheme();
    sendLookAndFeelChange();
    repaint();
}

void AutoKeyEditor::lookAndFeelChanged()
{
    status.setFont (font (11.5f));
    status.setColour (juce::Label::textColourId, theme().dim);
    repaint();
}

void AutoKeyEditor::timerCallback()
{
    // pick up a theme change made from the Vocalyst window (same settings file)
    if (Settings::get().reloadIfChanged() && Settings::get().theme() != (int) ui::currentThemeId()) applyTheme();
    result = keyProcessor.current();
    auto sent = keyProcessor.lastSentText();
    status.setText (sent.isNotEmpty() ? "Sent " + sent : "Place on the beat or master bus. Vocalyst picks the key up from the AUTO KEY menu.", juce::dontSendNotification);
    repaint();
}

void AutoKeyEditor::paint (juce::Graphics& g)
{
    auto& t = theme();
    drawWindowBackground (g, getLocalBounds());
    auto r = getLocalBounds().reduced (18, 14);

    auto head = r.removeFromTop (34);
    drawLogoMark (g, head.removeFromLeft (30).toFloat().reduced (2.f));
    head.removeFromLeft (8);
    drawText (g, "VOCALYST AUTO KEY", head, juce::Justification::centredLeft, t.text, fontBold (18.f).withExtraKerningFactor (0.08f));

    r.removeFromTop (8);
    auto keyArea = r.removeFromTop (90);
    drawPanel (g, keyArea.toFloat(), true);
    drawText (g, result.valid ? scales::keyName (result.key, result.scale) : "Listening...", keyArea.withTrimmedBottom (26), juce::Justification::centred, t.text, fontBold (36.f));
    juce::String meta = result.valid ? "Confidence " + juce::String ((int) (result.confidence * 100.f)) + " %   -   " + juce::String (result.seconds, 1) + " s analysed"
                                     : juce::String (result.seconds, 1) + " s analysed";
    drawText (g, meta, keyArea.withTrimmedTop (60), juce::Justification::centred, t.dim, font (12.f));

    // confidence bar
    r.removeFromTop (10);
    auto bar = r.removeFromTop (6);
    g.setColour (t.track);
    g.fillRoundedRectangle (bar.toFloat(), 3.f);
    g.setColour (t.arc);
    g.fillRoundedRectangle (bar.withWidth ((int) ((float) bar.getWidth() * result.confidence)).toFloat(), 3.f);

    // chroma
    r.removeFromTop (12);
    auto chroma = r.removeFromTop (90);
    drawSectionLabel (g, "Pitch class energy", chroma.removeFromTop (14));
    float mx = 1.0e-6f;
    for (auto v : result.chroma) mx = juce::jmax (mx, v);
    const int w = chroma.getWidth() / 12;
    for (int i = 0; i < 12; ++i)
    {
        auto col = chroma.removeFromLeft (w).reduced (3, 0);
        auto label = col.removeFromBottom (14);
        const float h = (float) col.getHeight() * (result.chroma[(size_t) i] / mx);
        const bool inKey = result.valid && scales::noteInScale (i, result.key, result.scale);
        g.setColour (t.metal ? juce::Colours::black.withAlpha (0.18f) : t.surface2);
        g.fillRoundedRectangle (col.toFloat(), 3.f);
        g.setColour (inKey ? t.arc : t.dim.withAlpha (0.5f));
        g.fillRoundedRectangle (col.withTop (col.getBottom() - (int) h).toFloat(), 3.f);
        drawText (g, scales::keyNames()[i], label, juce::Justification::centred, result.valid && i == result.key ? t.text : t.dim, font (10.5f, i == result.key));
    }
}

void AutoKeyEditor::resized()
{
    auto r = getLocalBounds().reduced (18, 14);
    status.setBounds (r.removeFromBottom (18));
    r.removeFromBottom (6);
    auto row = r.removeFromBottom (32);
    const int w = (row.getWidth() - 16) / 3;
    sendBtn.setBounds (row.removeFromLeft (w)); row.removeFromLeft (8);
    autoBtn.setBounds (row.removeFromLeft (w)); row.removeFromLeft (8);
    resetBtn.setBounds (row);
}

} // namespace vocalyst
