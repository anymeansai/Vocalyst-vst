#include "MeterStrip.h"

namespace vocalyst::ui
{

MeterStrip::MeterStrip (VocalystProcessor& p) : processor (p)
{
    inSmooth.fill (-100.f); outSmooth.fill (-100.f);
    widthSmooth.fill (0.f); corrSmooth.fill (1.f);
}

void MeterStrip::timerCallback()
{
    processor.meters().getSnapshot (snap);
    hasData = snap.valid;
    for (size_t k = 0; k < inSmooth.size(); ++k)
    {
        // instant rise, ~25 dB/s fall
        inSmooth[k]  = snap.inDb[k]  > inSmooth[k]  ? snap.inDb[k]  : juce::jmax (snap.inDb[k],  inSmooth[k]  - 0.9f);
        outSmooth[k] = snap.outDb[k] > outSmooth[k] ? snap.outDb[k] : juce::jmax (snap.outDb[k], outSmooth[k] - 0.9f);
    }
    for (size_t b = 0; b < widthSmooth.size(); ++b)
    {
        widthSmooth[b] += 0.25f * (snap.width[b] - widthSmooth[b]);
        corrSmooth[b]  += 0.25f * (snap.corr[b]  - corrSmooth[b]);
    }
    repaint();
}

float MeterStrip::xForHz (float hz, juce::Rectangle<float> a) const
{
    const float t = std::log (juce::jlimit (30.f, 20000.f, hz) / 30.f) / std::log (20000.f / 30.f);
    return a.getX() + t * a.getWidth();
}

void MeterStrip::paint (juce::Graphics& g)
{
    if (! hasData)   // first paint before the timer has ticked
    {
        processor.meters().getSnapshot (snap);
        hasData = snap.valid;
        if (hasData) { inSmooth = snap.inDb; outSmooth = snap.outDb; widthSmooth = snap.width; corrSmooth = snap.corr; }
    }
    auto& t = theme();
    const bool lcd = t.metal;   // on metal the displays are dark LCD screens with amber traces
    const juce::Colour screen  = lcd ? juce::Colour (0xff0c0e10) : t.bg;
    const juce::Colour grid    = lcd ? juce::Colours::white.withAlpha (0.10f) : t.border;
    const juce::Colour tick    = lcd ? juce::Colours::white.withAlpha (0.5f) : t.dim;
    const juce::Colour inFill  = lcd ? juce::Colours::white.withAlpha (0.16f) : t.dim.withAlpha (0.25f);
    const juce::Colour outLine = lcd ? lcdTextColour() : t.accent2;

    // the MIX page draws the card behind this strip
    auto r = getLocalBounds().reduced (14, 8);
    auto head = r.removeFromTop (16);
    drawSectionLabel (g, "Spectrum  -  input (grey) vs output", head.removeFromLeft (360));
    const juce::String loud = "IN " + juce::String (processor.dryLoudnessDb(), 1) + " dB   OUT " + juce::String (processor.wetLoudnessDb(), 1) + " dB"
                            + (processor.isMatchOn() ? "   MATCH " + juce::String (processor.matchGainDbNow(), 1) + " dB" : "");
    drawText (g, loud, head, juce::Justification::centredRight, t.dim, fontLabel (10.5f));
    r.removeFromTop (4);

    auto imager = r.removeFromRight (juce::jmax (260, r.getWidth() * 36 / 100));
    r.removeFromRight (16);
    auto spec = r.toFloat();

    // ---- spectrum grid
    if (lcd) drawLcdBox (g, spec);
    else
    {
        g.setColour (screen);
        g.fillRoundedRectangle (spec, 8.f);
        g.setColour (t.border);
        g.drawRoundedRectangle (spec.reduced (0.5f), 8.f, 1.f);
    }
    const float dbTop = 0.f, dbBottom = -90.f;
    auto yForDb = [&] (float db) { return spec.getY() + (dbTop - juce::jlimit (dbBottom, dbTop, db)) / (dbTop - dbBottom) * spec.getHeight(); };
    g.setFont (font (9.5f));
    for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
    {
        const float x = xForHz (f, spec);
        g.setColour (grid);
        g.drawVerticalLine ((int) x, spec.getY() + 4.f, spec.getBottom() - 4.f);
        g.setColour (tick);
        g.drawText (f >= 1000.f ? juce::String (f / 1000.f, 0) + "k" : juce::String ((int) f), (int) x + 3, (int) spec.getBottom() - 13, 40, 12, juce::Justification::centredLeft);
    }
    for (float db : { -12.f, -24.f, -36.f, -48.f, -60.f, -72.f })
    {
        g.setColour (grid);
        g.drawHorizontalLine ((int) yForDb (db), spec.getX() + 4.f, spec.getRight() - 4.f);
        g.setColour (tick);
        g.drawText (juce::String ((int) db), (int) spec.getX() + 4, (int) yForDb (db) - 11, 30, 11, juce::Justification::centredLeft);
    }

    if (hasData)
    {
        const double binHz = snap.sampleRate / (double) MeterEngine::fftSize;
        auto buildPath = [&] (const std::array<float, MeterEngine::numBins>& data, bool closed)
        {
            juce::Path path;
            bool started = false;
            for (int k = 1; k < MeterEngine::numBins; ++k)
            {
                const float f = (float) (k * binHz);
                if (f < 30.f || f > 20000.f) continue;
                const float x = xForHz (f, spec), y = yForDb (data[(size_t) k]);
                if (! started) { path.startNewSubPath (x, closed ? spec.getBottom() : y); if (closed) path.lineTo (x, y); started = true; }
                else path.lineTo (x, y);
            }
            if (closed && started) { path.lineTo (spec.getRight(), spec.getBottom()); path.closeSubPath(); }
            return path;
        };
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (spec.reduced (1.f).toNearestInt());
        g.setColour (inFill);
        g.fillPath (buildPath (inSmooth, true));
        g.setColour (outLine);
        g.strokePath (buildPath (outSmooth, false), juce::PathStrokeType (1.6f));
    }
    else
    {
        g.setColour (tick);
        g.setFont (font (12.f));
        g.drawText ("Play audio to see the spectrum", spec, juce::Justification::centred);
    }

    // ---- stereo imager: width per band
    auto imHead = imager.removeFromTop (14);
    drawSectionLabel (g, "Stereo width per band", imHead.removeFromLeft (170));
    drawText (g, "corr " + juce::String (snap.overallCorr, 2), imHead, juce::Justification::centredRight, t.dim, fontLabel (10.f));
    imager.removeFromTop (2);
    const int rowH = imager.getHeight() / MeterEngine::numBands;
    for (int b = MeterEngine::numBands - 1; b >= 0; --b)
    {
        auto row = imager.removeFromTop (rowH);
        auto label = row.removeFromLeft (52);
        g.setColour (t.dim);
        g.setFont (font (9.5f));
        const float lo = MeterEngine::bandLowHz (b), hi = MeterEngine::bandHighHz (b);
        auto fmt = [] (float f) { return f >= 1000.f ? juce::String (f / 1000.f, 0) + "k" : juce::String ((int) f); };
        g.drawText (fmt (lo) + "-" + fmt (hi), label, juce::Justification::centredLeft);
        auto track = row.reduced (0, juce::jmax (2, rowH / 4)).toFloat();
        g.setColour (screen);
        g.fillRoundedRectangle (track, 3.f);
        if (! lcd) { g.setColour (t.border); g.drawRoundedRectangle (track.reduced (0.5f), 3.f, 1.f); }
        g.setColour (lcd ? juce::Colours::white.withAlpha (0.2f) : t.dim.withAlpha (0.5f));
        g.drawVerticalLine ((int) track.getCentreX(), track.getY(), track.getBottom());
        const float extent = juce::jlimit (0.f, 1.f, widthSmooth[(size_t) b] * 2.f);   // 0 = mono, 1 = fully wide
        const float half = extent * track.getWidth() * 0.5f;
        const bool outOfPhase = corrSmooth[(size_t) b] < -0.1f;
        g.setColour (outOfPhase ? t.danger : outLine.withAlpha (0.9f));
        g.fillRoundedRectangle (track.getCentreX() - half, track.getY(), juce::jmax (2.f, half * 2.f), track.getHeight(), 3.f);
    }
}

} // namespace vocalyst::ui
