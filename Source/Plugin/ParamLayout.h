#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Core/ModuleRegistry.h"

// Parameter construction shared by the Vocalyst and Vocalyst Tune processors.
namespace vocalyst::params
{
    using List = std::vector<std::unique_ptr<juce::RangedAudioParameter>>;

    juce::String formatValue (const ParamSpec& spec, float value);
    std::unique_ptr<juce::AudioParameterFloat> makeFloat (const juce::String& id, const juce::String& name,
                                                          float min, float max, float def, float skew, const char* unit, int step);
    void addModule (List&, const ModuleSpec&);      // "<module>_on" plus every parameter of the module
    void addKeyAndNotes (List&);                    // key, scale, note_0 .. note_11
}
