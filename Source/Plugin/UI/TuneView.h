#pragma once
#include "VocalystLookAndFeel.h"
#include "../TuneHost.h"
#include "../../Core/Scales.h"

namespace vocalyst::ui
{

// Clickable one-octave keyboard: each key toggles whether Tune may snap to that pitch class.
class NoteKey : public juce::Button
{
public:
    NoteKey (int pitchClass, bool black) : juce::Button (scales::keyNames()[pitchClass]), pc (pitchClass), isBlack (black) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    bool black() const { return isBlack; }
private:
    int pc; bool isBlack;
};

// Tuner display: big note readout with a cents meter, note lanes, and the sung vs corrected pitch curves.
class PitchGraph : public juce::Component, private juce::Timer
{
public:
    explicit PitchGraph (TuneHost& h) : host (h) {}
    void paint (juce::Graphics&) override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (30); else stopTimer(); }
private:
    void timerCallback() override { repaint(); }
    TuneHost& host;
    float centre = 60.f, needle = 0.f;
};

// The Tune page: key, scale, note selection, retune controls and the tuner display.
// Used as the TUNE tab of Vocalyst and as the whole of Vocalyst Tune.
class TuneView : public juce::Component, private juce::Timer
{
public:
    explicit TuneView (TuneHost&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
private:
    void timerCallback() override { refresh(); }
    void refresh();
    void applyQuick (float speed, float humanize, float flex);
    void setEngine (int index);

    TuneHost& host;
    juce::Label title, keyLabel, scaleLabel, rangeLabel, hint, notInChain;
    juce::ComboBox keyBox, scaleBox, rangeBox;
    std::unique_ptr<juce::ComboBoxParameterAttachment> keyAtt, scaleAtt, rangeAtt;
    std::vector<std::unique_ptr<NoteKey>> keys;
    std::vector<std::unique_ptr<juce::ButtonParameterAttachment>> keyAtts;
    PillButton midiBtn { "FOLLOW MIDI NOTES" };
    std::unique_ptr<juce::ButtonParameterAttachment> midiAtt;
    juce::TextButton naturalBtn { "NATURAL" }, tightBtn { "TIGHT" }, hardBtn { "HARD" }, addBtn { "ADD TUNE TO CHAIN" };
    PillButton engineModern { "MODERN" }, engineClassic { "CLASSIC" };
    juce::Rectangle<int> engineTrack;
    juce::ToggleButton power;
    std::unique_ptr<juce::ButtonParameterAttachment> powerAtt;
    std::vector<std::unique_ptr<Knob>> knobs;
    PitchGraph graph;
    bool available = true;
    int shownEngine = -1;

    static constexpr int leftW = 316, rightW = 348;
};

} // namespace vocalyst::ui
