#include "PitchShifter.h"

namespace vocalyst::dsp
{

void PitchShifter::prepare (double sampleRate, int numChannels)
{
    sr = sampleRate;
    channels = juce::jmax (1, numChannels);
    nominalWindow = (float) (0.040 * sr);
    window = targetWindow = nominalWindow;
    lines.resize ((size_t) channels);
    for (auto& l : lines)
        l.prepare ((int) (0.12 * sr) + 8);
    windowSmooth = msToCoeff (60.f, sr);
    ratioSmooth  = msToCoeff (2.f, sr);
    livePeriod = targetPeriod = (float) (0.005 * sr);
    reset();
}

void PitchShifter::reset()
{
    for (auto& l : lines) l.reset();
    phase = 0.f;
    ratio = targetRatio = 1.f;
    window = targetWindow = nominalWindow;
    liveDelay = kMinDelay;
    xfPos = -1.f;
}

void PitchShifter::setLiveMode (bool shouldBeLive)
{
    if (shouldBeLive == live) return;
    live = shouldBeLive;
    // start the new algorithm from its rest position (the caller fades around the switch)
    phase = 0.f;
    liveDelay = kMinDelay;
    xfPos = -1.f;
}

void PitchShifter::setPeriodHint (float periodSamples)
{
    if (periodSamples <= 0.f)
    {
        targetWindow = nominalWindow;
        return;
    }
    targetPeriod = juce::jlimit ((float) (0.0015 * sr), (float) (0.030 * sr), periodSamples);
    // A multiple of four periods keeps the two taps (W/2 apart) in phase even when the detector
    // reports an octave too high; never longer than the nominal window, so the constant-latency
    // tap offset below stays non-negative. Low voices fall back to two periods.
    int n = (int) std::floor (nominalWindow / periodSamples);
    n -= n % 4;
    if (n < 4) n = 2;
    float w = (float) n * periodSamples;
    const float minW = (float) (0.012 * sr);
    if (w > nominalWindow) w = nominalWindow;   // period too long to fit two of them: run unsynced
    targetWindow = juce::jmax (minW, w);
}

void PitchShifter::processFrame (const float* in, float* out, int numChannels)
{
    numChannels = juce::jmin (numChannels, channels);
    ratio += (1.f - ratioSmooth) * (targetRatio - ratio);
    if (live) processLive (in, out, numChannels);
    else      processStudio (in, out, numChannels);
}

void PitchShifter::processStudio (const float* in, float* out, int numChannels)
{
    window += (1.f - windowSmooth) * (targetWindow - window);

    const float drift = 1.f - ratio;      // ratio > 1 -> delay shrinks -> pitch up
    if (std::abs (drift) < 1.0e-4f)
    {
        // Park the phase on a "pure" tap position so there is no comb filtering at unity.
        // Move slowly: the delay may change by at most 0.004 samples per sample (about 7 cents),
        // so settling is inaudible instead of a chirp.
        const float target = (phase < 0.25f || phase >= 0.75f) ? 0.f : 0.5f;
        const float step = 0.004f / juce::jmax (1.f, window);
        float d = target - phase;
        if (phase >= 0.75f) d = 1.f - phase; // wrap towards 1 (== 0)
        d = juce::jlimit (-step, step, d);
        phase += d;
    }
    else
    {
        phase += drift / window;
    }
    while (phase >= 1.f) phase -= 1.f;
    while (phase < 0.f)  phase += 1.f;

    float phase2 = phase + 0.5f;
    if (phase2 >= 1.f) phase2 -= 1.f;

    const float base = 1.f + juce::jmax (0.f, nominalWindow - window) * 0.5f;   // keeps the parked delay at W0/2 + 1
    const float d1 = base + phase  * window;
    const float d2 = base + phase2 * window;
    const float s1 = std::sin (kPi * phase);
    const float g1 = s1 * s1;
    const float g2 = 1.f - g1;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& line = lines[(size_t) ch];
        line.push (in[ch]);
        out[ch] = g1 * line.read (d1) + g2 * line.read (d2);
    }
}

void PitchShifter::processLive (const float* in, float* out, int numChannels)
{
    // the period only changes between splices, so a splice always jumps by the period it was planned with
    const float drift = 1.f - ratio;
    if (xfPos < 0.f)
    {
        livePeriod = targetPeriod;
        liveDelay += drift;
        if (std::abs (drift) < 1.0e-4f)
            liveDelay = juce::jmax (kMinDelay, liveDelay - 0.002f);   // on pitch: ease toward zero delay (about 3 cents, inaudible)
        if (liveDelay < kMinDelay)                                   // ran out of room shifting up: splice one period later
        {
            xfFrom = liveDelay; xfTo = liveDelay + livePeriod; xfPos = 0.f;
            xfLen = juce::jlimit (16.f, (float) (0.004 * sr), livePeriod * 0.5f);
        }
        else if (liveDelay > livePeriod + kMinDelay)                // ran out of room shifting down: splice one period earlier
        {
            xfFrom = liveDelay; xfTo = liveDelay - livePeriod; xfPos = 0.f;
            xfLen = juce::jlimit (16.f, (float) (0.004 * sr), livePeriod * 0.5f);
        }
    }
    if (xfPos < 0.f)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& line = lines[(size_t) ch];
            line.push (in[ch]);
            out[ch] = line.read (liveDelay);
        }
        return;
    }
    // equal-power splice between the two taps (both keep drifting so the pitch stays exact)
    xfFrom += drift; xfTo += drift; xfPos += 1.f;
    const float t = juce::jmin (1.f, xfPos / xfLen);
    const float a = std::cos (0.5f * kPi * t), b = std::sin (0.5f * kPi * t);
    const float gFrom = a * a, gTo = b * b;   // the taps are one period apart and in phase: sum amplitudes
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& line = lines[(size_t) ch];
        line.push (in[ch]);
        out[ch] = gFrom * line.read (juce::jmax (1.f, xfFrom)) + gTo * line.read (juce::jmax (1.f, xfTo));
    }
    if (xfPos >= xfLen) { liveDelay = xfTo; xfPos = -1.f; }
}

} // namespace vocalyst::dsp
