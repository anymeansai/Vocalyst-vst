#include "TuneView.h"

namespace vocalyst::ui
{

void NoteKey::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto& t = theme();
    auto r = getLocalBounds().toFloat().reduced (1.f);
    const bool on = getToggleState();
    const float rad = 4.f;
    juce::Path shape; shape.addRoundedRectangle (r, rad);
    // the key itself always looks like a key; the allowed state is a lit indicator near the bottom
    if (isBlack)
    {
        if (! t.metal) juce::DropShadow (juce::Colours::black.withAlpha (t.light ? 0.3f : 0.6f), 6, { 0, 3 }).drawForPath (g, shape);
        else           juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 5, { 0, 3 }).drawForPath (g, shape);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3d44), 0.f, r.getY(), juce::Colour (0xff121316), 0.f, r.getBottom(), false));
        g.fillPath (shape);
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.fillRect (r.getX() + 2.f, r.getY() + 1.f, r.getWidth() - 4.f, 1.f);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.strokePath (shape, juce::PathStrokeType (1.f));
    }
    else
    {
        if (! t.metal && t.light) juce::DropShadow (juce::Colour (0x18121214), 4, { 0, 2 }).drawForPath (g, shape);
        const juce::Colour top = t.metal ? juce::Colours::white : (t.light ? juce::Colours::white : juce::Colour (0xffe2e2e8));
        const juce::Colour bot = t.metal ? juce::Colour (0xffdfe2e6) : (t.light ? juce::Colour (0xfff1f1f5) : juce::Colour (0xffc4c4cc));
        g.setGradientFill (juce::ColourGradient (top, 0.f, r.getY(), bot, 0.f, r.getBottom(), false));
        g.fillPath (shape);
        g.setColour (t.metal ? juce::Colours::black.withAlpha (0.45f) : (t.light ? juce::Colour (0xffd8d8e0) : juce::Colour (0xff0f1012)));
        g.strokePath (shape, juce::PathStrokeType (1.f));
    }
    if (highlighted || down) { g.setColour ((isBlack ? juce::Colours::white : juce::Colours::black).withAlpha (down ? 0.12f : 0.06f)); g.fillPath (shape); }
    // indicator
    const float d = isBlack ? 5.f : 7.f;
    juce::Rectangle<float> lamp (r.getCentreX() - d * 0.5f, r.getBottom() - d - (isBlack ? 7.f : 9.f), d, d);
    const juce::Colour lit = t.metal ? t.on : t.accent2;
    if (on)
    {
        g.setColour (lit.withAlpha (0.25f)); g.fillEllipse (lamp.expanded (4.f));
        g.setGradientFill (juce::ColourGradient (lit.brighter (0.6f), lamp.getX(), lamp.getY(), lit.darker (0.1f), lamp.getRight(), lamp.getBottom(), false));
    }
    else
        g.setColour ((isBlack ? juce::Colours::white : juce::Colours::black).withAlpha (0.18f));
    g.fillEllipse (lamp);
    // name
    g.setColour (isBlack ? juce::Colours::white.withAlpha (on ? 0.95f : 0.55f) : (on ? (t.light || t.metal ? juce::Colour (0xff121214) : juce::Colour (0xff1e1f25)) : juce::Colour (0xff8a8a94)));
    g.setFont (font (isBlack ? 10.f : 12.f, true));
    g.drawText (getName(), r.withTrimmedTop (r.getHeight() * 0.38f).withTrimmedBottom (r.getHeight() * 0.3f), juce::Justification::centred);
}

