#pragma once
#include "DspUtil.h"
#include <array>

namespace vocalyst::dsp
{

// Formant-preserving pitch shifter (pitch-synchronous overlap-add).
//
// The voice is cut into grains one pitch period apart, each two periods long and centred on a pitch
// mark. Re-spacing the grains changes the pitch while every grain keeps its own shape, so the vocal
// tract resonances (the formants) stay where the singer put them: no chipmunk, no muffled giant.
// Resampling the grains moves the formants independently of the pitch.
//
// Pitch marks are tracked on the waveform itself (normalised cross-correlation from one mark to the
// next, started at the strongest peak and extended backwards to the note onset), so the detector
// hint only has to say "voiced, about this period".
//
// Anything that is not clearly periodic (breaths, consonants, silence) passes through untouched,
// delayed by the same constant latency. At unity ratio the grains lock to the marks and the output
// is the input, sample for sample.
class FormantShifter
{
public:
    void prepare (double sampleRate, int numChannels);
    void reset();

    void setPitchRatio (float r)    { ratio = juce::jlimit (0.4f, 2.5f, r); }
    void setFormantRatio (float f)  { formant = juce::jlimit (0.5f, 2.0f, f); }   // 1 = natural
    void setPeriodHint (float periodSamples, bool voiced);

    // process one frame (all channels), in -> out may alias
    void processFrame (const float* in, float* out, int numChannels);
    // keep the history warm while another engine is doing the work (outputs nothing)
    void feed (const float* in, int numChannels);

    int  latencySamples() const     { return latency; }
    bool isTracking() const         { return tracking; }
    juce::int64 hintedStartAttempts() const { return hintedStarts; }   // for tests: the CPU cost driver while nothing repeats
    float trackedPeriod() const     { return period; }

private:
    struct Mark
    {
        double pos = 0.0;            // sample position (fractional)
        float  left = 0.f;           // distance to the previous mark (grain's left half)
        float  right = 0.f;          // distance to the next mark (grain's right half)
        float  period = 0.f;         // the pitch period here (marks may sit a little closer or further while re-centring)
        bool   ready = false;        // right half known and its audio has arrived
        bool   last = false;         // the voiced run ended here
    };

    static constexpr int kMaxMarks = 256;
    Mark& mark (int i)               { return marks[(size_t) (i & (kMaxMarks - 1))]; }
    const Mark& mark (int i) const   { return marks[(size_t) (i & (kMaxMarks - 1))]; }

    void  write (const float* in, int numChannels);
    void  analyse();
    void  tryStart (float aboutPeriod);
    float widePeriod() const;
    void  stepForward();
    void  endRun();
    int   corrLength (float p) const   { return juce::jmax ((int) std::lround (p), (int) std::lround (0.0025 * sr)); }   // at least 2.5 ms
    float energy (juce::int64 q, int length, int stride) const;
    juce::int64 energyPeak (juce::int64 from, juce::int64 to, int half, juce::int64 probe, float& atProbe, float& best) const;
    float search (juce::int64 q, int direction, int lagLo, int lagHi, int length, float& corr) const;
    void  preferShorter (juce::int64 q, int direction, float& lag, float& corr) const;

    void  schedule (juce::int64 tOut);
    bool  startRun (juce::int64 tOut);
    int   pickSource (double s) const;
    void  placeGrain (const Mark& m, double s, float gain, bool first, juce::int64 tOut, double headLen);
    float grainGain (bool locked) const;
    inline float readCubic (const float* d, juce::int64 ip, float t) const
    {
        const float p0 = d[(size_t) ((ip - 1) & mask)], p1 = d[(size_t) (ip & mask)];
        const float p2 = d[(size_t) ((ip + 1) & mask)], p3 = d[(size_t) ((ip + 2) & mask)];
        return p1 + 0.5f * t * (p2 - p0 + t * (2.f * p0 - 5.f * p1 + 4.f * p2 - p3 + t * (3.f * (p1 - p2) + p3 - p0)));
    }

    double sr = 44100.0;
    int    channels = 2, latency = 1279, size = 8192, selfInterval = 256;
    juce::int64 mask = 8191, now = 0, hintedStarts = 0;
    float  minPeriod = 30.f, maxPeriod = 1160.f;
    float  ratio = 1.f, formant = 1.f;
    float  hintPeriod = 0.f; bool hintVoiced = false;

    std::vector<std::vector<float>> input, ola;   // per channel
    std::vector<float> mono, edge;                 // analysis signal; sum of run-edge windows (-1 inside a run)

    // analysis
    std::array<Mark, kMaxMarks> marks {};
    int    lo = 0, hi = 0;                         // marks [lo, hi) are alive, oldest first
    bool   tracking = false;
    float  period = 200.f;
    int    mismatch = 0;
    juce::int64 retryAt = 0;
    double lastRunEnd = -1.0e18;

    // synthesis
    bool   running = false;
    double lastS = -1.0e18;                        // centre of the last grain placed
    float  lastP = 200.f;                          // period at that grain's source mark
    int    lastK = -1;                             // index of that mark
};

} // namespace vocalyst::dsp
