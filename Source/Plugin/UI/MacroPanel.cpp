#include "MacroPanel.h"

namespace vocalyst::ui
{

MacroPanel::MacroPanel (VocalystProcessor& p) : processor (p)
{
    struct M { const char* id; const char* name; const char* caption; ModuleCategory cat; };
    const M macros[] = {
        { ids::macroTune,  "Tune",  "Pitch correction strength and speed",        ModuleCategory::Clean },
        { ids::macroClean, "Clean", "Gate, de-esser and compression intensity",    ModuleCategory::Dynamics },
        { ids::macroTone,  "Tone",  "Dark  <->  bright tilt",                      ModuleCategory::Tone },
        { ids::macroDrive, "Drive", "Saturation, distortion and exciter",          ModuleCategory::Color },
        { ids::macroWidth, "Width", "Doubler, widener and chorus",                  ModuleCategory::Modulation },
        { ids::macroSpace, "Space", "Reverb, delay and slap amount",               ModuleCategory::Space },
    };
    for (auto& m : macros)
    {
        const auto cat = m.cat;
        auto k = std::make_unique<Knob> (m.name, processor.apvts.getParameter (m.id), [cat] { return categoryAccent (cat); });
        k->setLargeTitle (true);
        addAndMakeVisible (*k);
        knobs.push_back (std::move (k));
        captions.push_back (m.caption);
    }
    heading.setText ("SIMPLE MODE", juce::dontSendNotification);
    addAndMakeVisible (heading);
    sub.setText ("Six macros shape the loaded preset. 50 % = exactly as the preset was designed. Switch to ADVANCED for the full chain.", juce::dontSendNotification);
    sub.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (sub);
    lookAndFeelChanged();
    processor.addVocalystListener (this);
}

MacroPanel::~MacroPanel() { processor.removeVocalystListener (this); }

void MacroPanel::lookAndFeelChanged()
{
    auto& t = theme();
    heading.setFont (fontLabel (10.5f));
    heading.setColour (juce::Label::textColourId, t.dim);
    sub.setFont (font (12.f));
    sub.setColour (juce::Label::textColourId, t.dim);
    repaint();
}

void MacroPanel::paint (juce::Graphics& g)
{
    auto& t = theme();
    // the MIX page draws the card behind this panel

    // captions under knobs
    g.setFont (font (11.f));
    g.setColour (t.dim);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto b = knobs[i]->getBounds();
        g.drawFittedText (captions[i], b.getX(), b.getBottom() + 2, b.getWidth(), 30, juce::Justification::centredTop, 2);
    }

    // chain overview chips
    auto order = processor.getChainOrder();
    auto area = getLocalBounds().reduced (16, 10).removeFromBottom (52);
    drawSectionLabel (g, "Active chain", area.removeFromTop (14));
    area.removeFromTop (4);
    int x = area.getX();
    for (auto id : order)
    {
        auto& spec = moduleSpec (id);
        const bool on = processor.apvts.getRawParameterValue (enableId (id))->load() > 0.5f;
        const auto cat = categoryAccent (spec.category);
        const int w = (int) juce::GlyphArrangement::getStringWidth (font (11.f, true), spec.name) + 22;
        if (x + w > area.getRight()) break;
        auto chip = juce::Rectangle<int> (x, area.getY(), w, 22);
        g.setColour (on ? cat.withAlpha (t.metal ? 0.22f : 0.16f) : t.surface2);
        g.fillRoundedRectangle (chip.toFloat(), 11.f);
        g.setColour (on ? cat : t.border);
        g.drawRoundedRectangle (chip.toFloat().reduced (0.5f), 11.f, 1.f);
        g.setColour (on ? t.text : t.dim);
        g.setFont (font (11.f, true));
        g.drawText (spec.name, chip, juce::Justification::centred);
        x += w + 6;
    }
}

void MacroPanel::resized()
{
    auto r = getLocalBounds().reduced (16, 10);
    heading.setBounds (r.removeFromTop (16).withTrimmedLeft (12));
    r.removeFromBottom (56);
    sub.setBounds (r.removeFromBottom (20));
    r.removeFromBottom (30); // captions
    auto knobArea = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 900), juce::jmin (r.getHeight(), 170));
    const int w = knobArea.getWidth() / (int) knobs.size();
    for (auto& k : knobs)
        k->setBounds (knobArea.removeFromLeft (w).reduced (8, 0));
}

} // namespace vocalyst::ui
