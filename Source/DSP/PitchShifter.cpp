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
    xfCorr = 1.f;
    hintScale = 1.f;
    lastHint = 0.f;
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
    targetPeriod = juce::jlimit ((float) (0.0005 * sr), (float) (0.030 * sr), periodSamples);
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
        out[ch] = g1 * line.readCubic (d1) + g2 * line.readCubic (d2);
    }
}

// The splice distance is a whole number of periods, long enough that the tap does not run out of
// room several times per millisecond on a high voice.
float PitchShifter::spliceDistance() const
{
    const float minSplice = (float) (0.0015 * sr);
    const float n = std::ceil (minSplice / juce::jmax (1.f, livePeriod));
    return livePeriod * juce::jmax (1.f, n);
}

// Search the waveform itself for the lag (near the nominal distance) that repeats best, so a stale,
// vibrato-shifted or octave-wrong detector hint cannot put the two taps out of phase. Also tries twice
// the distance, which rescues an octave-high hint. Returns the lag and leaves the correlation in corr.
float PitchShifter::refineSpliceLag (float fromDelay, float nominal, int direction, float& corr) const
{
    const auto& line = lines[0];
    const int d0 = (int) std::round (fromDelay);
    const int winLen = juce::jlimit (32, (int) (0.012 * sr), (int) (2.f * nominal));
    auto score = [&] (int lag)
    {
        double num = 0.0, ea = 0.0, eb = 0.0;
        const int dB = d0 + direction * lag;
        for (int k = 0; k < winLen; ++k)
        {
            const float a = line.readInt (d0 + k), b = line.readInt (dB + k);
            num += (double) a * b; ea += (double) a * a; eb += (double) b * b;
        }
        return (float) (num / std::sqrt (ea * eb + 1.0e-12));
    };
    auto best = [&] (float centre, float& bestLag) -> float
    {
        const int lo = juce::jmax (1, (int) std::floor (centre * 0.92f) - 1), hi = (int) std::ceil (centre * 1.08f) + 1;
        float bestC = -2.f; bestLag = centre;
        for (int lag = lo; lag <= hi; ++lag)
        {
            if (direction < 0 && (float) lag > fromDelay - kMinDelay) break;                   // the earlier tap must stay inside the line
            if (direction > 0 && d0 + lag + winLen >= line.capacity()) break;
            const float c = score (lag);
            if (c > bestC) { bestC = c; bestLag = (float) lag; }
        }
        return bestC;
    };
    float lag1 = nominal, lag2 = nominal * 2.f;
    const float c1 = best (nominal, lag1);
    corr = c1;
    float chosen = lag1;
    if (c1 < 0.9f && nominal * 2.f <= (float) (0.032 * sr))
    {
        const float c2 = best (nominal * 2.f, lag2);
        if (c2 > c1 + 0.15f) { corr = c2; chosen = lag2; }
    }
    if (corr < -1.5f) { corr = 0.f; chosen = nominal; }   // nothing searchable (line edge): keep the hint
    return chosen;
}

void PitchShifter::processLive (const float* in, float* out, int numChannels)
{
    const float drift = 1.f - ratio;
    if (xfPos < 0.f)
    {
        // adopted between splices only; a new note (hint moved by more than 20 %) forgets the octave rescue
        if (lastHint <= 0.f || std::abs (targetPeriod - lastHint) > 0.2f * lastHint) hintScale = 1.f;
        lastHint = targetPeriod;
        livePeriod = targetPeriod * hintScale;
        const float jump = spliceDistance();
        const float len = juce::jlimit (16.f, (float) (0.004 * sr), jump * 0.5f);
        const float hyst = juce::jmin (48.f, 0.25f * jump);   // room for a reversing correction before the next splice
        liveDelay += drift;
        if (std::abs (drift) < 0.003f)
            liveDelay = juce::jmax (kMinDelay, liveDelay - 0.002f);   // near pitch: ease toward zero delay (about 3 cents, inaudible)
        if (liveDelay < kMinDelay + juce::jmax (0.f, -drift) * len)  // running out of room shifting up: splice later, early enough that the
        {                                                             // outgoing tap keeps drifting (never pinned) through the whole fade
            float c = 1.f;
            const float lag = refineSpliceLag (liveDelay, jump, +1, c);
            if (lag > 1.5f * jump) hintScale = juce::jmin (2.f, hintScale * 2.f);   // the hint was an octave high: remember
            xfFrom = liveDelay; xfTo = liveDelay + lag; xfPos = 0.f; xfLen = len; xfCorr = juce::jlimit (0.f, 1.f, c);
        }
        else if (liveDelay > jump + hyst + kMinDelay)                // running out of room shifting down: splice earlier
        {
            float c = 1.f;
            const float lag = refineSpliceLag (liveDelay, jump, -1, c);
            if (lag > 1.5f * jump) hintScale = juce::jmin (2.f, hintScale * 2.f);
            xfFrom = liveDelay; xfTo = liveDelay - lag; xfPos = 0.f; xfLen = len; xfCorr = juce::jlimit (0.f, 1.f, c);
        }
    }
    if (xfPos < 0.f)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& line = lines[(size_t) ch];
            line.push (in[ch]);
            out[ch] = line.readCubic (liveDelay);
        }
        return;
    }
    // splice: both taps keep drifting so the pitch stays exact. The fade law follows the measured
    // correlation: amplitude-preserving for in-phase periodic material, power-preserving for noise.
    xfFrom += drift; xfTo += drift; xfPos += 1.f;
    const float t = juce::jmin (1.f, xfPos / xfLen);
    const float a = std::cos (0.5f * kPi * t), b = std::sin (0.5f * kPi * t);
    const float gFrom = xfCorr * a * a + (1.f - xfCorr) * a;
    const float gTo   = xfCorr * b * b + (1.f - xfCorr) * b;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& line = lines[(size_t) ch];
        line.push (in[ch]);
        out[ch] = gFrom * line.readCubic (juce::jmax (1.f, xfFrom)) + gTo * line.readCubic (juce::jmax (1.f, xfTo));
    }
    if (xfPos >= xfLen) { liveDelay = xfTo; xfPos = -1.f; }
}

} // namespace vocalyst::dsp
