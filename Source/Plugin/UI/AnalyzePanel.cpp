#include "AnalyzePanel.h"

namespace vocalyst::ui
{

AnalyzePanel::AnalyzePanel (VocalystProcessor& p) : processor (p)
{
    for (auto* b : { &applyBtn, &resetBtn, &closeBtn }) addAndMakeVisible (b);
    applyBtn.getProperties().set ("primary", true);
    applyBtn.onClick = [this] { processor.applySuggestions (suggestions); if (onClose) onClose(); };
    resetBtn.onClick = [this] { processor.analyzer().reset(); refresh(); };
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    setVisible (false);
}

void AnalyzePanel::open()
{
    refresh();
    setVisible (true);
    toFront (true);
    startTimerHz (4);
}

void AnalyzePanel::timerCallback()
{
    if (! isVisible()) { stopTimer(); return; }
    refresh();
}

void AnalyzePanel::refresh()
{
    stats = processor.analyzer().snapshot();
    suggestions = VocalAnalyzer::suggest (stats);
    applyBtn.setEnabled (stats.valid && ! suggestions.empty());
    repaint();
}

static juce::Rectangle<int> analyzeCard (juce::Rectangle<int> b)
{
    return b.withSizeKeepingCentre (juce::jmin (b.getWidth() - 40, 820), juce::jmin (b.getHeight() - 24, 540));
}

void AnalyzePanel::paint (juce::Graphics& g)
{
    auto& t = theme();
    g.fillAll ((t.light ? juce::Colours::white : juce::Colours::black).withAlpha (t.light ? 0.55f : 0.7f));
    auto card = analyzeCard (getLocalBounds());
    drawPanel (g, card.toFloat(), true);

    auto r = card.reduced (24, 18);
    drawText (g, "ANALYZE", r.removeFromTop (28), juce::Justification::centredLeft, t.text, fontBold (20.f));
    drawText (g, "Play the vocal. The analyzer measures the raw input while the song runs and proposes a starting mix, with the reasoning for each move.",
              r.removeFromTop (20), juce::Justification::centredLeft, t.dim, font (12.5f));
    r.removeFromTop (10);

    // stats grid (LCD readouts on metal, soft tiles otherwise)
    auto grid = r.removeFromTop (58);
    struct Cell { juce::String k, v; };
    std::vector<Cell> cells;
    cells.push_back ({ "LISTENED", juce::String (stats.seconds, 1) + " s" });
    cells.push_back ({ "LEVEL (RMS)", stats.valid ? juce::String ((int) stats.rmsDb) + " dB" : "--" });
    cells.push_back ({ "PEAK", stats.valid ? juce::String ((int) stats.peakDb) + " dB" : "--" });
    cells.push_back ({ "NOISE FLOOR", stats.valid && stats.noiseFloorDb > -99.f ? juce::String ((int) stats.noiseFloorDb) + " dB" : "--" });
    cells.push_back ({ "LOUD / QUIET", stats.valid ? juce::String ((int) stats.loudP90) + " / " + juce::String ((int) stats.loudP10) + " dB" : "--" });
    cells.push_back ({ "TILT", stats.valid ? juce::String (stats.tiltDbPerOct, 1) + " dB/oct" : "--" });
    cells.push_back ({ "SIBILANCE", stats.valid ? juce::String ((int) (stats.sibilanceRatio * 100.f)) + " %" : "--" });
    const int cw = grid.getWidth() / (int) cells.size();
    for (auto& c : cells)
    {
        auto cell = grid.removeFromLeft (cw).reduced (3, 0);
        if (t.metal)
        {
            drawLcdBox (g, cell.toFloat());
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.setFont (fontLabel (10.5f));
            g.drawText (c.k, cell.reduced (8, 6).removeFromTop (14), juce::Justification::centredLeft);
            g.setColour (lcdTextColour());
        }
        else
        {
            g.setColour (t.surface2);
            g.fillRoundedRectangle (cell.toFloat(), 8.f);
            g.setColour (t.border);
            g.drawRoundedRectangle (cell.toFloat().reduced (0.5f), 8.f, 1.f);
            g.setColour (t.dim);
            g.setFont (fontLabel (10.5f));
            g.drawText (c.k, cell.reduced (8, 6).removeFromTop (14), juce::Justification::centredLeft);
            g.setColour (t.text);
        }
        g.setFont (font (16.f, true));
        g.drawText (c.v, cell.reduced (8, 6).withTrimmedTop (16), juce::Justification::centredLeft);
    }
    r.removeFromTop (12);
    r.removeFromBottom (44); // buttons

    if (! stats.valid)
    {
        g.setColour (t.accent2);
        g.setFont (font (14.f));
        g.drawFittedText ("Listening... start playback so the singer is heard for at least a second.", r, juce::Justification::centred, 2);
        return;
    }
    drawSectionLabel (g, "Suggestions", r.removeFromTop (16));
    for (auto& s : suggestions)
    {
        auto row = r.removeFromTop (50);
        if (row.getHeight() < 40) break;
        g.setColour (t.ok);
        g.fillEllipse (row.removeFromLeft (14).withHeight (18).withSizeKeepingCentre (8, 8).toFloat());
        row.removeFromLeft (8);
        auto titleArea = row.removeFromLeft (92);
        g.setColour (t.text);
        g.setFont (font (12.5f, true));
        g.drawText (s.title, titleArea.withTrimmedTop (2), juce::Justification::topLeft);
        g.setColour (t.dim);
        g.setFont (font (12.f));
        g.drawFittedText (s.text, row.reduced (0, 1), juce::Justification::topLeft, 3);
    }
}

void AnalyzePanel::resized()
{
    auto card = analyzeCard (getLocalBounds());
    auto row = card.reduced (24, 18).removeFromBottom (34);
    closeBtn.setBounds (row.removeFromRight (90));
    row.removeFromRight (8);
    resetBtn.setBounds (row.removeFromRight (120));
    applyBtn.setBounds (row.removeFromLeft (190));
}

} // namespace vocalyst::ui
