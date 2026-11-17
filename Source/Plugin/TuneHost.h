#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/Module.h"
#include "../Core/KeyDetector.h"

namespace vocalyst
{

// What the Tune page and the Auto Key menu need from a processor. Implemented by Vocalyst (Tune is one
// module of the chain) and by Vocalyst Tune (the tuner on its own), so both share the same page and engine.
struct TuneHost
{
    virtual ~TuneHost() = default;
    virtual juce::AudioProcessorValueTreeState& tuneState() = 0;
    virtual PitchTrace& tunePitchTrace() = 0;
    virtual int  tuneNoteMask() const = 0;        // pitch classes Tune may snap to
    virtual bool tuneAvailable() const = 0;       // false: Tune is not in the signal chain yet
    virtual void makeTuneAvailable() = 0;

    virtual int  getKey() const = 0;
    virtual int  getScale() const = 0;
    virtual void setKey (int key, int scale) = 0;
    virtual KeyDetector& inputKeyDetector() = 0;
    virtual bool applySharedKey() = 0;            // pull the key from Vocalyst Auto Key
    virtual bool isAutoKeyLinked() const = 0;
    virtual void setAutoKeyLinked (bool) = 0;
};

} // namespace vocalyst
