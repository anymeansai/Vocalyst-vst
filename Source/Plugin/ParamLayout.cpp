#include "ParamLayout.h"
#include "../Core/Scales.h"

namespace vocalyst::params
{

juce::String formatValue (const ParamSpec& spec, float v)
{
    const juce::String unit (spec.unit);
    if (unit == "Hz")
        return v >= 1000.f ? juce::String (v / 1000.f, 2) + " kHz" : juce::String ((int) std::round (v)) + " Hz";
    if (unit == "ms")
        return v >= 1000.f ? juce::String (v / 1000.f, 2) + " s" : juce::String (v, v < 10.f ? 1 : 0) + " ms";
    if (unit == "dB")  return juce::String (v, 1) + " dB";
    if (unit == ":1")  return juce::String (v, 1) + ":1";
    if (unit == "%")   return juce::String ((int) std::round (v)) + " %";
    if (unit == "st")  return (v > 0 ? "+" : "") + juce::String ((int) std::round (v)) + " st";
    if (unit == "ct")  return juce::String ((int) std::round (v)) + " ct";
    if (unit == "bit") return juce::String ((int) std::round (v)) + " bit";
    if (unit.isEmpty() && spec.max - spec.min >= 50.f) return juce::String ((int) std::round (v));
    return juce::String (v, 2);
}

std::unique_ptr<juce::AudioParameterFloat> makeFloat (const juce::String& id, const juce::String& name,
                                                      float min, float max, float def, float skew, const char* unit, int step)
{
    juce::NormalisableRange<float> range (min, max, step > 0 ? (float) step : 0.f, skew);
    const ParamSpec spec { "", "", min, max, def, skew, unit, step, nullptr };
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def,
        juce::AudioParameterFloatAttributes().withLabel (unit)
            .withStringFromValueFunction ([spec] (float v, int) { return formatValue (spec, v); }));
}

void addModule (List& list, const ModuleSpec& m)
{
    using namespace juce;
    list.push_back (std::make_unique<AudioParameterBool> (ParameterID { enableId (m.id), 1 }, String (m.name) + " On", true));
    for (auto& p : m.params)
    {
        const String id = paramId (m.id, p.key);
        const String name = String (m.name) + " " + p.name;
        if (p.choices != nullptr)
        {
            StringArray choices;
            choices.addTokens (p.choices, ",", "");
            list.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, (int) p.def));
        }
        else
        {
            const ParamSpec spec = p;
            NormalisableRange<float> range (p.min, p.max, p.step > 0 ? (float) p.step : 0.f, p.skew);
            list.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, p.def,
                AudioParameterFloatAttributes().withLabel (p.unit)
                    .withStringFromValueFunction ([spec] (float v, int) { return formatValue (spec, v); })));
        }
    }
}

void addKeyAndNotes (List& list)
{
    using namespace juce;
    list.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ids::key, 1 },   "Key",   scales::keyNames(),   0));
    list.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ids::scale, 1 }, "Scale", scales::scaleNames(), scales::Chromatic));
    for (int i = 0; i < 12; ++i)
        list.push_back (std::make_unique<AudioParameterBool> (ParameterID { ids::note (i), 1 }, "Note " + scales::keyNames()[i], true));
}

} // namespace vocalyst::params
