#include "TuneProcessor.h"
#include "TuneEditor.h"
#include "../Plugin/ParamLayout.h"

namespace vocalyst
{

juce::AudioProcessorValueTreeState::ParameterLayout TuneProcessor::createLayout()
{
    using namespace juce;
    params::List list;
    params::addModule (list, moduleSpec (ModuleId::Tune));
    params::addKeyAndNotes (list);
    list.push_back (params::makeFloat (ids::mix,     "Dry/Wet", 0.f,   100.f, 100.f, 1.f, "%",  0));
    list.push_back (params::makeFloat (ids::outGain, "Output",  -24.f, 24.f,  0.f,   1.f, "dB", 0));
    list.push_back (std::make_unique<AudioParameterBool> (ParameterID { ids::bypass, 1 }, "Bypass", false));
    list.push_back (std::make_unique<AudioParameterBool> (ParameterID { ids::live, 1 },   "Live (zero latency)", false));
    return { list.begin(), list.end() };
}

TuneProcessor::TuneProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VocalystTuneParams", createLayout())
{
    tune = createModule (ModuleId::Tune);
    tune->attachParameters (apvts);
    pKey = apvts.getRawParameterValue (ids::key);
    pScale = apvts.getRawParameterValue (ids::scale);
    pBypass = apvts.getRawParameterValue (ids::bypass);
    pLive = apvts.getRawParameterValue (ids::live);
    pMix = apvts.getRawParameterValue (ids::mix);
    pOutGain = apvts.getRawParameterValue (ids::outGain);
    pTuneMidi = apvts.getRawParameterValue (paramId (ModuleId::Tune, "midi"));
    for (int i = 0; i < 12; ++i) pNotes[(size_t) i] = apvts.getRawParameterValue (ids::note (i));
    apvts.addParameterListener (ids::key, this);
    apvts.addParameterListener (ids::scale, this);
    apvts.state.addChild (uiState, -1, nullptr);
    startTimer (150);
}

TuneProcessor::~TuneProcessor()
{
    stopTimer();
    apvts.removeParameterListener (ids::key, this);
    apvts.removeParameterListener (ids::scale, this);
}

void TuneProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int block = juce::jmax (1, samplesPerBlock);
    work.setSize (2, block);
    dry.setSize (2, block);
    mono.assign ((size_t) block, 0.f);
    tune->prepare (sampleRate, block);
    wasActive = false;
    keyDetector.prepare (sampleRate);
    dryAligner.prepare (sampleRate);
    mixSm.reset (sampleRate, 0.02); outGainSm.reset (sampleRate, 0.02);
    mixSm.setCurrentAndTargetValue (pMix->load() * 0.01f);
    outGainSm.setCurrentAndTargetValue (dsp::dbToGain (pOutGain->load()));
}

bool TuneProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()) return false;
    if (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono()) return false;
    return true;
}

void TuneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels();
    const int outCh = getTotalNumOutputChannels();
    if (n == 0 || outCh == 0) return;
    if (work.getNumSamples() < n) { work.setSize (2, n, false, false, true); dry.setSize (2, n, false, false, true); mono.resize ((size_t) n); }

    // always work in stereo
    auto* wl = work.getWritePointer (0); auto* wr = work.getWritePointer (1);
    const float* inL = buffer.getReadPointer (0);
    const float* inR = inCh > 1 ? buffer.getReadPointer (1) : inL;
    float pkL = 0.f, pkR = 0.f;
    for (int i = 0; i < n; ++i)
    {
        wl[i] = inL[i]; wr[i] = inR[i];
        mono[(size_t) i] = 0.5f * (wl[i] + wr[i]);
        pkL = juce::jmax (pkL, std::abs (wl[i])); pkR = juce::jmax (pkR, std::abs (wr[i]));
    }
    inPeak[0].store (pkL); inPeak[1].store (pkR);
    dry.copyFrom (0, 0, work, 0, 0, n);
    dry.copyFrom (1, 0, work, 1, 0, n);

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())       heldNotes[(size_t) m.getNoteNumber()] = true;
        else if (m.isNoteOff()) heldNotes[(size_t) m.getNoteNumber()] = false;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) heldNotes.fill (false);
    }
    int hm = 0;
    for (int k = 0; k < 128; ++k) if (heldNotes[(size_t) k]) hm |= 1 << (k % 12);
    heldMask.store (hm);

    ProcessInfo info;
    info.trace = &trace;
    info.live = pLive->load() > 0.5f;
    info.key = (int) pKey->load();
    info.scale = (int) pScale->load();
    {
        int mask = 0;
        for (int i = 0; i < 12; ++i) if (pNotes[(size_t) i]->load() > 0.5f) mask |= 1 << i;
        if (pTuneMidi != nullptr && pTuneMidi->load() > 0.5f && hm != 0) mask = hm;
        info.noteMask = mask == 0 ? 0xFFF : mask;
    }
    bool playing = true;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            playing = pos->getIsPlaying();
    if (playing) keyDetector.push (mono.data(), n);

    const bool bypassed = pBypass->load() > 0.5f || ! licenseManager.unlocked();
    int latency = 0;
    bool active = false;
    if (tune->isEnabled())
    {
        tune->prepareBlock (info);
        latency = tune->latencySamples();           // reported even while bypassed
        if (! bypassed)
        {
            active = true;
            if (! wasActive) tune->reset();
            juce::AudioBuffer<float> chain (work.getArrayOfWritePointers(), 2, n);
            tune->process (chain, info);
        }
    }
    wasActive = active;
    desiredLatency.store (latency);

    dryAligner.process (dry.getWritePointer (0), dry.getWritePointer (1), n, latency);
    if (bypassed)
    {
        work.copyFrom (0, 0, dry, 0, 0, n);
        work.copyFrom (1, 0, dry, 1, 0, n);
    }

    mixSm.setTargetValue (pMix->load() * 0.01f);
    outGainSm.setTargetValue (dsp::dbToGain (pOutGain->load()));
    const auto* dl = dry.getReadPointer (0); const auto* dr = dry.getReadPointer (1);
    float opL = 0.f, opR = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSm.getNextValue();
        const float og = bypassed ? 1.f : outGainSm.getNextValue();
        float l = wl[i], r = wr[i];
        if (! bypassed) { l = dl[i] + (l - dl[i]) * mix; r = dr[i] + (r - dr[i]) * mix; }
        l *= og; r *= og;
        if (! std::isfinite (l)) l = 0.f;
        if (! std::isfinite (r)) r = 0.f;
        wl[i] = l; wr[i] = r;
        opL = juce::jmax (opL, std::abs (l)); opR = juce::jmax (opR, std::abs (r));
    }
    outPeak[0].store (opL); outPeak[1].store (opR);

    if (outCh == 1)
    {
        auto* o = buffer.getWritePointer (0);
        for (int i = 0; i < n; ++i) o[i] = 0.5f * (wl[i] + wr[i]);
    }
    else
    {
        buffer.copyFrom (0, 0, work, 0, 0, n);
        buffer.copyFrom (1, 0, work, 1, 0, n);
        for (int ch = 2; ch < outCh; ++ch) buffer.clear (ch, 0, n);
    }
}

void TuneProcessor::timerCallback()
{
    licenseManager.refreshIfChanged();   // activated or deactivated in the other Vocalyst plug-in or window
    const int want = desiredLatency.load();
    if (want != getLatencySamples()) setLatencySamples (want);
    if (maskDirty.exchange (false)) setNotesFromScale();
    if (isAutoKeyLinked())
    {
        auto f = sharedkey::file();
        const auto mod = f.getLastModificationTime().toMilliseconds();
        if (f.existsAsFile() && mod != lastSharedTime) { lastSharedTime = mod; applySharedKey(); }
    }
}

int TuneProcessor::getKey() const   { return (int) pKey->load(); }
int TuneProcessor::getScale() const { return (int) pScale->load(); }

void TuneProcessor::setKey (int key, int scale)
{
    if (auto* p = apvts.getParameter (ids::key))   p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, 11, key)));
    if (auto* p = apvts.getParameter (ids::scale)) p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, scales::kNumScales - 1, scale)));
    setNotesFromScale();
}

int TuneProcessor::getNoteMask() const
{
    int mask = 0;
    for (int i = 0; i < 12; ++i) if (pNotes[(size_t) i] != nullptr && pNotes[(size_t) i]->load() > 0.5f) mask |= 1 << i;
    return mask;
}

void TuneProcessor::setNoteMask (int mask12)
{
    for (int i = 0; i < 12; ++i)
        if (auto* p = apvts.getParameter (ids::note (i)))
            p->setValueNotifyingHost (((mask12 >> i) & 1) ? 1.f : 0.f);
}

void TuneProcessor::setNotesFromScale()
{
    maskDirty.store (false);
    setNoteMask (scales::maskForKey (getKey(), getScale()));
}

bool TuneProcessor::applySharedKey()
{
    const auto info = sharedkey::read();
    if (! info.valid) return false;
    setKey (info.key, info.scale);
    return true;
}

void TuneProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TuneProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid() || ! tree.hasType (apvts.state.getType())) return;
        apvts.replaceState (tree);
        uiState = apvts.state.getOrCreateChildWithName ("ui", nullptr);
        maskDirty.store (false);      // the saved note selection wins over key + scale
    }
}

juce::AudioProcessorEditor* TuneProcessor::createEditor() { return new TuneEditor (*this); }

} // namespace vocalyst

#ifndef VOCALYST_STANDALONE_TEST
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new vocalyst::TuneProcessor(); }
#endif
