#pragma once
#include "DspUtil.h"

namespace vocalyst::dsp
{

// Time-domain pitch shifter with two algorithms:
//
// Studio (default): two crossfaded delay taps (Doppler style). When a period hint is supplied,
// the window snaps to a whole number of periods so both taps stay phase-aligned, which keeps
// small corrections nearly artifact-free. The taps are offset so the delay at unity ratio is
// always nominalWindow / 2 + 1, whatever the current window: the latency we report is exact and
// constant, and a window change never produces a pitch glide while the phase is parked.
//
// Live: one tap whose delay drifts with the ratio inside a single pitch period (a few periods for
// high voices) and splices back by that distance when it runs out of room. The splice lag is
// refined by correlating the waveform itself, the crossfade law follows the measured correlation,
// the delay eases to about zero while the singer is near pitch, and no latency is reported:
// this is the zero-latency mode for tracking.
class PitchShifter
{
public:
    void prepare (double sampleRate, int numChannels);
    void reset();

    void setRatio (float newRatio)        { targetRatio = juce::jlimit (0.25f, 4.0f, newRatio); }
    void setPeriodHint (float periodSamples); // 0 = none
    void setNominalWindowMs (float ms)    { nominalWindow = (float) (ms * 0.001 * sr); }
    void setLiveMode (bool shouldBeLive);
    bool isLiveMode() const               { return live; }

    // process one frame (all channels), in -> out may alias
    void processFrame (const float* in, float* out, int numChannels);
    // keep the history warm while another engine is doing the work (outputs nothing)
    void feed (const float* in, int numChannels)   { for (int ch = 0; ch < juce::jmin (numChannels, channels); ++ch) lines[(size_t) ch].push (in[ch]); }

    int   latencySamples() const          { return live ? 0 : studioLatencySamples(); }
    int   studioLatencySamples() const    { return (int) (nominalWindow * 0.5f) + 1; }
    float currentRatio() const            { return ratio; }
    float currentDelaySamples() const     { return live ? (xfPos >= 0.f ? juce::jmax (xfFrom, xfTo) : liveDelay) : nominalWindow * 0.5f + 1.f; }   // live: the longest tap in use

private:
    void processStudio (const float* in, float* out, int numChannels);
    void processLive (const float* in, float* out, int numChannels);
    float spliceDistance() const;
    float refineSpliceLag (float fromDelay, float nominal, int direction, float& corr) const;

    double sr = 44100.0;
    int    channels = 2;
    std::vector<DelayLine> lines;
    float  nominalWindow = 1764.f, window = 1764.f, targetWindow = 1764.f;
    float  ratio = 1.f, targetRatio = 1.f;
    float  phase = 0.f;
    float  windowSmooth = 0.999f, ratioSmooth = 0.995f;

    // live mode
    bool   live = false;
    float  livePeriod = 220.f, targetPeriod = 220.f;   // samples
    float  liveDelay = 1.5f;                            // current tap delay in samples
    float  xfPos = -1.f, xfLen = 64.f, xfFrom = 0.f, xfTo = 0.f;   // splice crossfade state (xfPos < 0: idle)
    float  xfCorr = 1.f;                                 // measured tap correlation at the current splice
    float  hintScale = 1.f;                              // 2 when the waveform search found the hint an octave high
    float  lastHint = 0.f;
    static constexpr float kMinDelay = 1.5f;
};

} // namespace vocalyst::dsp