void PitchGraph::paint (juce::Graphics& g)
{
    auto& t = theme();
    const bool lcd = t.metal;
    auto area = getLocalBounds().toFloat().reduced (10.f);   // the page draws the card around this
    if (lcd) drawLcdBox (g, area);
    else
    {
        g.setColour (t.bg);
        g.fillRoundedRectangle (area, 10.f);
        g.setColour (t.border);
        g.drawRoundedRectangle (area.reduced (0.5f), 10.f, 1.f);
    }
    const juce::Colour ink      = lcd ? lcdTextColour() : t.text;
    const juce::Colour inkDim   = lcd ? juce::Colours::white.withAlpha (0.45f) : t.dim;
    const juce::Colour laneOn   = lcd ? juce::Colours::white.withAlpha (0.055f) : t.text.withAlpha (t.light ? 0.045f : 0.05f);
    const juce::Colour lineOn   = lcd ? juce::Colours::white.withAlpha (0.16f) : t.dim.withAlpha (0.35f);
    const juce::Colour lineOff  = lcd ? juce::Colours::white.withAlpha (0.06f) : t.border;
    const juce::Colour inCol    = lcd ? juce::Colours::white.withAlpha (0.5f) : t.dim.withAlpha (0.85f);
    const juce::Colour outCol   = lcd ? lcdTextColour() : t.accent2;

    auto& trace = host.tunePitchTrace();
    const int head = trace.head.load();
    const int n = PitchTrace::size;
    const int mask = host.tuneNoteMask() == 0 ? 0xFFF : host.tuneNoteMask();
    const float inNow = trace.inNow.load(), outNow = trace.outNow.load();
    const bool voiced = inNow > 0.f;
    const int target = voiced ? scales::nearestNoteInMask (inNow, mask) : -1;
    auto noteName = [] (int m) { return scales::keyNames()[(m % 12 + 12) % 12] + juce::String (m / 12 - 1); };

    // ---- readout strip: sung note, cents meter, corrected note
    auto strip = area.removeFromTop (52.f).reduced (14.f, 8.f);
    {
        auto left = strip.removeFromLeft (120.f);
        g.setColour (voiced ? ink : inkDim);
        g.setFont (fontBold (26.f));
        g.drawText (voiced ? noteName (target) : juce::String ("--"), left.removeFromLeft (62.f).toNearestInt(), juce::Justification::centredLeft);
        const float cents = voiced ? (inNow - (float) target) * 100.f : 0.f;
        needle += 0.35f * (cents - needle);
        g.setFont (font (12.f, true));
        g.setColour (inkDim);
        g.drawText (voiced ? (cents >= 0.f ? "+" : "") + juce::String ((int) std::lround (cents)) + " ct" : juce::String ("no pitch"),
                    left.toNearestInt(), juce::Justification::centredLeft);

        auto right = strip.removeFromRight (130.f);
        g.setFont (fontLabel (10.f));
        g.setColour (inkDim);
        g.drawText ("OUT", right.removeFromLeft (30.f).toNearestInt(), juce::Justification::centredLeft);
        g.setFont (fontBold (17.f));
        g.setColour (voiced ? outCol : inkDim);
        g.drawText (voiced && outNow > 0.f ? noteName ((int) std::lround (outNow)) : juce::String ("--"), right.removeFromLeft (44.f).toNearestInt(), juce::Justification::centredLeft);
        g.setFont (font (11.f));
        g.setColour (inkDim);
        g.drawText (voiced ? juce::String (trace.inHz.load(), 1) + " Hz" : juce::String(), right.toNearestInt(), juce::Justification::centredRight);

        // cents meter: -50 .. +50 around the note being corrected to
        auto bar = strip.reduced (10.f, 0.f).withSizeKeepingCentre (strip.getWidth() - 20.f, 6.f);
        g.setColour (lcd ? juce::Colours::white.withAlpha (0.12f) : t.track);
        g.fillRoundedRectangle (bar, 3.f);
        g.setColour (inkDim);
        for (int k = -2; k <= 2; ++k)
        {
            const float x = bar.getCentreX() + (float) k * bar.getWidth() * 0.25f;
            g.fillRect (x - 0.5f, bar.getY() - (k == 0 ? 6.f : 3.f), 1.f, bar.getHeight() + (k == 0 ? 12.f : 6.f));
        }
        if (voiced)
        {
            const float c = juce::jlimit (-50.f, 50.f, needle);
            const float x = bar.getCentreX() + c / 50.f * bar.getWidth() * 0.5f;
            const float a = std::abs (needle);
            const juce::Colour col = a <= 10.f ? t.ok : (a <= 30.f ? t.meterMid : t.danger);
            g.setColour (col.withAlpha (0.3f)); g.fillEllipse (x - 9.f, bar.getCentreY() - 9.f, 18.f, 18.f);
            g.setColour (col);                  g.fillEllipse (x - 5.5f, bar.getCentreY() - 5.5f, 11.f, 11.f);
            // where the corrected pitch lands
            const float oc = juce::jlimit (-50.f, 50.f, (outNow - std::round (outNow)) * 100.f);
            const float ox = bar.getCentreX() + oc / 50.f * bar.getWidth() * 0.5f;
            juce::Path tri; tri.addTriangle (ox - 5.f, bar.getBottom() + 11.f, ox + 5.f, bar.getBottom() + 11.f, ox, bar.getBottom() + 3.f);
            g.setColour (outCol); g.fillPath (tri);
        }
    }

    // ---- note lanes
    float sum = 0.f; int cnt = 0;
    for (int i = 0; i < 120; ++i)
    {
        const float v = trace.inMidi[(size_t) ((head - 1 - i + n) % n)].load();
        if (v > 0.f) { sum += v; ++cnt; }
    }
    if (cnt > 0) centre += 0.1f * (sum / (float) cnt - centre);
    const float span = 14.f;   // semitones shown top to bottom
    const float lane = (area.getHeight() - 20.f) / span;
    auto yFor = [&] (float midi) { return area.getBottom() - 10.f - ((midi - (centre - span * 0.5f)) / span) * (area.getHeight() - 20.f); };
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (area.reduced (1.f).toNearestInt());
        g.setFont (font (10.f, true));
        for (int m = (int) std::floor (centre - span * 0.5f) - 1; m <= (int) std::ceil (centre + span * 0.5f) + 1; ++m)
        {
            const bool allowed = (mask >> ((m % 12 + 12) % 12)) & 1;
            const float y = yFor ((float) m);
            juce::Rectangle<float> band (area.getX() + 6.f, y - lane * 0.5f + 1.f, area.getWidth() - 52.f, lane - 2.f);
            if (m == target)      { g.setColour (outCol.withAlpha (lcd ? 0.20f : 0.16f)); g.fillRoundedRectangle (band, 3.f); }
            else if (allowed)     { g.setColour (laneOn); g.fillRoundedRectangle (band, 3.f); }
            g.setColour (allowed ? lineOn : lineOff);
            g.fillRect (band.getX(), y - 0.5f, band.getWidth(), 1.f);
            g.setColour (m == target ? outCol : (allowed ? ink.withAlpha (0.8f) : inkDim.withAlpha (0.5f)));
            g.drawText (noteName (m), (int) area.getRight() - 40, (int) y - 7, 36, 14, juce::Justification::centredLeft);
        }

        // traces: oldest on the left
        const float w = area.getWidth() - 56.f;
        juce::Path inPath, outPath;
        bool inOpen = false, outOpen = false;
        for (int i = 0; i < n; ++i)
        {
            const int idx = (head + i) % n;
            const float x = area.getX() + 6.f + (float) i / (float) (n - 1) * w;
            const float vi = trace.inMidi[(size_t) idx].load(), vo = trace.outMidi[(size_t) idx].load();
            if (vi > 0.f) { if (inOpen) inPath.lineTo (x, yFor (vi)); else { inPath.startNewSubPath (x, yFor (vi)); inOpen = true; } } else inOpen = false;
            if (vo > 0.f) { if (outOpen) outPath.lineTo (x, yFor (vo)); else { outPath.startNewSubPath (x, yFor (vo)); outOpen = true; } } else outOpen = false;
        }
        g.setColour (inCol);
        g.strokePath (inPath, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (outCol.withAlpha (0.25f));
        g.strokePath (outPath, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (outCol);
        g.strokePath (outPath, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

//==============================================================================
TuneView::TuneView (TuneHost& h) : host (h), graph (h)
{
    auto& state = host.tuneState();
    title.setText ("TUNE", juce::dontSendNotification);
    addAndMakeVisible (title);
    hint.setText ("Pick the song key (or pull it from Vocalyst Auto Key), click keys to allow or forbid notes, then set how hard it corrects.", juce::dontSendNotification);
    addAndMakeVisible (hint);

    for (auto* l : { &keyLabel, &scaleLabel, &rangeLabel }) addAndMakeVisible (l);
    keyLabel.setText ("KEY", juce::dontSendNotification);
    scaleLabel.setText ("SCALE", juce::dontSendNotification);
    rangeLabel.setText ("VOICE RANGE", juce::dontSendNotification);

    for (int i = 0; i < 12; ++i) keyBox.addItem (scales::keyNames()[i], i + 1);
    for (int i = 0; i < scales::scaleNames().size(); ++i) scaleBox.addItem (scales::scaleNames()[i], i + 1);
    juce::StringArray ranges; ranges.addTokens ("Auto,Soprano,Alto / Tenor,Low Male,Bass", ",", "");
    for (int i = 0; i < ranges.size(); ++i) rangeBox.addItem (ranges[i], i + 1);
    addAndMakeVisible (keyBox); addAndMakeVisible (scaleBox); addAndMakeVisible (rangeBox);
    if (auto* kp = state.getParameter (ids::key))   keyAtt   = std::make_unique<juce::ComboBoxParameterAttachment> (*kp, keyBox);
    if (auto* sp = state.getParameter (ids::scale)) scaleAtt = std::make_unique<juce::ComboBoxParameterAttachment> (*sp, scaleBox);
    if (auto* rp = state.getParameter (paramId (ModuleId::Tune, "range"))) rangeAtt = std::make_unique<juce::ComboBoxParameterAttachment> (*rp, rangeBox);

    static const bool blackKeys[12] = { false, true, false, true, false, false, true, false, true, false, true, false };
    for (int i = 0; i < 12; ++i)
    {
        auto k = std::make_unique<NoteKey> (i, blackKeys[i]);
        addAndMakeVisible (*k);
        if (auto* np = state.getParameter (ids::note (i)))
            keyAtts.push_back (std::make_unique<juce::ButtonParameterAttachment> (*np, *k));
        keys.push_back (std::move (k));
    }
    for (auto& k : keys) if (k->black()) k->toFront (false);

    midiBtn.setClickingTogglesState (true);
    midiBtn.setTooltip ("Held MIDI notes become the only notes Tune may snap to");
    addAndMakeVisible (midiBtn);
    if (auto* mp = state.getParameter (paramId (ModuleId::Tune, "midi")))
        midiAtt = std::make_unique<juce::ButtonParameterAttachment> (*mp, midiBtn);

    for (auto* b : { &naturalBtn, &tightBtn, &hardBtn }) addAndMakeVisible (b);
    naturalBtn.setTooltip ("Slow retune that keeps vibrato and slides");
    tightBtn.setTooltip ("Modern pop / R&B: quick but still human");
    hardBtn.setTooltip ("Instant snap: the classic hard-tuned effect");
    naturalBtn.onClick = [this] { applyQuick (120.f, 40.f, 20.f); };
    tightBtn.onClick   = [this] { applyQuick (20.f, 0.f, 0.f); };
    hardBtn.onClick    = [this] { applyQuick (0.f, 0.f, 0.f); };

    for (auto* b : { &engineModern, &engineClassic }) { b->getProperties().set ("segment", true); addAndMakeVisible (b); }
    engineModern.setTooltip ("Modern: the voice's formants stay put while the pitch moves, so corrections and transposes sound natural");
    engineClassic.setTooltip ("Classic: formants move with the pitch, the vintage hard-tune character");
    engineModern.onClick  = [this] { setEngine (0); };
    engineClassic.onClick = [this] { setEngine (1); };

    addBtn.getProperties().set ("primary", true);
    addBtn.onClick = [this] { host.makeTuneAvailable(); refresh(); };
    addChildComponent (addBtn);
    notInChain.setText ("Tune is not in the signal chain yet.", juce::dontSendNotification);
    addChildComponent (notInChain);

    power.setClickingTogglesState (true);
    power.setTooltip ("Pitch correction on / off");
    addAndMakeVisible (power);
    if (auto* pp = state.getParameter (enableId (ModuleId::Tune)))
        powerAtt = std::make_unique<juce::ButtonParameterAttachment> (*pp, power);

    struct K { const char* key; const char* tip; };
    for (auto k : { K { "amount", "How far each note is pulled toward the target" },
                    K { "speed", "How fast a note is pulled in. 0 ms is the hard-tune effect" },
                    K { "humanize", "Slower correction on held notes so long vowels stay natural" },
                    K { "flex", "Notes further than this from the scale are left alone for expression" },
                    K { "vibrato", "Scale the singer's own vibrato: 0 % flattens it, 200 % doubles it" },
                    K { "transpose", "Shift the whole part in semitones" },
                    K { "formant", "Modern engine only. Move the vocal tract: up is smaller and brighter, down is larger and darker" },
                    K { "detune", "Tuning reference in cents, for songs that are not at A = 440 Hz" },
                    K { "tracking", "Higher is choosier about what counts as a pitched note; lower follows breathy or noisy voices" } })
    {
        auto* spec = findParam (ModuleId::Tune, k.key);
        auto knob = std::make_unique<Knob> (spec != nullptr ? spec->name : k.key, state.getParameter (paramId (ModuleId::Tune, k.key)),
                                            [] { return categoryAccent (ModuleCategory::Clean); });
        knob->slider.setTooltip (k.tip);
        addAndMakeVisible (*knob);
        knobs.push_back (std::move (knob));
    }
    addAndMakeVisible (graph);
    lookAndFeelChanged();
    refresh();
    startTimerHz (5);
}

void TuneView::lookAndFeelChanged()
{
    auto& t = theme();
    title.setFont (fontLabel (12.f));
    title.setColour (juce::Label::textColourId, t.dim);
    hint.setFont (font (13.f));
    hint.setColour (juce::Label::textColourId, t.dim);
    for (auto* l : { &keyLabel, &scaleLabel, &rangeLabel })
    {
        l->setFont (fontLabel (12.f));
        l->setColour (juce::Label::textColourId, t.dim);
    }
    notInChain.setFont (font (12.5f, true));
    notInChain.setColour (juce::Label::textColourId, t.danger);
    repaint();
}

void TuneView::applyQuick (float speed, float humanize, float flex)
{
    auto set = [this] (const char* key, float v) { if (auto* p = host.tuneState().getParameter (paramId (ModuleId::Tune, key))) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    set ("speed", speed); set ("humanize", humanize); set ("flex", flex); set ("amount", 100.f);
}

void TuneView::setEngine (int index)
{
    if (auto* p = host.tuneState().getParameter (paramId (ModuleId::Tune, "engine")))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
    refresh();
}

void TuneView::refresh()
{
    const bool nowAvailable = host.tuneAvailable();
    int engine = 0;
    if (auto* raw = host.tuneState().getRawParameterValue (paramId (ModuleId::Tune, "engine"))) engine = (int) std::round (raw->load());
    if (engine != shownEngine)
    {
        shownEngine = engine;
        engineModern.setActive (engine == 0);
        engineClassic.setActive (engine == 1);
        if (knobs.size() > 6) knobs[6]->setEnabled (engine == 0);   // Formant only exists in the Modern engine
    }
    if (nowAvailable != available || addBtn.isVisible() == nowAvailable)
    {
        available = nowAvailable;
        addBtn.setVisible (! available);
        notInChain.setVisible (! available);
        resized();
        repaint();
    }
}

void TuneView::paint (juce::Graphics& g)
{
    auto& t = theme();
    auto r = getLocalBounds().reduced (14, 10);
    r.removeFromTop (44);
    auto left = r.removeFromLeft (leftW);
    drawPanel (g, left.toFloat(), true);
    r.removeFromLeft (10);
    auto right = r.removeFromRight (rightW);
    drawPanel (g, right.toFloat(), true);
    r.removeFromRight (10);
    drawSectionLabel (g, "Tuner  -  sung (grey) and corrected", r.removeFromTop (18));
    drawPanel (g, r.toFloat());

    drawSectionLabel (g, "Notes  -  click to allow or forbid", left.reduced (24, 14).withTrimmedTop (106).removeFromTop (14));
    g.setColour (t.dim);
    g.setFont (font (11.f));
    auto legend = left.reduced (24, 14).withTrimmedTop (290);
    g.drawFittedText ("NATURAL keeps vibrato and slides.  TIGHT is modern pop.  HARD is the instant-snap effect.\n\n"
                      "MODERN keeps the voice's formants in place, so even large shifts sound like the same singer. CLASSIC moves them with the pitch for the vintage sound.\n\n"
                      "LIVE in the footer removes all latency for tracking.",
                      legend, juce::Justification::topLeft, 12);
    drawSectionLabel (g, "Correction", right.reduced (24, 14).removeFromTop (14));
    if (! engineTrack.isEmpty()) drawSegmentTrack (g, engineTrack.toFloat());
}

void TuneView::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    auto head = r.removeFromTop (44);
    title.setBounds (head.removeFromTop (16));
    hint.setBounds (head.removeFromTop (18));

    auto left = r.removeFromLeft (leftW).reduced (24, 14);
    auto row = left.removeFromTop (18);
    keyLabel.setBounds (row.removeFromLeft (86)); row.removeFromLeft (8); scaleLabel.setBounds (row);
    row = left.removeFromTop (30);
    keyBox.setBounds (row.removeFromLeft (86)); row.removeFromLeft (8); scaleBox.setBounds (row);
    left.removeFromTop (8);
    row = left.removeFromTop (18);
    rangeLabel.setBounds (row);
    row = left.removeFromTop (30);
    rangeBox.setBounds (row.removeFromLeft (118)); row.removeFromLeft (8); midiBtn.setBounds (row.reduced (0, 1));
    left.removeFromTop (20);
    auto kb = left.removeFromTop (110);
    static const int whites[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int blacks[5] = { 1, 3, 6, 8, 10 };
    const int ww = kb.getWidth() / 7;
    for (int i = 0; i < 7; ++i) keys[(size_t) whites[i]]->setBounds (kb.getX() + i * ww, kb.getY(), ww, kb.getHeight());
    const int bw = (int) ((float) ww * 0.62f);
    static const float blackPos[5] = { 1.f, 2.f, 4.f, 5.f, 6.f };
    for (int i = 0; i < 5; ++i) keys[(size_t) blacks[i]]->setBounds (kb.getX() + (int) (blackPos[i] * (float) ww) - bw / 2, kb.getY(), bw, (int) ((float) kb.getHeight() * 0.6f));
    left.removeFromTop (12);
    row = left.removeFromTop (30);
    const int qw = (row.getWidth() - 12) / 3;
    naturalBtn.setBounds (row.removeFromLeft (qw)); row.removeFromLeft (6);
    tightBtn.setBounds (row.removeFromLeft (qw)); row.removeFromLeft (6);
    hardBtn.setBounds (row);

    r.removeFromLeft (10);
    auto right = r.removeFromRight (rightW).reduced (24, 14);
    right.removeFromTop (18);
    auto prow = right.removeFromTop (30);
    power.setBounds (prow.removeFromLeft (26).withSizeKeepingCentre (24, 24));
    prow.removeFromLeft (8);
    engineTrack = prow.removeFromRight (176);
    auto seg = engineTrack.reduced (3, 3);
    engineModern.setBounds (seg.removeFromLeft (seg.getWidth() / 2));
    engineClassic.setBounds (seg);
    notInChain.setBounds (prow);
    right.removeFromTop (6);
    if (! available)
    {
        notInChain.setBounds (right.removeFromTop (18));
        addBtn.setBounds (right.removeFromTop (30));
        right.removeFromTop (8);
    }
    const int cols = 3;
    const int rows = ((int) knobs.size() + cols - 1) / cols;
    const int kw = right.getWidth() / cols;
    const int kh = juce::jmin (124, right.getHeight() / juce::jmax (1, rows));
    for (size_t i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (right.getX() + (int) (i % (size_t) cols) * kw, right.getY() + (int) (i / (size_t) cols) * kh, kw, kh);

    r.removeFromRight (10);
    r.removeFromTop (18);
    graph.setBounds (r);
}

} // namespace vocalyst::ui
