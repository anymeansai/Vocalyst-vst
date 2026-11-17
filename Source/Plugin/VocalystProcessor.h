#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Core/ModuleRegistry.h"
#include "../Core/Scales.h"
#include "../Core/KeyDetector.h"
#include "../Core/VocalAnalyzer.h"
#include "../Core/SharedKey.h"
#include "../Core/MeterEngine.h"
#include "../Core/License.h"
#include "../DSP/Module.h"
#include "../DSP/DspUtil.h"
#include "../Presets/Presets.h"
#include "TuneHost.h"
#include <array>
#include <atomic>
#include <vector>

namespace vocalyst
{

class VocalystProcessor final : public juce::AudioProcessor,
                            public TuneHost,
                            private juce::Timer,
                            private juce::AudioProcessorValueTreeState::Listener
{
public:
    VocalystProcessor();
    ~VocalystProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                  { return true; }
    const juce::String getName() const override      { return "Vocalyst"; }
    bool acceptsMidi() const override                { return true; }   // optional: held notes steer Tune
    bool producesMidi() const override               { return false; }
    bool isMidiEffect() const override               { return false; }
    double getTailLengthSeconds() const override     { return 4.0; }

    int getNumPrograms() override                    { return (int) presets::factory().size(); }
    int getCurrentProgram() override                 { return juce::jmax (0, currentFactoryIndex); }
    void setCurrentProgram (int index) override      { loadFactoryPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // Listeners (message thread)
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void chainChanged() {}
        virtual void presetChanged() {}
        virtual void keyChanged() {}
    };
    void addVocalystListener (Listener* l)    { listeners.add (l); }
    void removeVocalystListener (Listener* l) { listeners.remove (l); }

    //==========================================================================
    // Chain (message thread)
    std::vector<ModuleId> getChainOrder() const      { return uiOrder; }
    void setChainOrder (const std::vector<ModuleId>& order);
    void addModule (ModuleId id, int index = -1);
    void removeModule (ModuleId id);
    void moveModule (int fromIndex, int toIndex);
    bool isInChain (ModuleId id) const;
    static std::vector<ModuleId> defaultChain();

    //==========================================================================
    // Presets (message thread)
    void   loadPreset (const Preset& p);
    void   loadFactoryPreset (int index);
    void   applyModulePreset (ModuleId id, int presetIndex);   // one effect's named starting point
    void   nextPreset();
    void   prevPreset();
    Preset captureCurrentPreset (const juce::String& name, const juce::String& genre,
                                 const juce::String& description, const juce::String& author, bool adlib) const;
    juce::String getCurrentPresetName() const;
    int    getCurrentFactoryIndex() const            { return currentFactoryIndex; }

    //==========================================================================
    // UI state kept with the plugin state
    bool isSimpleMode() const;
    void setSimpleMode (bool simple);
    juce::ValueTree getUiState() const               { return uiState; }
    void setUiProperty (const juce::Identifier& id, const juce::var& v) { uiState.setProperty (id, v, nullptr); }
    juce::var getUiProperty (const juce::Identifier& id, const juce::var& def = {}) const { return uiState.getProperty (id, def); }

    //==========================================================================
    // Key
    int  getKey() const override;
    int  getScale() const override;
    void setKey (int key, int scale) override;
    KeyDetector& inputKeyDetector() override         { return keyDetector; }
    // TuneHost: the Tune page talks to the processor through this
    juce::AudioProcessorValueTreeState& tuneState() override { return apvts; }
    PitchTrace& tunePitchTrace() override            { return trace; }
    int  tuneNoteMask() const override               { return getNoteMask(); }
    bool tuneAvailable() const override              { return isInChain (ModuleId::Tune); }
    void makeTuneAvailable() override                { addModule (ModuleId::Tune, uiOrder.empty() ? -1 : 1); }
    int  getNoteMask() const;                         // absolute pitch classes Tune snaps to
    void setNoteMask (int mask12);                    // custom note selection (message thread)
    void setNotesFromScale();                         // rebuild the mask from key + scale
    int  heldMidiMask() const                        { return heldMask.load(); }

    //==========================================================================
    // Meters / tuner feeds
    MeterEngine& meters()                            { return meterEngine; }
    PitchTrace&  pitchTrace()                        { return trace; }
    float matchGainDbNow() const                     { return matchGainDb.load(); }
    float dryLoudnessDb() const                      { return dryDb.load(); }
    float wetLoudnessDb() const                      { return wetDb.load(); }
    bool  isBypassed() const                         { return pBypass != nullptr && pBypass->load() > 0.5f; }
    bool  isMatchOn() const                          { return pMatch != nullptr && pMatch->load() > 0.5f; }
    bool  isLiveMode() const                         { return pLive != nullptr && pLive->load() > 0.5f; }
    license::Manager& license()                      { return licenseManager; }   // not activated: audio passes through unprocessed
    bool applySharedKey() override;                   // pull from Vocalyst Auto Key
    bool isAutoKeyLinked() const override            { return (bool) uiState.getProperty ("autoKeyLink", false); }
    void setAutoKeyLinked (bool b) override          { uiState.setProperty ("autoKeyLink", b, nullptr); }
    sharedkey::Info lastSharedKey() const            { return lastShared; }

    //==========================================================================
    // Analyze
    VocalAnalyzer& analyzer()                        { return vocalAnalyzer; }
    void applySuggestions (const std::vector<VocalAnalyzer::Suggestion>& s);

    //==========================================================================
    // Meters / monitoring (any thread)
    float inputLevel (int ch) const                  { return inPeak[(size_t) juce::jlimit (0, 1, ch)].load(); }
    float outputLevel (int ch) const                 { return outPeak[(size_t) juce::jlimit (0, 1, ch)].load(); }
    float currentLatencySamples() const              { return (float) desiredLatency.load(); }
    // The host's bypass button drives our own bypass, which keeps the dry signal time-aligned.
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter (ids::bypass); }

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int kMaxChain = kNumModules;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void parameterChanged (const juce::String& id, float newValue) override;
    void publishOrder();           // uiOrder -> audio thread
    void chainToState();
    void stateToChain();
    void setParamValue (const juce::String& id, float displayValue);
    float getParamValue (const juce::String& id) const;

