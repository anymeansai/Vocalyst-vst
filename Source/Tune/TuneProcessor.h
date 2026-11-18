#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Plugin/TuneHost.h"
#include "../Core/Scales.h"
#include "../Core/SharedKey.h"
#include "../Core/License.h"
#include "../DSP/DspUtil.h"

namespace vocalyst
{

// Vocalyst Tune: the pitch corrector on its own. Same engine, parameters and page as the
// Tune module inside Vocalyst.
class TuneProcessor final : public juce::AudioProcessor,
                            public TuneHost,
                            private juce::Timer,
                            private juce::AudioProcessorValueTreeState::Listener
{
public:
    TuneProcessor();
    ~TuneProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                  { return true; }
    const juce::String getName() const override      { return "Vocalyst Tune"; }
    bool acceptsMidi() const override                { return true; }    // optional: held notes become the allowed notes
    bool producesMidi() const override               { return false; }
    bool isMidiEffect() const override               { return false; }
    double getTailLengthSeconds() const override     { return 0.0; }
    int getNumPrograms() override                    { return 1; }
    int getCurrentProgram() override                 { return 0; }
    void setCurrentProgram (int) override            {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter (ids::bypass); }

    // TuneHost
    juce::AudioProcessorValueTreeState& tuneState() override { return apvts; }
    PitchTrace& tunePitchTrace() override            { return trace; }
    int  tuneNoteMask() const override               { return getNoteMask(); }
    bool tuneAvailable() const override              { return true; }
    void makeTuneAvailable() override                {}
    int  getKey() const override;
    int  getScale() const override;
    void setKey (int key, int scale) override;
    KeyDetector& inputKeyDetector() override         { return keyDetector; }
    bool applySharedKey() override;
    bool isAutoKeyLinked() const override            { return (bool) uiState.getProperty ("autoKeyLink", false); }
    void setAutoKeyLinked (bool b) override          { uiState.setProperty ("autoKeyLink", b, nullptr); }

    int  getNoteMask() const;
    void setNoteMask (int mask12);
    void setNotesFromScale();
    int  heldMidiMask() const                        { return heldMask.load(); }

    float inputLevel (int ch) const                  { return inPeak[(size_t) juce::jlimit (0, 1, ch)].load(); }
    float outputLevel (int ch) const                 { return outPeak[(size_t) juce::jlimit (0, 1, ch)].load(); }
    int   currentLatencySamples() const              { return desiredLatency.load(); }
    bool  isLiveMode() const                         { return pLive->load() > 0.5f; }
    juce::var getUiProperty (const juce::Identifier& id, const juce::var& def = {}) const { return uiState.getProperty (id, def); }
    void setUiProperty (const juce::Identifier& id, const juce::var& v) { uiState.setProperty (id, v, nullptr); }
    license::Manager& license()                      { return licenseManager; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override { maskDirty.store (true); }

    license::Manager& licenseManager = license::shared (license::PRODUCT_ID);   // Tune licensing TBD: for now the Vocalyst key unlocks it
    std::unique_ptr<Module> tune;
    bool wasActive = false;
    juce::AudioBuffer<float> work, dry;
    std::vector<float> mono;
    dsp::DryAligner dryAligner;
    juce::SmoothedValue<float> mixSm, outGainSm;
    PitchTrace trace;
    KeyDetector keyDetector;
    std::array<bool, 128> heldNotes {};
    std::atomic<int> heldMask { 0 }, desiredLatency { 0 };
    std::atomic<bool> maskDirty { false };
    std::array<std::atomic<float>, 2> inPeak { { 0.f, 0.f } }, outPeak { { 0.f, 0.f } };
    juce::ValueTree uiState { "ui" };
    juce::int64 lastSharedTime = 0;

    std::atomic<float>* pKey = nullptr; std::atomic<float>* pScale = nullptr; std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pLive = nullptr; std::atomic<float>* pMix = nullptr; std::atomic<float>* pOutGain = nullptr;
    std::atomic<float>* pTuneMidi = nullptr;
    std::array<std::atomic<float>*, 12> pNotes {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuneProcessor)
};

} // namespace vocalyst