    std::array<std::unique_ptr<Module>, kNumModules> modules;
    std::array<bool, kNumModules> wasActive {};

    // chain order handoff
    std::vector<ModuleId> uiOrder;
    juce::SpinLock orderLock;
    std::array<int, kMaxChain> pendingOrder {};
    int pendingCount = 0;
    std::atomic<bool> orderDirty { false };
    std::array<int, kMaxChain> audioOrder {};
    int audioCount = 0;

    juce::AudioBuffer<float> work, dry;
    std::vector<float> monoScratch;
    dsp::Tilt tilt[2];
    juce::SmoothedValue<float> inGainSm, outGainSm, mixSm;
    double currentSampleRate = 44100.0;
    dsp::DryAligner dryAligner;

    license::Manager& licenseManager = license::shared (license::PRODUCT_ID);
    MeterEngine meterEngine;
    PitchTrace  trace;
    float dryPow = 0.f, wetPow = 0.f, matchGain = 1.f;
    std::atomic<float> matchGainDb { 0.f }, dryDb { -100.f }, wetDb { -100.f };
    std::array<bool, 128> heldNotes {};
    std::atomic<int> heldMask { 0 };
    std::atomic<bool> maskDirty { false };

    KeyDetector keyDetector;
    VocalAnalyzer vocalAnalyzer;
    sharedkey::Info lastShared;
    juce::int64 lastSharedTime = 0;

    std::array<std::atomic<float>, 2> inPeak { { 0.f, 0.f } }, outPeak { { 0.f, 0.f } };
    std::atomic<int> desiredLatency { 0 };

    juce::ValueTree uiState { "ui" };
    int currentFactoryIndex = -1;
    juce::ListenerList<Listener> listeners;

    std::atomic<float>* pInGain = nullptr; std::atomic<float>* pOutGain = nullptr; std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pKey = nullptr;    std::atomic<float>* pScale = nullptr;
    std::atomic<float>* pMTune = nullptr;  std::atomic<float>* pMClean = nullptr; std::atomic<float>* pMTone = nullptr;
    std::atomic<float>* pMSpace = nullptr; std::atomic<float>* pMWidth = nullptr; std::atomic<float>* pMDrive = nullptr;
    std::atomic<float>* pBypass = nullptr; std::atomic<float>* pMatch = nullptr; std::atomic<float>* pLive = nullptr; std::atomic<float>* pTuneMidi = nullptr;
    std::array<std::atomic<float>*, 12> pNotes {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalystProcessor)
};

} // namespace vocalyst
