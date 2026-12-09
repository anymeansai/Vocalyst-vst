// Offline test runner: registry/preset integrity, DSP stability, pitch detection & correction,
// key detection, analyzer, state round-trip. Run: ./VocalystTests  (exit code 0 = all passed)

#include "../Source/Plugin/VocalystProcessor.h"
#include "../Source/DSP/PitchDetector.h"
#include "../Source/DSP/PitchShifter.h"
#include "../Source/DSP/FormantShifter.h"
#include "../Source/Core/KeyDetector.h"
#include "../Source/Core/MeterEngine.h"
#include "../Source/Core/License.h"
#include "../Source/Core/Ed25519.h"
#include "../Source/Core/UpdateCheck.h"
#include "../Source/Core/Settings.h"
#include "../Source/Tune/TuneProcessor.h"
#include <juce_cryptography/juce_cryptography.h>
#include <juce_events/juce_events.h>
#include <juce_dsp/juce_dsp.h>
#include <iostream>
#include <cmath>
#include <set>
#include <algorithm>
#include <cstring>
#include <thread>

using namespace vocalyst;

static int failures = 0;
#define CHECK(cond, msg) do { if (cond) std::cout << "  [ok]   " << msg << "\n"; else { std::cout << "  [FAIL] " << msg << "\n"; ++failures; } } while (0)

static void fillSine (juce::AudioBuffer<float>& b, double hz, double sr, double& phase, float amp = 0.3f)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float v = amp * (float) std::sin (phase);
        for (int ch = 0; ch < b.getNumChannels(); ++ch) b.getWritePointer (ch)[i] = v;
        phase += 2.0 * juce::MathConstants<double>::pi * hz / sr;
        if (phase > 2.0 * juce::MathConstants<double>::pi) phase -= 2.0 * juce::MathConstants<double>::pi;
    }
}

static float measurePitch (const std::vector<float>& signal, double sr, int skipSamples)
{
    dsp::PitchDetector det;
    det.prepare (sr);
    std::vector<float> estimates;
    for (size_t i = 0; i < signal.size(); ++i)
    {
        det.push (signal[i]);
        if (det.hasNewEstimate() && (int) i > skipSamples && det.frequencyHz() > 0.f && det.confidence() > 0.6f)
            estimates.push_back (det.frequencyHz());
    }
    if (estimates.empty()) return 0.f;
    std::sort (estimates.begin(), estimates.end());
    return estimates[estimates.size() / 2];
}

// Voice-like test signal: a band-limited pulse train through three vowel formants (roughly "ah").
struct VoiceSynth
{
    explicit VoiceSynth (double sampleRate, float q = 1.f) : sr (sampleRate)
    {
        f[0].set (700.f, 7.f * q, sr); f[1].set (1220.f, 9.f * q, sr); f[2].set (2600.f, 12.f * q, sr);
    }
    float next (double hz)
    {
        phase += 2.0 * juce::MathConstants<double>::pi * hz / sr;
        if (phase > 2.0 * juce::MathConstants<double>::pi) phase -= 2.0 * juce::MathConstants<double>::pi;
        const int harmonics = juce::jlimit (1, 60, (int) (0.42 * sr / hz));
        double pulse = 0.0;
        for (int k = 1; k <= harmonics; ++k) pulse += std::cos ((double) k * phase) / std::sqrt ((double) k);
        const float x = (float) (pulse / (double) harmonics);
        return 0.9f * (f[0].bandpass (x) + 0.6f * f[1].bandpass (x) + 0.35f * f[2].bandpass (x)) + 0.15f * x;
    }
    double sr, phase = 0.0;
    dsp::SVF f[3];
};

static std::vector<float> makeVoice (double sr, double hz, int numSamples, double vibratoCents = 0.0, float q = 1.f)
{
    VoiceSynth v (sr, q);
    std::vector<float> out ((size_t) numSamples);
    for (int i = 0; i < numSamples; ++i)
    {
        const double t = (double) i / sr;
        out[(size_t) i] = 0.8f * v.next (hz * std::pow (2.0, vibratoCents * std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * t) / 1200.0));
    }
    return out;
}

static double rmsOf (const std::vector<float>& x, size_t from, size_t to)
{
    double e = 0.0; for (size_t i = from; i < to; ++i) e += (double) x[i] * x[i];
    return std::sqrt (e / (double) juce::jmax ((size_t) 1, to - from));
}

// Spectral centroid between 300 Hz and 4 kHz: where the formants sit, whatever the pitch.
static double centroidOf (const std::vector<float>& x, size_t from, double sr)
{
    const int order = 14, n = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> d ((size_t) (2 * n), 0.f);
    for (int i = 0; i < n; ++i)
        d[(size_t) i] = x[from + (size_t) i] * (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (n - 1)));
    fft.performFrequencyOnlyForwardTransform (d.data());
    double num = 0.0, den = 0.0;
    for (int k = (int) (300.0 * n / sr); k < (int) (4000.0 * n / sr); ++k)
    {
        const double hzK = k * sr / n, pw = (double) d[(size_t) k] * d[(size_t) k];
        num += hzK * pw; den += pw;
    }
    return den > 0.0 ? num / den : 0.0;
}

// How well the signal repeats at its own period (1 = perfectly clean tone)
static double periodicityOf (const std::vector<float>& x, size_t from, double periodSamples)
{
    double best = -1.0;
    for (int lag = (int) (periodSamples * 0.97); lag <= (int) (periodSamples * 1.03) + 1; ++lag)
    {
        double c = 0.0, e1 = 0.0, e2 = 0.0;
        for (size_t i = from; i < from + 8192; ++i) { c += (double) x[i] * x[i + (size_t) lag]; e1 += (double) x[i] * x[i]; e2 += (double) x[i + (size_t) lag] * x[i + (size_t) lag]; }
        best = juce::jmax (best, c / std::sqrt (e1 * e2 + 1.0e-20));
    }
    return best;
}

static std::vector<float> runFormantShifter (dsp::FormantShifter& fs, const std::vector<float>& in, float ratio, float formant, float hintPeriod)
{
    std::vector<float> out (in.size());
    fs.setPitchRatio (ratio); fs.setFormantRatio (formant);
    for (size_t i = 0; i < in.size(); ++i)
    {
        if ((i & 511) == 0) fs.setPeriodHint (hintPeriod, hintPeriod > 0.f);
        float frame[2] { in[i], in[i] };
        fs.processFrame (frame, frame, 2);
        out[i] = frame[0];
    }
    return out;
}

static void testFormantShifter()
{
    std::cout << "Modern engine (formant-preserving shifter)\n";
    const double sr = 44100.0;
    const int n = (int) (3.0 * sr);
    dsp::FormantShifter fs;
    fs.prepare (sr, 2);
    const int L = fs.latencySamples();
    const size_t settle = (size_t) sr;

    // 1. anything unvoiced is the input, delayed
    {
        juce::Random rng (7); std::vector<float> noise ((size_t) n);
        for (auto& v : noise) v = 0.5f * (rng.nextFloat() * 2.f - 1.f);
        const auto out = runFormantShifter (fs, noise, 1.5f, 1.2f, 0.f);
        float err = 0.f; for (size_t i = (size_t) L; i < out.size(); ++i) err = juce::jmax (err, std::abs (out[i] - noise[i - (size_t) L]));
        CHECK (err == 0.f, "unvoiced audio passes untouched at the reported latency (max error " + juce::String (err, 8) + ")");
    }

    // 2. unity is transparent on a voiced signal
    {
        fs.reset();
        const auto voice = makeVoice (sr, 185.0, n, 40.0);
        const auto out = runFormantShifter (fs, voice, 1.f, 1.f, (float) (sr / 185.0));
        float err = 0.f; for (size_t i = settle; i < out.size(); ++i) err = juce::jmax (err, std::abs (out[i] - voice[i - (size_t) L]));
        CHECK (fs.isTracking(), "pitch marks track a voice with vibrato");
        CHECK (err < 1.0e-4f, "unity ratio returns the input itself (max error " + juce::String (err, 7) + ")");
    }

    // 3. pitch lands where asked, formants stay, level stays, tone stays clean
    {
        const double hz = 120.0;
        const auto voice = makeVoice (sr, hz, n, 0.0, 0.3f);   // broad formants, so the centroid does not depend on where the harmonics fall
        const double inCentroid = centroidOf (voice, settle, sr), inRms = rmsOf (voice, settle, voice.size());
        float worstCents = 0.f, worstCentroid = 0.f, worstDb = 0.f, worstClean = 1.f;
        for (int st : { -12, -7, -3, -1, 1, 3, 7, 12 })
        {
            fs.reset();
            const float ratio = std::pow (2.f, (float) st / 12.f);
            const auto out = runFormantShifter (fs, voice, ratio, 1.f, (float) (sr / hz));
            const float f = measurePitch (out, sr, (int) settle);
            const float cents = f > 0.f ? 1200.f * std::log2 (f / (float) (hz * ratio)) : 9999.f;
            const float cr = (float) (centroidOf (out, settle, sr) / inCentroid);
            const float db = (float) (20.0 * std::log10 (rmsOf (out, settle, out.size()) / inRms));
            const float clean = (float) periodicityOf (out, settle, sr / (hz * ratio));
            std::cout << "         " << (st > 0 ? "+" : "") << st << " st: " << juce::String (f, 1) << " Hz (" << juce::String (cents, 1) << " ct), formant centroid x"
                      << juce::String (cr, 3) << ", level " << juce::String (db, 1) << " dB, periodicity " << juce::String (clean, 3) << ", marks every " << juce::String (fs.trackedPeriod(), 1) << "\n";
            worstCents = juce::jmax (worstCents, std::abs (cents)); worstCentroid = juce::jmax (worstCentroid, std::abs (cr - 1.f));
            worstDb = juce::jmax (worstDb, std::abs (db)); worstClean = juce::jmin (worstClean, clean);
        }
        CHECK (worstCents < 12.f, "pitch within " + juce::String (worstCents, 1) + " cents across +/- 12 semitones");
        CHECK (worstCentroid < 0.12f, "formants stay put while the pitch moves (centroid drift " + juce::String (100.f * worstCentroid, 1) + " %)");
        CHECK (worstDb < 3.5f, "level stays within " + juce::String (worstDb, 1) + " dB");
        CHECK (worstClean > 0.97f, "shifted voice stays periodic (" + juce::String (worstClean, 3) + ")");

        // the Classic engine is the control: there the formants move with the pitch
        dsp::PitchShifter classic; classic.prepare (sr, 2); classic.setNominalWindowMs (40.f);
        classic.setRatio (std::pow (2.f, 7.f / 12.f)); classic.setPeriodHint ((float) (sr / hz));
        std::vector<float> co (voice.size());
        for (size_t i = 0; i < voice.size(); ++i) { float fr[2] { voice[i], voice[i] }; classic.processFrame (fr, fr, 2); co[i] = fr[0]; }
        const float classicCr = (float) (centroidOf (co, settle, sr) / inCentroid);
        CHECK (classicCr > 1.15f, "control: Classic engine moves the formants with the pitch (centroid x" + juce::String (classicCr, 2) + ")");
    }

    // 4. the Formant control moves the formants and leaves the pitch alone
    {
        const double hz = 147.0;
        const auto voice = makeVoice (sr, hz, n);
        const double inCentroid = centroidOf (voice, settle, sr);
        for (int st : { -5, 5 })
        {
            fs.reset();
            const float fr = std::pow (2.f, (float) st / 12.f);
            const auto out = runFormantShifter (fs, voice, 1.f, fr, (float) (sr / hz));
            const float f = measurePitch (out, sr, (int) settle);
            const float cr = (float) (centroidOf (out, settle, sr) / inCentroid);
            CHECK (std::abs (1200.f * std::log2 (f / (float) hz)) < 10.f && std::abs (cr / fr - 1.f) < 0.15f,
                   "formant " + juce::String (st) + " st: pitch " + juce::String (f, 1) + " Hz, centroid x" + juce::String (cr, 3) + " (asked x" + juce::String (fr, 3) + ")");
        }
    }

    // 5. a note onset comes out at the reported latency while it is being shifted
    {
        fs.reset();
        auto voice = makeVoice (sr, 196.0, n);
        const size_t onset = (size_t) (1.0 * sr);
        for (size_t i = 0; i < onset; ++i) voice[i] = 0.f;
        const auto out = runFormantShifter (fs, voice, 1.122f, 1.f, (float) (sr / 196.0));
        size_t first = 0; for (size_t i = 0; i < out.size(); ++i) if (std::abs (out[i]) > 0.01f) { first = i; break; }
        float early = 0.f; for (size_t i = 0; i < onset + (size_t) L - 2; ++i) early = juce::jmax (early, std::abs (out[i]));
        CHECK (early == 0.f && std::abs ((int) first - (int) (onset + (size_t) L)) < 300, "onset arrives at the latency (" + juce::String ((int) first - (int) onset) + " vs " + juce::String (L) + " smp), nothing before it");
        const float f = measurePitch (out, sr, (int) (onset + settle / 2));
        CHECK (std::abs (1200.f * std::log2 (f / (196.f * 1.122f))) < 12.f, "and the note is shifted (" + juce::String (f, 1) + " Hz)");
    }

    // 6. a wrong-octave hint does not derail it
    {
        const double hz = 220.0;
        const auto voice = makeVoice (sr, hz, n);
        for (float wrong : { 0.5f, 2.f })
        {
            fs.reset();
            const auto out = runFormantShifter (fs, voice, 1.189f, 1.f, (float) (sr / hz) * wrong);
            const float f = measurePitch (out, sr, (int) settle);
            const float clean = (float) periodicityOf (out, settle, sr / (hz * 1.189));
            CHECK (std::abs (1200.f * std::log2 (f / (float) (hz * 1.189))) < 15.f && clean > 0.95f,
                   "hint x" + juce::String (wrong, 1) + " the real period: " + juce::String (f, 1) + " Hz, periodicity " + juce::String (clean, 3));
        }
    }

    // 6b. the whole vocal range, and a fast glide
    {
        float worstCents = 0.f, worstClean = 1.f;
        for (double hz : { 55.0, 70.0, 110.0, 330.0, 660.0, 1100.0 })
        {
            fs.reset();
            const auto voice = makeVoice (sr, hz, n);
            const auto out = runFormantShifter (fs, voice, 1.122f, 1.f, (float) (sr / hz));
            const float f = measurePitch (out, sr, (int) settle);
            const float cents = f > 0.f ? 1200.f * std::log2 (f / (float) (hz * 1.122)) : 9999.f;
            const float clean = (float) periodicityOf (out, settle, sr / (hz * 1.122));
            std::cout << "         " << hz << " Hz +2 st: " << juce::String (f, 1) << " Hz (" << juce::String (cents, 1) << " ct), periodicity " << juce::String (clean, 3) << "\n";
            worstCents = juce::jmax (worstCents, std::abs (cents)); worstClean = juce::jmin (worstClean, clean);
        }
        CHECK (worstCents < 15.f && worstClean > 0.9f, "55 Hz - 1.1 kHz voices shift cleanly (worst " + juce::String (worstCents, 1) + " ct, periodicity " + juce::String (worstClean, 3) + ")");

        fs.reset();
        VoiceSynth v (sr); std::vector<float> glide ((size_t) n);
        for (int i = 0; i < n; ++i) glide[(size_t) i] = 0.8f * v.next (140.0 * std::pow (2.0, 0.5 + 0.5 * std::sin (2.0 * juce::MathConstants<double>::pi * 1.5 * i / sr)));
        std::vector<float> out (glide.size()); int lost = 0;
        fs.setPitchRatio (1.f); fs.setFormantRatio (1.f);
        double ph = 0.0;
        for (size_t i = 0; i < glide.size(); ++i)
        {
            const double hzNow = 140.0 * std::pow (2.0, 0.5 + 0.5 * std::sin (2.0 * juce::MathConstants<double>::pi * 1.5 * (double) i / sr));
            if ((i & 511) == 0) fs.setPeriodHint ((float) (sr / hzNow), true);
            float fr[2] { glide[i], glide[i] }; fs.processFrame (fr, fr, 2); out[i] = fr[0];
            if (i > settle && ! fs.isTracking()) ++lost;
            juce::ignoreUnused (ph);
        }
        float err = 0.f; for (size_t i = settle; i < out.size(); ++i) err = juce::jmax (err, std::abs (out[i] - glide[i - (size_t) L]));
        CHECK (lost < 2000 && err < 1.0e-3f, "octave glides (3 per second) stay tracked and transparent at unity (lost " + juce::String (lost) + " smp, max error " + juce::String (err, 6) + ")");
    }

    // 6c. sung phrases: syllables separated by consonant noise, a breathy voice, and speed
    {
        fs.reset();
        const double hz = 196.0;
        VoiceSynth v (sr); juce::Random rng (3);
        std::vector<float> phrase ((size_t) n);
        const int syll = (int) (0.18 * sr), gap = (int) (0.07 * sr);
        for (int i = 0; i < n; ++i)
        {
            const int k = i % (syll + gap);
            const float voiceGain = k < syll ? juce::jmin (1.f, (float) k / 400.f, (float) (syll - k) / 400.f) : 0.f;
            const float noiseGain = k >= syll ? 0.12f * juce::jmin (1.f, (float) (k - syll) / 200.f, (float) (syll + gap - k) / 200.f) : 0.f;
            phrase[(size_t) i] = 0.8f * voiceGain * v.next (hz) + noiseGain * (rng.nextFloat() * 2.f - 1.f) + 0.004f * (rng.nextFloat() * 2.f - 1.f);
        }
        std::vector<float> out (phrase.size());
        dsp::PitchDetector det; det.prepare (sr);
        fs.setPitchRatio (1.122f); fs.setFormantRatio (1.f);
        const auto t0 = juce::Time::getHighResolutionTicks();
        for (size_t i = 0; i < phrase.size(); ++i)
        {
            det.push (phrase[i]);
            if (det.hasNewEstimate()) { const bool vo = det.frequencyHz() > 0.f && det.confidence() > 0.55f; fs.setPeriodHint (vo ? (float) sr / det.frequencyHz() : 0.f, vo); }
            float fr[2] { phrase[i], phrase[i] }; fs.processFrame (fr, fr, 2); out[i] = fr[0];
        }
        const double secs = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
        float inStep = 0.f, outStep = 0.f;
        for (size_t i = settle; i < out.size(); ++i) { inStep = juce::jmax (inStep, std::abs (phrase[i] - phrase[i - 1])); outStep = juce::jmax (outStep, std::abs (out[i] - out[i - 1])); }
        // pitch of the syllable middles
        std::vector<float> mids;
        for (size_t i = settle; i + 1 < out.size(); ++i) { const int k = (int) ((i - (size_t) L) % (size_t) (syll + gap)); if (k > syll / 4 && k < 3 * syll / 4) mids.push_back (out[i]); }
        const float f = measurePitch (out, sr, (int) settle);
        const double shiftedRms = rmsOf (out, settle, out.size()), inRms = rmsOf (phrase, settle, phrase.size());
        std::cout << "         phrase: " << juce::String (f, 1) << " Hz, steepest step in " << juce::String (inStep, 3) << " / out " << juce::String (outStep, 3)
                  << ", level " << juce::String (20.0 * std::log10 (shiftedRms / inRms), 1) << " dB, " << juce::String (100.0 * secs / 3.0, 2) << " % of real time\n";
        CHECK (std::abs (1200.f * std::log2 (f / (float) (hz * 1.122))) < 15.f, "syllables are shifted (" + juce::String (f, 1) + " Hz)");
        CHECK (outStep < 1.6f * inStep + 0.02f, "no clicks where voiced and unvoiced meet (steepest step " + juce::String (outStep, 3) + " vs " + juce::String (inStep, 3) + " in the input)");
        CHECK (secs < 0.6, "engine cost: " + juce::String (100.0 * secs / 3.0, 2) + " % of real time for a stereo voice");

        // breathy: 12 dB signal-to-noise
        fs.reset();
        auto breathy = makeVoice (sr, 233.0, n, 25.0);
        const float nz = (float) (rmsOf (breathy, 0, breathy.size()) * 0.25 * std::sqrt (3.0));
        for (auto& x : breathy) x += nz * (rng.nextFloat() * 2.f - 1.f);
        const auto bo = runFormantShifter (fs, breathy, 0.944f, 1.f, (float) (sr / 233.0));
        const float fb = measurePitch (bo, sr, (int) settle);
        CHECK (fs.isTracking() && std::abs (1200.f * std::log2 (fb / (233.f * 0.944f))) < 15.f, "breathy voice (12 dB SNR) stays tracked and lands on " + juce::String (fb, 1) + " Hz");
    }

    // 6d. legato jump with the real detector, and no detector at all
    {
        fs.reset();
        VoiceSynth v (sr); std::vector<float> legato ((size_t) n);
        const size_t jump = (size_t) (1.5 * sr);
        for (size_t i = 0; i < legato.size(); ++i) legato[i] = 0.8f * v.next (i < jump ? 196.0 : 277.2);
        dsp::PitchDetector det; det.prepare (sr);
        std::vector<float> out (legato.size()); int lost = 0;
        fs.setPitchRatio (1.f); fs.setFormantRatio (1.f);
        for (size_t i = 0; i < legato.size(); ++i)
        {
            det.push (legato[i]);
            if (det.hasNewEstimate()) { const bool vo = det.frequencyHz() > 0.f && det.confidence() > 0.55f; fs.setPeriodHint (vo ? (float) sr / det.frequencyHz() : 0.f, vo); }
            float fr[2] { legato[i], legato[i] }; fs.processFrame (fr, fr, 2); out[i] = fr[0];
            if (i > jump && ! fs.isTracking()) ++lost;
        }
        float err = 0.f; for (size_t i = settle; i < out.size(); ++i) err = juce::jmax (err, std::abs (out[i] - legato[i - (size_t) L]));
        CHECK (lost < 1200 && err < 1.0e-3f && std::abs (fs.trackedPeriod() - (float) (sr / 277.2)) < 2.f,
               "a 6-semitone legato jump is picked up again within " + juce::String (lost) + " samples, seamlessly at unity (max error " + juce::String (err, 6) + ")");

        fs.reset();
        const auto voice = makeVoice (sr, 174.6, n);
        const auto so = runFormantShifter (fs, voice, 1.26f, 1.f, 0.f);       // the detector never says "voiced"
        const float f = measurePitch (so, sr, (int) settle);
        CHECK (std::abs (1200.f * std::log2 (f / (174.6f * 1.26f))) < 12.f, "transpose still applies when the detector is unsure (" + juce::String (f, 1) + " Hz)");
    }

    // 6e. unity stays exact on very low notes, where the next mark is analysed late
    {
        for (double hz : { 73.4, 65.4, 55.0 })
        {
            dsp::FormantShifter low; low.prepare (sr, 2);
            const auto voice = makeVoice (sr, hz, n);
            const auto out = runFormantShifter (low, voice, 1.f, 1.f, (float) (sr / hz));
            float err = 0.f; for (size_t i = settle; i < out.size(); ++i) err = juce::jmax (err, std::abs (out[i] - voice[i - (size_t) L]));
            CHECK (err < 1.0e-4f, juce::String (hz, 1) + " Hz at unity is the input itself (max error " + juce::String (err, 7) + ")");
        }
    }

    // 6f. cost while the detector says voiced but nothing repeats (a vowel turning into an 's'), at 192 kHz
    {
        const double hi = 192000.0;
        dsp::FormantShifter s; s.prepare (hi, 2);
        juce::Random rng (9);
        s.setPitchRatio (1.06f); s.setFormantRatio (1.f); s.setPeriodHint ((float) (hi / 180.0), true);
        const auto t0 = juce::Time::getHighResolutionTicks();
        for (int i = 0; i < (int) hi; ++i) { float fr[2] { 0.3f * (rng.nextFloat() * 2.f - 1.f), 0.f }; fr[1] = fr[0]; s.processFrame (fr, fr, 2); }
        const double secs = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
        // count the expensive retries rather than time them (shared CI machines vary): one per ~0.7 ms, not one per 32 samples
        CHECK (s.hintedStartAttempts() <= 1600, "voiced hint on noise at 192 kHz: " + juce::String (s.hintedStartAttempts()) + " lock attempts per second ("
               + juce::String (100.0 * secs, 1) + " % of real time here)");
    }

    // 7. nothing breaks it: every sample rate, wild settings, silence, clicks, DC, noise
    {
        bool finite = true; float peak = 0.f;
        for (double rate : { 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            dsp::FormantShifter s; s.prepare (rate, 2);
            VoiceSynth v (rate); juce::Random rng (11);
            float ratio = 1.f, hz = 160.f;
            for (int i = 0; i < (int) (2.5 * rate); ++i)
            {
                if ((i & 255) == 0)
                {
                    ratio = juce::jlimit (0.3f, 3.f, ratio * (0.9f + 0.2f * rng.nextFloat()));
                    hz = juce::jlimit (45.f, 1300.f, hz * (0.93f + 0.14f * rng.nextFloat()));
                    s.setPitchRatio (ratio); s.setFormantRatio (0.4f + 1.8f * rng.nextFloat());
                    const int mode = rng.nextInt (6);
                    s.setPeriodHint (mode == 0 ? 0.f : mode == 1 ? (float) rate : mode == 2 ? 3.f : (float) (rate / hz) * (mode == 3 ? 2.f : 1.f), mode != 0);
                }
                const int seg = (i / (int) (0.11 * rate)) % 6;
                float x = seg == 0 ? 0.f : seg == 1 ? 0.5f * (rng.nextFloat() * 2.f - 1.f) : seg == 2 ? ((i % 997) == 0 ? 1.f : 0.f) : seg == 3 ? 0.7f : v.next (hz);
                float frame[2] { x, -0.5f * x };
                s.processFrame (frame, frame, 2);
                if (! std::isfinite (frame[0]) || ! std::isfinite (frame[1])) finite = false;
                peak = juce::jmax (peak, std::abs (frame[0]), std::abs (frame[1]));
            }
        }
        CHECK (finite && peak < 6.f, "stress run stays finite and bounded at 22 k - 192 k (peak " + juce::String (peak, 2) + ")");
    }
}

static void testRegistry (VocalystProcessor& p)
{
    std::cout << "Registry\n";
    CHECK (allModules().size() == 29, "29 effect modules registered");
    std::set<juce::String> keys;
    for (auto& m : allModules()) keys.insert (m.key);
    CHECK (keys.size() == 29, "module keys are unique");
    bool presetsOk = true; int presetCount = 0;
    for (auto& m : allModules()) for (auto& mp : m.presets) { ++presetCount; for (auto& kv : mp.values) if (p.apvts.getParameter (paramId (m.id, kv.first)) == nullptr) { presetsOk = false; std::cout << "    bad module preset value " << m.key << "/" << kv.first << "\n"; } }
    CHECK (presetsOk && presetCount > 60, "per-module presets reference valid parameters (" + juce::String (presetCount) + " presets)");
    bool ordered = true;
    for (int i = 0; i < kNumModules; ++i) if ((int) allModules()[(size_t) i].id != i) ordered = false;
    CHECK (ordered, "registry order matches ModuleId enum");
    bool allFound = true;
    int count = 0;
    for (auto& m : allModules())
    {
        if (p.apvts.getParameter (enableId (m.id)) == nullptr) allFound = false;
        for (auto& ps : m.params) { ++count; if (p.apvts.getParameter (paramId (m.id, ps.key)) == nullptr) { allFound = false; std::cout << "    missing " << paramId (m.id, ps.key) << "\n"; } }
    }
    CHECK (allFound, "every module parameter exists in the APVTS (" + juce::String (count) + " params)");
}

static void testPresets (VocalystProcessor& p)
{
    std::cout << "Presets\n";
    auto& f = presets::factory();
    CHECK (f.size() == 99, "99 factory presets: 3 init + 59 main + 37 ad-lib (" + juce::String ((int) f.size()) + ")");
    CHECK (presets::count (false) == 62, "62 main vocal presets incl. 3 Init");
    CHECK (f[0].name == "Init - Empty" && f[0].chain.empty(), "Init - Empty is first and has no modules");
    CHECK (f[1].name == "Init - Clean Chain" && f[1].chain.size() == 7, "Init - Clean Chain has 7 hygiene modules");
    CHECK (f[2].name == "Init - Full Chain" && f[2].chain.size() == 15, "Init - Full Chain has 15 neutral modules");
    CHECK (presets::count (true) == 37, "37 ad-lib presets");
    bool idsOk = true, chainOk = true, namesOk = true;
    std::set<juce::String> names;
    for (auto& pr : f)
    {
        if (! names.insert (pr.name).second) namesOk = false;
        if (pr.chain.empty() && pr.genre != "Init") chainOk = false;
        for (auto& c : pr.chain) if (findModuleByKey (c) == nullptr) chainOk = false;
        for (auto& kv : pr.values) if (p.apvts.getParameter (kv.first) == nullptr) { idsOk = false; std::cout << "    bad id " << kv.first << " in " << pr.name << "\n"; }
    }
    CHECK (namesOk, "preset names are unique");
    CHECK (chainOk, "preset chains reference valid modules");
    CHECK (idsOk, "preset values reference valid parameters");
    CHECK (presets::genres (false).contains ("Pop") && presets::genres (false).contains ("Rage"), "genre list includes Pop and Rage");

    // load every preset: chain order and values applied
    bool loadOk = true;
    for (int i = 0; i < (int) f.size(); ++i)
    {
        p.loadFactoryPreset (i);
        if (p.getChainOrder().size() != f[(size_t) i].chain.size()) loadOk = false;
        if (p.getCurrentPresetName() != f[(size_t) i].name) loadOk = false;
    }
    CHECK (loadOk, "all presets load with the expected chain length");
    p.loadFactoryPreset (presets::indexOf ("Pop - Radio Ready"));
    CHECK (std::abs (p.apvts.getRawParameterValue ("tune_speed")->load() - 30.f) < 0.01f, "preset value applied (Pop tune speed = 30 ms)");

    // JSON round trip
    auto cap = p.captureCurrentPreset ("RT", "Test", "d", "me", false);
    bool ok = false;
    auto back = Preset::fromJsonString (cap.toJsonString(), &ok);
    CHECK (ok && back.chain == cap.chain && back.values.size() == cap.values.size(), "preset JSON round trip");
}

static void testChainStability (VocalystProcessor& p)
{
    std::cout << "DSP stability (all 29 modules active)\n";
    const double sr = 44100.0; const int block = 512;
    p.prepareToPlay (sr, block);
    std::vector<ModuleId> all;
    for (int i = 0; i < kNumModules; ++i) all.push_back ((ModuleId) i);
    p.setChainOrder (all);
    for (auto id : all) p.apvts.getParameter (enableId (id))->setValueNotifyingHost (1.f);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    juce::Random rng (1);
    double phase = 0.0;
    bool finite = true; float energy = 0.f;
    for (int b = 0; b < 200; ++b)
    {
        fillSine (buf, 220.0, sr, phase, 0.3f);
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < block; ++i) buf.getWritePointer (ch)[i] += 0.05f * (rng.nextFloat() * 2.f - 1.f);
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < block; ++i) { const float v = buf.getReadPointer (ch)[i]; if (! std::isfinite (v)) finite = false; if (b > 50) energy += v * v; }
    }
    CHECK (finite, "output is finite");
    CHECK (energy > 1.0e-3f, "output carries signal");
    CHECK (p.currentLatencySamples() > 0.f, "latency reported while Tune is active (" + juce::String ((int) p.currentLatencySamples()) + " smp)");

    // silence in -> (near) silence out
    p.prepareToPlay (sr, block);
    float maxOut = 0.f;
    for (int b = 0; b < 100; ++b)
    {
        buf.clear();
        p.processBlock (buf, midi);
        if (b > 60) maxOut = juce::jmax (maxOut, buf.getMagnitude (0, block));
    }
    CHECK (maxOut < 1.0e-3f, "silence stays silent (" + juce::String (maxOut, 6) + ")");
}

static void testEachModule (VocalystProcessor& p)
{
    std::cout << "Each module alone passes signal\n";
    {
        const double sr = 44100.0; const int block = 512;
        // pop filter: a low thump gets attenuated, steady voice-range tone passes
        p.prepareToPlay (sr, block);
        p.setChainOrder ({ ModuleId::PopFilter });
        p.apvts.getParameter (enableId (ModuleId::PopFilter))->setValueNotifyingHost (1.f);
        juce::AudioBuffer<float> tb (2, block); juce::MidiBuffer mb; double ph = 0.0;
        for (int b = 0; b < 60; ++b) { fillSine (tb, 300.0, sr, ph, 0.2f); p.processBlock (tb, mb); }
        float thumpIn = 0.f, thumpOut = 0.f;
        for (int b = 0; b < 6; ++b)
        {
            for (int i = 0; i < block; ++i) { const float v = 0.2f * (float) std::sin (ph) + 0.6f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 50.0 * (b * block + i) / sr); ph += 2.0 * juce::MathConstants<double>::pi * 300.0 / sr; tb.setSample (0, i, v); tb.setSample (1, i, v); thumpIn += v * v; }
            p.processBlock (tb, mb);
            for (int i = 0; i < block; ++i) thumpOut += tb.getSample (0, i) * tb.getSample (0, i);
        }
        CHECK (thumpOut < thumpIn * 0.5f, "pop filter attenuates a 50 Hz thump (" + juce::String (10.f * std::log10 (thumpOut / thumpIn), 1) + " dB)");
    }
    const double sr = 44100.0; const int block = 512;
    bool allOk = true;
    for (int id = 0; id < kNumModules; ++id)
    {
        p.prepareToPlay (sr, block);
        p.setChainOrder ({ (ModuleId) id });
        p.apvts.getParameter (enableId ((ModuleId) id))->setValueNotifyingHost (1.f);
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        juce::Random rng (3);
        double phase = 0.0;
        float energy = 0.f; bool finite = true;
        for (int b = 0; b < 120; ++b)
        {
            fillSine (buf, 220.0, sr, phase, 0.3f);
            for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < block; ++i) buf.getWritePointer (ch)[i] += 0.02f * (rng.nextFloat() * 2.f - 1.f);
            p.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < block; ++i) { const float v = buf.getReadPointer (ch)[i]; if (! std::isfinite (v)) finite = false; if (b > 40) energy += v * v; }
        }
        const float rms = std::sqrt (energy / (80.f * block * 2.f));
        const bool ok = finite && rms > 0.01f && rms < 1.5f;
        if (! ok) { allOk = false; std::cout << "    " << moduleSpec ((ModuleId) id).name << " rms=" << rms << " finite=" << finite << "\n"; }
    }
    CHECK (allOk, "all 29 modules produce finite, non-silent output on their own");
}

static void testPitchDetector()
{
    std::cout << "Pitch detector\n";
    const double sr = 44100.0;
    std::vector<float> sig ((size_t) sr * 2);
    double phase = 0.0;
    for (auto& v : sig) { v = 0.3f * (float) (2.0 * (phase / (2.0 * juce::MathConstants<double>::pi)) - 1.0); phase += 2.0 * juce::MathConstants<double>::pi * 220.0 / sr; if (phase > 2.0 * juce::MathConstants<double>::pi) phase -= 2.0 * juce::MathConstants<double>::pi; }
    const float f = measurePitch (sig, sr, 4410);
    CHECK (std::abs (f - 220.f) < 2.5f, "220 Hz sawtooth detected as " + juce::String (f, 2) + " Hz");

    std::vector<float> hi ((size_t) sr);
    phase = 0.0;
    for (auto& v : hi) { v = 0.3f * (float) std::sin (phase); phase += 2.0 * juce::MathConstants<double>::pi * 660.0 / sr; }
    const float f2 = measurePitch (hi, sr, 4410);
    CHECK (std::abs (f2 - 660.f) < 7.f, "660 Hz sine detected as " + juce::String (f2, 2) + " Hz");
}

static void testTune (VocalystProcessor& p)
{
    std::cout << "Tune (pitch correction)\n";
    const double sr = 44100.0; const int block = 256;
    p.prepareToPlay (sr, block);
    p.setChainOrder ({ ModuleId::Tune });
    p.apvts.getParameter ("tune_on")->setValueNotifyingHost (1.f);
    p.apvts.getParameter ("tune_amount")->setValueNotifyingHost (1.f);
    p.apvts.getParameter ("tune_speed")->setValueNotifyingHost (0.f);
    p.apvts.getParameter (ids::scale)->setValueNotifyingHost (0.f); // chromatic
    p.apvts.getParameter (ids::mix)->setValueNotifyingHost (1.f);

    // 226 Hz is 46 cents above A3 (220 Hz): expect the output to land on 220 Hz
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    std::vector<float> out;
    double phase = 0.0;
    for (int b = 0; b < 400; ++b)
    {
        fillSine (buf, 226.0, sr, phase, 0.4f);
        p.processBlock (buf, midi);
        for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]);
    }
    const float f = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (f - 220.f) < 2.0f, "226 Hz input corrected to " + juce::String (f, 2) + " Hz (target 220)");

    // amount 0 -> untouched
    p.apvts.getParameter ("tune_amount")->setValueNotifyingHost (0.f);
    out.clear();
    for (int b = 0; b < 400; ++b)
    {
        fillSine (buf, 226.0, sr, phase, 0.4f);
        p.processBlock (buf, midi);
        for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]);
    }
    const float f0 = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (f0 - 226.f) < 2.0f, "amount 0 % leaves pitch at " + juce::String (f0, 2) + " Hz");
    p.apvts.getParameter ("tune_amount")->setValueNotifyingHost (1.f);
}

static void testKeyDetector()
{
    std::cout << "Key detector\n";
    const double sr = 44100.0;
    KeyDetector det;
    det.prepare (sr);
    // C major progression: C - F - G - C triads (with a couple of harmonics each), 1 s per chord
    const int chords[4][3] = { { 60, 64, 67 }, { 65, 69, 72 }, { 67, 71, 74 }, { 60, 64, 67 } };
    std::vector<float> sig;
    for (auto& ch : chords)
    {
        for (int i = 0; i < (int) sr; ++i)
        {
            float v = 0.f;
            for (int n : ch)
            {
                const double f = 440.0 * std::pow (2.0, (n - 69) / 12.0);
                v += 0.15f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * f * i / sr);
                v += 0.05f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 2.0 * f * i / sr);
            }
            sig.push_back (v);
        }
    }
    det.push (sig.data(), (int) sig.size());
    auto r = det.estimate();
    CHECK (r.valid, "estimate available after 4 s");
    CHECK (r.key == 0 && r.scale == scales::Major, "C major progression detected as " + scales::keyName (r.key, r.scale) + " (" + juce::String ((int) (r.confidence * 100)) + "%)");

    // A minor: Am - Dm - E - Am
    det.reset();
    const int minor[4][3] = { { 57, 60, 64 }, { 62, 65, 69 }, { 64, 68, 71 }, { 57, 60, 64 } };
    sig.clear();
    for (auto& ch : minor)
        for (int i = 0; i < (int) sr; ++i)
        {
            float v = 0.f;
            for (int n : ch) { const double f = 440.0 * std::pow (2.0, (n - 69) / 12.0); v += 0.15f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * f * i / sr); }
            sig.push_back (v);
        }
    det.push (sig.data(), (int) sig.size());
    r = det.estimate();
    CHECK (r.valid && r.key == 9 && r.scale == scales::Minor, "A minor progression detected as " + scales::keyName (r.key, r.scale));

    // shared key bridge
    CHECK (sharedkey::write (9, scales::Minor, 0.8f, "test"), "shared key file written");
    auto info = sharedkey::read();
    CHECK (info.valid && info.key == 9 && info.scale == scales::Minor, "shared key file read back");
}

static void testScales()
{
    std::cout << "Scales\n";
    CHECK (scales::nearestScaleNote (60.4f, 0, scales::Major) == 60, "60.4 -> C in C major");
    CHECK (scales::nearestScaleNote (61.0f, 0, scales::Major) == 60 || scales::nearestScaleNote (61.0f, 0, scales::Major) == 62, "C# snaps to a C major note");
    CHECK (scales::nearestScaleNote (61.0f, 0, scales::Chromatic) == 61, "chromatic keeps C#");
    CHECK (scales::nearestScaleNote (63.4f, 9, scales::Minor) == 64, "63.4 in A minor -> E");
}

static void testAnalyzer (VocalystProcessor& p)
{
    std::cout << "Analyzer\n";
    const double sr = 44100.0; const int block = 512;
    p.prepareToPlay (sr, block);
    p.analyzer().reset();
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    juce::Random rng (7);
    double phase = 0.0;
    for (int b = 0; b < 200; ++b)
    {
        fillSine (buf, 200.0, sr, phase, 0.2f);
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < block; ++i) buf.getWritePointer (ch)[i] += 0.1f * (rng.nextFloat() * 2.f - 1.f);
        p.processBlock (buf, midi);
    }
    auto st = p.analyzer().snapshot();
    CHECK (st.valid, "stats valid after ~2 s of audio");
    auto sug = VocalAnalyzer::suggest (st);
    CHECK (sug.size() >= 3, juce::String ((int) sug.size()) + " suggestions produced");
    const auto before = p.getChainOrder().size();
    p.setChainOrder ({ ModuleId::Tune, ModuleId::Limiter });
    p.applySuggestions (sug);
    CHECK (p.isInChain (ModuleId::LowCut) && p.isInChain (ModuleId::Compressor), "suggestions add missing modules to the chain");
    CHECK (p.getChainOrder().back() == ModuleId::Limiter, "limiter stays last after applying suggestions");
    juce::ignoreUnused (before);
}

static void testNewFeatures (VocalystProcessor& p)
{
    std::cout << "Analyzer gating, note mask, bypass, loudness match, MIDI\n";
    const double sr = 44100.0; const int block = 512;
    p.prepareToPlay (sr, block);
    p.setChainOrder ({ ModuleId::Tune });
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;

    // analyzer must not count silence
    p.analyzer().reset();
    for (int b = 0; b < 100; ++b) { buf.clear(); p.processBlock (buf, midi); }
    CHECK (p.analyzer().snapshot().seconds < 0.01f, "silence adds no analysed seconds");
    double phase = 0.0;
    for (int b = 0; b < 100; ++b) { fillSine (buf, 220.0, sr, phase, 0.3f); p.processBlock (buf, midi); }
    const float secs = p.analyzer().snapshot().seconds;
    CHECK (secs > 0.9f && secs < 1.4f, "signal adds analysed seconds (" + juce::String (secs, 2) + " s)");

    // custom note mask: only A allowed -> 233 Hz (A#3) is pulled down to 220 Hz
    p.apvts.getParameter ("tune_on")->setValueNotifyingHost (1.f);
    p.apvts.getParameter ("tune_amount")->setValueNotifyingHost (1.f);
    p.apvts.getParameter ("tune_speed")->setValueNotifyingHost (0.f);
    p.setNoteMask (1 << 9);
    CHECK (p.getNoteMask() == (1 << 9), "note mask stored in parameters");
    std::vector<float> out;
    for (int b = 0; b < 400; ++b) { fillSine (buf, 233.08, sr, phase, 0.4f); p.processBlock (buf, midi); for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]); }
    const float f = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (f - 220.f) < 2.5f, "mask {A}: 233 Hz corrected to " + juce::String (f, 2) + " Hz");
    p.setKey (0, scales::Chromatic);
    CHECK (p.getNoteMask() == 0xFFF, "selecting a scale rebuilds the mask");

    // transpose +12 moves a 220 Hz note to 440 Hz
    p.apvts.getParameter ("tune_transpose")->setValueNotifyingHost (p.apvts.getParameter ("tune_transpose")->convertTo0to1 (12.f));
    out.clear();
    {
        VoiceSynth voice (sr);   // a pure tone has no spectral envelope above itself, so use a voice-like signal
        for (int b = 0; b < 400; ++b)
        {
            for (int i = 0; i < block; ++i) { const float v = 0.8f * voice.next (220.0); buf.setSample (0, i, v); buf.setSample (1, i, v); }
            p.processBlock (buf, midi);
            for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]);
        }
    }
    const float ft = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (ft - 440.f) < 6.f, "transpose +12: 220 Hz -> " + juce::String (ft, 1) + " Hz");
    p.apvts.getParameter ("tune_transpose")->setValueNotifyingHost (p.apvts.getParameter ("tune_transpose")->convertTo0to1 (0.f));

    // MIDI held notes are tracked
    midi.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 100), 0);
    buf.clear(); p.processBlock (buf, midi); midi.clear();
    CHECK (p.heldMidiMask() == (1 << 9), "held MIDI note A reported in the MIDI mask");
    midi.addEvent (juce::MidiMessage::noteOff (1, 69), 0);
    p.processBlock (buf, midi); midi.clear();
    CHECK (p.heldMidiMask() == 0, "note off clears the MIDI mask");

    // bypass passes the input through untouched (no latency when Tune is off)
    p.setChainOrder ({ ModuleId::Compressor });
    p.prepareToPlay (sr, block);
    p.apvts.getParameter ("comp_makeup")->setValueNotifyingHost (p.apvts.getParameter ("comp_makeup")->convertTo0to1 (12.f));
    p.apvts.getParameter (ids::bypass)->setValueNotifyingHost (1.f);
    float maxDiff = 0.f;
    for (int b = 0; b < 50; ++b)
    {
        fillSine (buf, 220.0, sr, phase, 0.3f);
        juce::AudioBuffer<float> copy; copy.makeCopyOf (buf);
        p.processBlock (buf, midi);
        if (b > 10) for (int i = 0; i < block; ++i) maxDiff = juce::jmax (maxDiff, std::abs (buf.getReadPointer (0)[i] - copy.getReadPointer (0)[i]));
    }
    CHECK (maxDiff < 1.0e-4f, "bypass passes the input through (max diff " + juce::String (maxDiff, 6) + ")");
    p.apvts.getParameter (ids::bypass)->setValueNotifyingHost (0.f);

    // loudness match pulls a +12 dB chain back to the input level
    p.apvts.getParameter (ids::match)->setValueNotifyingHost (1.f);
    float inRms = 0.f, outRms = 0.f;
    for (int b = 0; b < 400; ++b)
    {
        fillSine (buf, 220.0, sr, phase, 0.3f);
        p.processBlock (buf, midi);
        if (b > 300) { inRms += 0.3f * 0.3f * 0.5f; outRms += buf.getRMSLevel (0, 0, block) * buf.getRMSLevel (0, 0, block); }
    }
    const float diffDb = 10.f * std::log10 (outRms / inRms);
    CHECK (std::abs (diffDb) < 1.5f, "loudness match keeps output within 1.5 dB of input (" + juce::String (diffDb, 2) + " dB)");
    p.apvts.getParameter (ids::match)->setValueNotifyingHost (0.f);
    p.apvts.getParameter ("comp_makeup")->setValueNotifyingHost (p.apvts.getParameter ("comp_makeup")->getDefaultValue());

    // meters produce a spectrum
    MeterEngine::Snapshot snap;
    p.meters().getSnapshot (snap);
    CHECK (snap.valid && snap.outDb[(size_t) std::lround (220.0 * MeterEngine::fftSize / sr)] > -30.f, "spectrum analyzer shows the 220 Hz tone");
}

static void testWetDryAndLatency (VocalystProcessor& p)
{
    std::cout << "100 % wet, Dry/Wet, latency\n";
    const double sr = 44100.0; const int block = 512;
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    double phase = 0.0;
    auto setParam = [&p] (const char* id, float v) { auto* prm = p.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };

    // 1) a gate closed hard above the signal must silence the output: any dry leak would show up here
    p.setChainOrder ({ ModuleId::Gate });
    p.prepareToPlay (sr, block);
    setParam (ids::mix, 100.f);
    setParam ("gate_thresh", -6.f); setParam ("gate_range", -80.f); setParam ("gate_release", 5.f);
    float inRms = 0.f, outRms = 0.f;
    for (int b = 0; b < 200; ++b)
    {
        fillSine (buf, 220.0, sr, phase, 0.05f);   // -26 dBFS, well under the -6 dB threshold
        const float ir = buf.getRMSLevel (0, 0, block);
        p.processBlock (buf, midi);
        if (b > 100) { inRms += ir * ir; outRms += buf.getRMSLevel (0, 0, block) * buf.getRMSLevel (0, 0, block); }
    }
    const float leakDb = 10.f * std::log10 (juce::jmax (1.0e-12f, outRms) / inRms);
    CHECK (leakDb < -60.f, "100 % wet: closed gate leaves no dry signal (" + juce::String (leakDb, 1) + " dB)");

    // 2) Dry/Wet at 0 % is the dry signal, 50 % is half way
    setParam (ids::mix, 0.f);
    for (int b = 0; b < 20; ++b) { fillSine (buf, 220.0, sr, phase, 0.05f); p.processBlock (buf, midi); }
    float maxDiff = 0.f;
    for (int b = 0; b < 20; ++b)
    {
        fillSine (buf, 220.0, sr, phase, 0.05f);
        juce::AudioBuffer<float> copy; copy.makeCopyOf (buf);
        p.processBlock (buf, midi);
        for (int i = 0; i < block; ++i) maxDiff = juce::jmax (maxDiff, std::abs (buf.getReadPointer (1)[i] - copy.getReadPointer (1)[i]));
    }
    CHECK (maxDiff < 1.0e-4f, "Dry/Wet 0 %: output is the dry input (max diff " + juce::String (maxDiff, 6) + ")");
    setParam (ids::mix, 50.f);
    for (int b = 0; b < 20; ++b) { fillSine (buf, 220.0, sr, phase, 0.05f); p.processBlock (buf, midi); }
    float halfIn = 0.f, halfOut = 0.f;
    for (int b = 0; b < 20; ++b) { fillSine (buf, 220.0, sr, phase, 0.05f); halfIn += buf.getRMSLevel (0, 0, block); p.processBlock (buf, midi); halfOut += buf.getRMSLevel (0, 0, block); }
    CHECK (std::abs (halfOut / halfIn - 0.5f) < 0.03f, "Dry/Wet 50 %: output is half dry (ratio " + juce::String (halfOut / halfIn, 3) + ")");
    setParam (ids::mix, 100.f);
    CHECK (std::abs (p.apvts.getParameter (ids::mix)->getDefaultValue() - 1.f) < 1.0e-6f, "Dry/Wet defaults to 100 % wet");

    // 3) the reported latency must equal the delay Tune really adds, at every pitch
    p.setChainOrder ({ ModuleId::Tune });
    p.prepareToPlay (sr, block);
    setParam ("tune_on", 1.f); setParam ("tune_amount", 0.f); setParam ("tune_vibrato", 100.f); setParam ("tune_transpose", 0.f);
    bool latencyOk = true;
    juce::String report;
    for (double hz : { 82.4, 110.0, 130.8, 196.0, 261.6, 392.0, 523.3 })
    {
        p.prepareToPlay (sr, block);
        std::vector<float> in, out;
        for (int b = 0; b < 520; ++b)   // 6 s: the correlation window below reads 2 s .. 5 s
        {
            // short tone bursts so the cross-correlation has a clear peak
            fillSine (buf, hz, sr, phase, 0.4f);
            for (int i = 0; i < block; ++i) { const int t = b * block + i; const float env = ((t / 4410) % 2) == 0 ? 1.f : 0.f; for (int ch = 0; ch < 2; ++ch) buf.getWritePointer (ch)[i] *= env; }
            for (int i = 0; i < block; ++i) in.push_back (buf.getReadPointer (0)[i]);
            p.processBlock (buf, midi);
            for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]);
        }
        const int reported = (int) p.currentLatencySamples();
        const int start = (int) sr * 2, len = (int) sr * 3;   // after the window has settled on the pitch
        jassert (start + len <= (int) out.size());
        int bestLag = -1; double best = -1.0;
        for (int lag = 0; lag < 4000; ++lag)
        {
            double c = 0.0;
            for (int i = start; i < start + len; ++i) c += (double) out[(size_t) i] * in[(size_t) (i - lag)];
            if (c > best) { best = c; bestLag = lag; }
        }
        report += juce::String ((int) hz) + "Hz:" + juce::String (bestLag) + "/" + juce::String (reported) + " ";
        if (std::abs (bestLag - reported) > 2) latencyOk = false;
    }
    CHECK (latencyOk, "Tune: measured delay == reported latency at every pitch (" + report.trim() + ")");

    // 4) a partial Dry/Wet blend with a latent chain is a true parallel mix: the dry side is delayed too
    setParam (ids::mix, 50.f);
    {
        p.prepareToPlay (sr, block);
        std::vector<float> in, out;
        juce::Random noise (42);   // noise has no self-correlation across lags, so lag 0 and the latency lag are distinct
        for (int b = 0; b < 520; ++b)
        {
            for (int i = 0; i < block; ++i) { const float v = 0.3f * (noise.nextFloat() * 2.f - 1.f); for (int ch = 0; ch < 2; ++ch) buf.getWritePointer (ch)[i] = v; }
            for (int i = 0; i < block; ++i) in.push_back (buf.getReadPointer (0)[i]);
            p.processBlock (buf, midi);
            for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]);
        }
        const int start = (int) sr * 2, len = (int) sr * 3;
        jassert (start + len <= (int) out.size());
        auto corrAt = [&] (int lag) { double c = 0.0; for (int i = start; i < start + len; ++i) c += (double) out[(size_t) i] * in[(size_t) (i - lag)]; return c; };
        double inPow = 0.0; for (int i = start; i < start + len; ++i) inPow += (double) in[(size_t) i] * in[(size_t) i];
        const double atLatency = corrAt ((int) p.currentLatencySamples()) / inPow, atZero = corrAt (0) / inPow;
        CHECK (atLatency > 0.9 && atZero < 0.2, "Dry/Wet 50 % with Tune: dry is time-aligned, no slapback (aligned " + juce::String (atLatency, 2) + ", undelayed " + juce::String (atZero, 2) + ")");
    }
    setParam (ids::mix, 100.f);

    // 5) an on-pitch note settles at unity without a pitch chirp (period jitter stays tiny)
    setParam ("tune_amount", 100.f); setParam ("tune_speed", 10.f);
    p.setKey (0, scales::Chromatic);
    {
        p.prepareToPlay (sr, block);
        std::vector<float> out;
        // 1.5 s slightly sharp (shifter moves off its parked position), then 2.5 s exactly on pitch
        for (int b = 0; b < 350; ++b)
        {
            fillSine (buf, b < 130 ? 226.0 : 220.0, sr, phase, 0.4f);
            p.processBlock (buf, midi);
            for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]);
        }
        // zero-crossing periods over the last 1.5 s
        std::vector<int> crossings;
        for (int i = (int) out.size() - (int) (1.5 * sr); i + 1 < (int) out.size(); ++i)
            if (out[(size_t) i] <= 0.f && out[(size_t) i + 1] > 0.f) crossings.push_back (i);
        double worst = 0.0;
        const double nominal = sr / 220.0;
        for (size_t k = 1; k < crossings.size(); ++k) worst = juce::jmax (worst, std::abs ((double) (crossings[k] - crossings[k - 1]) / nominal - 1.0));
        CHECK (crossings.size() > 200 && worst < 0.02, "Tune at unity: no chirp while parking (worst period deviation " + juce::String (worst * 100.0, 2) + " %)");
    }
    setParam ("tune_speed", 25.f);
}

static void testLiveMode (VocalystProcessor& p)
{
    std::cout << "Live mode (zero latency tuning)\n";
    const double sr = 44100.0; const int block = 512;
    auto setParam = [&p] (const char* id, float v) { auto* prm = p.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };

    // --- shifter alone: delay stays inside one period and eases to zero at unity
    {
        dsp::PitchShifter sh;
        sh.prepare (sr, 1);
        sh.setLiveMode (true);
        const float period = (float) (sr / 220.0);
        sh.setPeriodHint (period);
        juce::Random noise (3);
        std::vector<float> in, out;
        float worst = 0.f;
        auto run = [&] (float ratio, int samples)
        {
            sh.setRatio (ratio);
            for (int i = 0; i < samples; ++i)
            {
                const float x = 0.3f * (noise.nextFloat() * 2.f - 1.f); float y = x; sh.processFrame (&x, &y, 1); in.push_back (x); out.push_back (y);
                worst = juce::jmax (worst, sh.currentDelaySamples());
            }
        };
        run (1.0594f, (int) sr * 2);   // up a semitone
        run (0.9439f, (int) sr * 2);   // down a semitone
        run (1.f, (int) sr * 3);       // unity
        CHECK (worst <= period * 1.3f, "live shifter: delay stays within 1.3 periods while correcting (max " + juce::String (worst, 1) + " of " + juce::String ((int) period) + " samples)");
        // at unity the tap eases to the front of the line: cross-correlate the settled tail (constant delay, so this is exact)
        auto lagAt = [&] (int from, int len, int maxLag)
        {
            int best = -1; double bestC = -1.0;
            for (int lag = 0; lag <= maxLag; ++lag)
            {
                double c = 0.0;
                for (int i = from; i < from + len; ++i) c += (double) out[(size_t) i] * in[(size_t) (i - lag)];
                if (c > bestC) { bestC = c; best = lag; }
            }
            return best;
        };
        const int settled = lagAt ((int) sr * 7 - 4096, 2048, 600);
        CHECK (settled <= 3 && sh.currentDelaySamples() <= 3.f, "live shifter: delay eases to about zero at unity (" + juce::String (settled) + " samples)");
        CHECK (sh.latencySamples() == 0, "live shifter reports zero latency");
    }

    // --- shifter alone: a semitone shift on a tone is clean (pitch exact, level steady)
    {
        dsp::PitchShifter sh;
        sh.prepare (sr, 1);
        sh.setLiveMode (true);
        sh.setPeriodHint ((float) (sr / 220.0));
        sh.setRatio (1.0594631f);
        std::vector<float> out;
        double ph = 0.0;
        for (int i = 0; i < (int) sr * 3; ++i)
        {
            const float x = 0.4f * (float) std::sin (ph); ph += 2.0 * juce::MathConstants<double>::pi * 220.0 / sr;
            float y = x; sh.processFrame (&x, &y, 1); out.push_back (y);
        }
        const float f = measurePitch (out, sr, (int) sr);
        CHECK (std::abs (f - 233.08f) < 2.f, "live shifter: 220 Hz up a semitone -> " + juce::String (f, 2) + " Hz");
        float lo = 1.f, hi = 0.f;
        for (int b = (int) sr; b + block <= (int) out.size(); b += block)
        {
            float acc = 0.f; for (int i = b; i < b + block; ++i) acc += out[(size_t) i] * out[(size_t) i];
            const float rms = std::sqrt (acc / (float) block); lo = juce::jmin (lo, rms); hi = juce::jmax (hi, rms);
        }
        const float rippleDb = 20.f * std::log10 (hi / juce::jmax (1.0e-6f, lo));
        CHECK (rippleDb < 1.5f, "live shifter: steady level while splicing (ripple " + juce::String (rippleDb, 2) + " dB)");
    }

    // --- shifter alone: large upward shifts stay clean (no unity-pitch ghost from a pinned tap)
    auto spuriousDb = [&] (double hz, float ratio, float hintPeriod)
    {
        dsp::PitchShifter sh;
        sh.prepare (sr, 1);
        sh.setLiveMode (true);
        sh.setPeriodHint (hintPeriod);
        sh.setRatio (ratio);
        const int order = 16, N = 1 << order;
        std::vector<float> fft ((size_t) N * 2, 0.f);
        double ph = 0.0;
        for (int i = 0; i < (int) sr * 2 + N; ++i)
        {
            const float x = 0.4f * (float) std::sin (ph); ph += 2.0 * juce::MathConstants<double>::pi * hz / sr;
            float y = x; sh.processFrame (&x, &y, 1);
            const int k = i - (int) sr * 2;
            if (k >= 0) fft[(size_t) k] = y * (0.5f - 0.5f * (float) std::cos (2.0 * juce::MathConstants<double>::pi * k / (N - 1)));
        }
        juce::dsp::FFT engine (order);
        engine.performFrequencyOnlyForwardTransform (fft.data());
        const int target = (int) std::lround (hz * ratio * N / sr);
        float peak = 0.f, spur = 0.f;
        for (int k = 1; k < N / 2; ++k)
        {
            if (std::abs (k - target) <= 4) peak = juce::jmax (peak, fft[(size_t) k]);
            else spur = juce::jmax (spur, fft[(size_t) k]);
        }
        return 20.f * std::log10 (spur / juce::jmax (1.0e-9f, peak));
    };
    const float up7 = spuriousDb (220.0, 1.4983f, (float) (sr / 220.0));
    CHECK (up7 < -38.f, "live shifter: +7 semitones on 220 Hz keeps spurs below -38 dB (" + juce::String (up7, 1) + " dB)");
    const float up12 = spuriousDb (220.0, 2.f, (float) (sr / 220.0));
    CHECK (up12 < -35.f, "live shifter: one octave up keeps spurs below -35 dB (" + juce::String (up12, 1) + " dB)");
    const float soprano = spuriousDb (1000.0, 1.0594631f, (float) (sr / 1000.0));
    CHECK (soprano < -38.f, "live shifter: 1000 Hz voice shifts cleanly (" + juce::String (soprano, 1) + " dB spurs)");
    const float octaveWrong = spuriousDb (220.0, 1.0594631f, (float) (sr / 440.0));
    CHECK (octaveWrong < -35.f, "live shifter: an octave-high detector hint is rescued by the waveform search (" + juce::String (octaveWrong, 1) + " dB spurs)");

    // --- shifter alone: splices on noise do not dip (correlation-adaptive fade)
    {
        dsp::PitchShifter sh;
        sh.prepare (sr, 1);
        sh.setLiveMode (true);
        sh.setPeriodHint ((float) (sr / 220.0));
        sh.setRatio (1.0594631f);
        juce::Random noise (9);
        std::vector<float> out;
        for (int i = 0; i < (int) sr * 3; ++i) { const float x = 0.3f * (noise.nextFloat() * 2.f - 1.f); float y = x; sh.processFrame (&x, &y, 1); out.push_back (y); }
        float lo = 1.f, mean = 0.f; int count = 0;
        for (int b = (int) sr; b + 64 <= (int) out.size(); b += 64)
        {
            float acc = 0.f; for (int i = b; i < b + 64; ++i) acc += out[(size_t) i] * out[(size_t) i];
            const float rms = std::sqrt (acc / 64.f); lo = juce::jmin (lo, rms); mean += rms; ++count;
        }
        mean /= (float) count;
        const float dipDb = 20.f * std::log10 (lo / mean);
        CHECK (dipDb > -3.f, "live shifter: splices on noise dip less than 3 dB in 64-sample windows (" + juce::String (dipDb, 2) + " dB)");
    }

    // --- in the plugin: zero reported latency, correction still works, switching is smooth
    p.setChainOrder ({ ModuleId::Tune });
    p.prepareToPlay (sr, block);
    setParam ("tune_on", 1.f); setParam ("tune_amount", 100.f); setParam ("tune_speed", 10.f); setParam ("tune_transpose", 0.f);
    p.setKey (0, scales::Chromatic);
    setParam (ids::live, 1.f);
    juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; double phase = 0.0;
    std::vector<float> out;
    for (int b = 0; b < 400; ++b) { fillSine (buf, 226.0, sr, phase, 0.4f); p.processBlock (buf, midi); for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]); }
    CHECK (p.currentLatencySamples() == 0.f, "plugin reports 0 latency in live mode");
    const float f = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (f - 220.f) < 2.5f, "live mode: 226 Hz corrected to " + juce::String (f, 2) + " Hz");
    // switch back: a short dip, no click (max sample-to-sample jump stays small)
    setParam (ids::live, 0.f);
    float maxJump = 0.f;
    for (int b = 0; b < 30; ++b)
    {
        fillSine (buf, 220.0, sr, phase, 0.4f); p.processBlock (buf, midi);
        const float* o = buf.getReadPointer (0);
        for (int i = 1; i < block; ++i) maxJump = juce::jmax (maxJump, std::abs (o[i] - o[i - 1]));
    }
    CHECK (maxJump < 0.08f, "leaving live mode fades instead of clicking (max step " + juce::String (maxJump, 3) + ")");
    CHECK (p.currentLatencySamples() == 1279.f, "studio latency restored after live mode");
    // the dry side of a 50 % blend must not jump either when the alignment changes
    setParam (ids::mix, 50.f);
    for (int b = 0; b < 20; ++b) { fillSine (buf, 220.0, sr, phase, 0.4f); p.processBlock (buf, midi); }
    setParam (ids::live, 1.f);
    maxJump = 0.f;
    for (int b = 0; b < 30; ++b)
    {
        fillSine (buf, 220.0, sr, phase, 0.4f); p.processBlock (buf, midi);
        const float* o = buf.getReadPointer (0);
        for (int i = 1; i < block; ++i) maxJump = juce::jmax (maxJump, std::abs (o[i] - o[i - 1]));
    }
    CHECK (maxJump < 0.08f, "entering live mode at 50 % wet fades the dry tap (max step " + juce::String (maxJump, 3) + ")");
    setParam (ids::mix, 100.f);
    // toggling live while bypassed still updates the reported latency
    setParam (ids::bypass, 1.f);
    setParam (ids::live, 0.f);
    for (int b = 0; b < 4; ++b) { fillSine (buf, 220.0, sr, phase, 0.4f); p.processBlock (buf, midi); }
    CHECK (p.currentLatencySamples() == 1279.f, "live off while bypassed: studio latency reported (" + juce::String ((int) p.currentLatencySamples()) + ")");
    setParam (ids::live, 1.f);
    for (int b = 0; b < 4; ++b) { fillSine (buf, 220.0, sr, phase, 0.4f); p.processBlock (buf, midi); }
    CHECK (p.currentLatencySamples() == 0.f, "live on while bypassed: zero latency reported");
    setParam (ids::bypass, 0.f);
    setParam (ids::live, 0.f);
    for (int b = 0; b < 4; ++b) { fillSine (buf, 220.0, sr, phase, 0.4f); p.processBlock (buf, midi); }
    setParam ("tune_speed", 25.f);
}

//==============================================================================
// License activation: Ed25519 against reference vectors and a real store licence, then the whole
// activation flow against a fake server that signs with a throw-away key.
static juce::String hexOf (const juce::uint8* d, int n) { return juce::String::toHexString (d, n, 0).toLowerCase(); }
static std::vector<juce::uint8> bytesOf (const juce::String& hex)
{
    std::vector<juce::uint8> v;
    for (int i = 0; i + 1 < hex.length(); i += 2) v.push_back ((juce::uint8) hex.substring (i, i + 2).getHexValue32());
    return v;
}

struct TestSigner
{
    juce::uint8 seed[32], pk[32];
    TestSigner() { for (int i = 0; i < 32; ++i) seed[i] = (juce::uint8) (i * 7 + 3); crypto::ed25519PublicKey (seed, pk); }
    juce::String publicKeyHex() const { return hexOf (pk, 32); }
    juce::String sign (const juce::String& text) const
    {
        juce::uint8 sig[64];
        crypto::ed25519Sign (seed, text.toRawUTF8(), text.getNumBytesAsUTF8(), sig);
        return juce::Base64::toBase64 (sig, 64);
    }
    static juce::String licence (const juce::String& product, const juce::String& key, const juce::String& machine)
    { return "AMLIC1|" + product + "|" + key.removeCharacters ("-") + "|" + machine + "|2026-11-18T05:31:46.448Z"; }
    juce::String reply (const juce::String& product, const juce::String& key, const juce::String& machine) const
    {
        const auto lic = licence (product, key, machine);
        return "{\"ok\":true,\"activationToken\":\"61719ab22a003d1e8a14a17bf179e12f5cf16ca1f164b625b7b3f27c4a09dc0c\",\"license\":\"" + lic
             + "\",\"signature\":\"" + sign (lic) + "\",\"activationsUsed\":1,\"maxActivations\":2,\"alreadyActive\":false}";
    }
};

static void testLicense()
{
    std::cout << "License activation\n";
    using namespace vocalyst::license;
    CHECK (normaliseKey ("abcde-12345-fghij-67890") == "ABCDE-12345-FGHIJ-67890", "key is upper-cased");
    CHECK (normaliseKey (" abcde12345fghij67890 ") == "ABCDE-12345-FGHIJ-67890", "dashes are inserted");
    CHECK (normaliseKey ("ABCDE-12345-FGHIJ").isEmpty() && normaliseKey ("ABCDE-12345-FGHIJ-6789!").isEmpty(), "malformed keys are rejected");
    const auto machine = machineId();
    CHECK (machine.length() == 64 && machine.containsOnly ("0123456789abcdef") && machine == machineId(), "machine id is a stable SHA-256 hash");
    CHECK (! machine.containsIgnoreCase (juce::SystemStats::getUniqueDeviceID()) || juce::SystemStats::getUniqueDeviceID().isEmpty(), "raw device id is never exposed");

    // Ed25519 and SHA-512 against published vectors
    {
        juce::uint8 h[64];
        crypto::sha512 ("abc", 3, h);
        CHECK (hexOf (h, 64) == "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f", "SHA-512 matches FIPS 180-4 (\"abc\")");
        const auto seed = bytesOf ("9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60");
        juce::uint8 pk[32], sig[64];
        crypto::ed25519PublicKey (seed.data(), pk);
        crypto::ed25519Sign (seed.data(), "", 0, sig);
        CHECK (hexOf (pk, 32) == "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a"
               && hexOf (sig, 64) == "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b",
               "Ed25519 matches RFC 8032 test 1");
        CHECK (crypto::ed25519Verify (sig, "", 0, pk), "RFC 8032 signature verifies");
        bool anyForged = false;
        for (int bit = 0; bit < 512; ++bit)
        {
            juce::uint8 bad[64]; std::memcpy (bad, sig, 64); bad[bit / 8] ^= (juce::uint8) (1 << (bit % 8));
            anyForged = anyForged || crypto::ed25519Verify (bad, "", 0, pk);
        }
        CHECK (! anyForged, "every single-bit change of the signature is rejected");
        // S + L is the same point but not canonical (RFC 8032: reject)
        static const int L[32] = { 0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10 };
        juce::uint8 mall[64]; std::memcpy (mall, sig, 64); int c = 0;
        for (int i = 0; i < 32; ++i) { const int v = mall[32 + i] + L[i] + c; mall[32 + i] = (juce::uint8) (v & 255); c = v >> 8; }
        CHECK (! crypto::ed25519Verify (mall, "", 0, pk), "non-canonical signature (S + L) is rejected");
    }

    // a real licence signed by the AnyMeans store (test key, test machine id)
    {
        const juce::String lic = "AMLIC1|prod_Ve87k69rq5fkZN|AF8JBEA2A0X5ZPJN6W6C|eea1cf17a7aba11a80c1c311991d64604f8b643017a0198cc9a66a726e7af916|2026-11-18T05:31:46.448Z";
        const juce::String sig = "Q+H/Oi6wmXA2cgtk/QFUg8T+KYTlMQ72uWOqVBoxT135dlhhwI3mUJqhu+rQgbsEEFk0+h10gz1SRqUiK6zFCA==";
        const juce::String mid = "eea1cf17a7aba11a80c1c311991d64604f8b643017a0198cc9a66a726e7af916", key = "AF8JB-EA2A0-X5ZPJ-N6W6C";
        CHECK (verifyLicense (lic, sig, PUBLIC_KEY_HEX, { "prod_Ve87k69rq5fkZN" }, key, mid), "a licence signed by the live store verifies with the built-in public key");
        CHECK (! verifyLicense (lic, sig, PUBLIC_KEY_HEX, { PRODUCT_ID }, key, mid), "a licence for another package does not unlock Vocalyst");
        CHECK (! verifyLicense (lic, sig, PUBLIC_KEY_HEX, { "prod_Ve87k69rq5fkZN" }, key, machine), "a licence for another computer is rejected");
        CHECK (! verifyLicense (lic, sig, PUBLIC_KEY_HEX, { "prod_Ve87k69rq5fkZN" }, "ABCDE-12345-FGHIJ-67890", mid), "a licence for another key is rejected");
        CHECK (! verifyLicense (lic.replace ("prod_Ve87k69rq5fkZN", PRODUCT_ID), sig, PUBLIC_KEY_HEX, { PRODUCT_ID }, key, mid), "an edited licence is rejected");
        CHECK (! verifyLicense (lic, sig, TestSigner().publicKeyHex(), { "prod_Ve87k69rq5fkZN" }, key, mid), "the signature only verifies with the store's key");
    }

    const TestSigner signer;
    const juce::String key = "ABCDE-12345-FGHIJ-67890";
    {
        auto check = [&] (const juce::String& lic) { return verifyLicense (lic, signer.sign (lic), signer.publicKeyHex(), { "prod_test" }, key, machine); };
        CHECK (check (TestSigner::licence ("prod_test", key, machine)), "a well-formed signed licence verifies");
        CHECK (! check (TestSigner::licence ("prod_test", key, machine).replace ("AMLIC1", "AMLIC2")), "another licence version is rejected");
        CHECK (! check (TestSigner::licence ("prod_test", key, machine) + "|extra") && ! check ("AMLIC1|prod_test|" + key.removeCharacters ("-") + "|" + machine + "|"),
               "extra or empty fields are rejected");
        CHECK (! verifyLicense ("x", "not base64!", signer.publicKeyHex(), { "prod_test" }, key, machine) && ! verifyLicense ("x", signer.sign ("x"), "abc", { "prod_test" }, key, machine),
               "garbage signatures and keys are rejected");
    }

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vocalyst-license-test-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
    dir.createDirectory();
    Config cfg;
    cfg.serverBaseUrl = "https://license.test"; cfg.productId = "prod_test"; cfg.supportEmail = "support@example.com";
    cfg.publicKeyHex = signer.publicKeyHex(); cfg.directory = dir;

    {
        Config off = cfg; off.serverBaseUrl.clear();
        Manager m (off);
        CHECK (! m.enabled() && m.unlocked(), "no server URL: licensing is off and the plug-in is unlocked");
        const auto live = Config::forProduct (PRODUCT_ID);
        CHECK (live.serverBaseUrl == "https://store.anymeansaudio.com" && live.productId == "prod_Ve87yi93nh2Rth"
               && live.publicKeyHex == "7acdbd078095b8d36a9c91dfaa2166c820fbb382bc71d8659bfd1153231e2307", "shipping build talks to the AnyMeans store as Vocalyst");
    }

    juce::String lastUrl, lastBody;
    Response next;
    auto fake = [&] (const juce::String& url, const juce::String& body) { lastUrl = url; lastBody = body; return next; };
    {
        Manager m (cfg);
        m.setTransport (fake);
        CHECK (m.enabled() && ! m.unlocked(), "fresh computer starts locked");

        CHECK (! m.activateBlocking ("nonsense").ok && lastUrl.isEmpty(), "malformed key never reaches the server");
        next = { 0, {} };
        auto r = m.activateBlocking ("abcde-12345-fghij-67890");
        CHECK (! r.ok && r.message.contains ("reach the server") && ! m.unlocked(), "unreachable server: clear message, can retry");
        const auto sent = juce::JSON::parse (lastBody);
        CHECK (lastUrl == "https://license.test/api/activate" && sent["key"].toString() == key
               && sent["machineId"].toString() == machine && sent["productId"].toString() == "prod_test", "activate request carries key, hashed machine id and product id");
        next = { 403, "{\"ok\":false,\"error\":\"This key is for a different plug-in.\"}" };
        r = m.activateBlocking (key);
        CHECK (! r.ok && r.message == "This key is for a different plug-in.", "403 shows the server's text");
        next = { 403, "{}" };
        r = m.activateBlocking (key);
        CHECK (! r.ok && r.message == "That key isn't valid for this product.", "403 without text falls back to a clear message");
        next = { 409, "{\"ok\":false,\"error\":\"This key is already active on another computer.\"}" };
        r = m.activateBlocking (key);
        CHECK (! r.ok && r.message.startsWith ("This key is already active on another computer.") && r.message.contains ("support@example.com") && r.message.contains ("Deactivate"),
               "409 shows the server text plus what to do");
        next = { 500, "oops" };
        r = m.activateBlocking (key);
        CHECK (! r.ok && r.message.contains ("500") && ! m.unlocked(), "other errors give a retryable message");
        next = { 200, signer.reply ("prod_test", key, "another-machine") };
        r = m.activateBlocking (key);
        CHECK (! r.ok && ! m.unlocked(), "a licence signed for another computer does not unlock");
        next = { 200, signer.reply ("prod_other", key, machine) };
        r = m.activateBlocking (key);
        CHECK (! r.ok && ! m.unlocked(), "a licence for another product does not unlock");
        next = { 200, "{\"ok\":true,\"activationToken\":\"61719ab22a003d1e8a14a17bf179e12f5cf16ca1f164b625b7b3f27c4a09dc0c\"}" };
        r = m.activateBlocking (key);
        CHECK (! r.ok && ! m.unlocked(), "a reply without a signed licence does not unlock");
        next = { 200, signer.reply ("prod_test", key, machine) };
        r = m.activateBlocking ("abcde-12345-fghij-67890");
        CHECK (r.ok && m.unlocked() && m.hasOwnActivation() && m.maskedKey() == "ABCDE-*****-*****-67890", "200 with a valid signed licence activates");
        const auto stored = juce::JSON::parse (dir.getChildFile ("license-prod_test.json").loadFileAsString());
        CHECK (stored["key"].toString() == key && stored["activationToken"].toString().length() == 64 && stored["license"].toString().startsWith ("AMLIC1|")
               && stored["signature"].toString().isNotEmpty() && stored["machineId"].toString() == machine, "key, token, licence and signature are stored");
    }
    {
        Manager again (cfg);   // new session, no network at all
        again.setTransport ([] (const juce::String&, const juce::String&) { return Response {}; });
        CHECK (again.unlocked(), "stays activated offline on the next launch");

        Config bundle = cfg; bundle.productId = "prod_bundle_member"; bundle.alsoUnlockedBy = { "prod_test" };
        Manager member (bundle);
        CHECK (member.unlocked() && ! member.hasOwnActivation(), "a licence for an accepted package also unlocks");

        auto r = again.deactivateBlocking();
        CHECK (! r.ok && again.unlocked(), "deactivate while offline keeps the activation (no stranded seat)");
        again.setTransport (fake);
        next = { 200, "{\"ok\":true,\"activationsUsed\":0,\"maxActivations\":2}" };
        r = again.deactivateBlocking();
        const auto sent = juce::JSON::parse (lastBody);
        CHECK (r.ok && ! again.unlocked() && lastUrl == "https://license.test/api/deactivate" && sent["key"].toString() == key && sent["machineId"].toString() == machine,
               "deactivate frees the seat and locks this computer");
        CHECK (! dir.getChildFile ("license-prod_test.json").existsAsFile(), "the stored activation is removed");
    }
    {
        // the reply to a deactivation is lost; the retry hears that the seat is already free
        Manager m (cfg); m.setTransport (fake);
        next = { 200, signer.reply ("prod_test", key, machine) };
        CHECK (m.activateBlocking (key).ok && m.unlocked(), "(setup) activated");
        next = { 0, {} };
        auto r = m.deactivateBlocking();
        CHECK (! r.ok && m.unlocked(), "deactivate with no reply keeps the activation");
        next = { 404, "Not found" };
        r = m.deactivateBlocking();
        CHECK (! r.ok && m.unlocked() && dir.getChildFile ("license-prod_test.json").existsAsFile(), "a 404 (wrong address) does not delete the activation");
        next = { 403, "{\"ok\":false,\"code\":\"not_active_here\",\"error\":\"This key isn't activated on that machine.\"}" };
        r = m.deactivateBlocking();
        CHECK (r.ok && ! m.unlocked() && ! dir.getChildFile ("license-prod_test.json").existsAsFile(), "server says the seat is already free: the local activation is removed");
    }
    {
        // Vocalyst and Vocalyst Tune are separate binaries sharing one activation file
        Manager a (cfg), b (cfg);
        a.setTransport (fake); b.setTransport (fake);
        CHECK (! a.unlocked() && ! b.unlocked(), "(setup) both locked");
        next = { 200, signer.reply ("prod_test", key, machine) };
        CHECK (a.activateBlocking (key).ok, "(setup) activated in one plug-in");
        CHECK (b.refreshIfChanged (0) && b.unlocked(), "the other plug-in picks up the activation without a restart");
        CHECK (! b.refreshIfChanged (0), "nothing changed: no re-read");
        next = { 200, "{\"ok\":true}" };
        CHECK (b.deactivateBlocking().ok && ! b.unlocked(), "(setup) deactivated in the other plug-in");
        CHECK (a.refreshIfChanged (0) && ! a.unlocked(), "and the first one locks again");
    }
    {
        // closing the host while a request hangs must not stall or crash
        juce::StreamingSocket listener;
        if (listener.createListener (0, "127.0.0.1"))
        {
            const int port = listener.getBoundPort();
            std::unique_ptr<juce::StreamingSocket> held;
            std::atomic<bool> stop { false };
            std::thread acceptor ([&] { while (! stop) { if (auto* c = listener.waitForNextConnection()) { held.reset (c); break; } } });
            Config slow = cfg; slow.serverBaseUrl = "http://127.0.0.1:" + juce::String (port);
            double secs = 0.0;
            {
                auto m = std::make_unique<Manager> (slow);   // real HTTP transport
                m->activate (key, {});
                juce::Thread::sleep (400);
                const auto t0 = juce::Time::getMillisecondCounterHiRes();
                m.reset();
                secs = (juce::Time::getMillisecondCounterHiRes() - t0) * 0.001;
            }
            stop = true; listener.close(); acceptor.join();
            CHECK (secs < 3.5, "unloading during a stalled request returns in " + juce::String (secs, 2) + " s");
        }
    }
    {
        auto write = [&] (const juce::String& lic, const juce::String& sig, const juce::String& mid)
        {
            dir.getChildFile ("license-prod_test.json").replaceWithText ("{\"key\":\"" + key + "\",\"activationToken\":\"x\",\"license\":\"" + lic + "\",\"signature\":\"" + sig + "\",\"machineId\":\"" + mid + "\"}");
        };
        const auto otherLic = TestSigner::licence ("prod_test", key, "another-machine");
        write (otherLic, signer.sign (otherLic), "another-machine");
        CHECK (! Manager (cfg).unlocked(), "an activation file copied from another computer does not unlock");
        const auto lic = TestSigner::licence ("prod_test", key, machine);
        write (lic, signer.sign (lic), machine);
        CHECK (Manager (cfg).unlocked(), "(control) the same file made for this computer unlocks");
        write (lic, signer.sign (lic.replace ("2026", "2027")), machine);
        CHECK (! Manager (cfg).unlocked(), "a hand-edited activation file does not unlock");
        write (lic, "", machine);
        CHECK (! Manager (cfg).unlocked(), "an activation file without a signature does not unlock");
    }
    dir.deleteRecursively();
}

// Update check: version maths, the store's reply, once-a-day throttling, dismissal and cancellation.
static void testUpdateCheck()
{
    std::cout << "Update check\n";
    using namespace vocalyst::update;
    CHECK (compareVersions ("1.10.0", "1.9.9") > 0 && compareVersions ("1.3", "1.3.0") == 0 && compareVersions ("v1.4.0", "1.3.0") > 0
           && compareVersions ("1.3.0", "1.3.1") < 0 && compareVersions ("2.0.0-beta", "2.0.0") == 0, "versions compare numerically");
    CHECK (juce::String (THIS_VERSION) == "1.3.0" || compareVersions (THIS_VERSION, "1.3.0") > 0, "this build knows its own version (" + juce::String (THIS_VERSION) + ")");

    const juce::String example = R"({"ok":true,"product":"Vocalyst","latestVersion":"1.4.0","downloadUrl":"https://dl.example.com/Vocalyst-1.4.0-Windows.exe",)"
                                 R"("downloadUrlMac":"https://dl.example.com/Vocalyst-1.4.0-macOS.pkg","notesUrl":"https://anymeansaudio.com/vocalyst","message":null})";
    const auto info = parseReply (example);
    CHECK (info.valid() && info.latestVersion == "1.4.0" && info.text() == "Vocalyst 1.4.0 is available", "the store's reply is read: " + info.text());
   #if JUCE_MAC
    CHECK (info.urlForThisPlatform().endsWith ("macOS.pkg"), "Download opens the Mac installer on macOS");
    CHECK (parseReply (example.replace ("\"https://dl.example.com/Vocalyst-1.4.0-macOS.pkg\"", "null")).urlForThisPlatform().isEmpty(), "no Mac link: Download is hidden");
   #elif JUCE_WINDOWS
    CHECK (info.urlForThisPlatform().endsWith ("Windows.exe"), "Download opens the Windows installer on Windows");
    CHECK (parseReply (example.replace ("\"https://dl.example.com/Vocalyst-1.4.0-Windows.exe\"", "null")).urlForThisPlatform().isEmpty(), "no Windows link: Download is hidden");
   #else
    CHECK (info.urlForThisPlatform().isEmpty(), "no Linux installer: Download is hidden on Linux");
   #endif
    CHECK (parseReply (example.replace ("\"message\":null", "\"message\":\"Big update: new tuner!\"")).text() == "Big update: new tuner!", "the server's message is shown when present");
    CHECK (! parseReply (example.replace ("\"1.4.0\"", "null")).valid(), "latestVersion null (unreleased) is no update");
    CHECK (! parseReply (example.replace ("\"ok\":true", "\"ok\":false")).valid() && ! parseReply ("<html>oops").valid() && ! parseReply ({}).valid(),
           "ok:false, bad JSON and empty replies are ignored");
    {
        auto unsafe = parseReply (example.replace ("https://", "http://"));
        CHECK (unsafe.urlForThisPlatform().isEmpty(), "only https links are ever opened");
    }

    CHECK (shouldShow (info, "1.3.0", {}) && ! shouldShow (info, "1.4.0", {}) && ! shouldShow (info, "1.5.0", {}), "shown only when the store has a newer version");
    CHECK (! shouldShow (info, "1.3.0", "1.4.0") && shouldShow (info, "1.3.0", "1.3.5"), "a dismissed version never shows again; a newer one does");
    const juce::int64 hour = 60 * 60 * 1000, t0 = 1'800'000'000'000;
    CHECK (isDue (0, t0) && ! isDue (t0, t0 + hour) && isDue (t0, t0 + 25 * hour) && isDue (t0 + hour, t0), "at most one check a day");

    juce::String lastUrl;
    int calls = 0;
    Fetch fake = [&] (const juce::String& url, license::InFlight*) { lastUrl = url; ++calls; return license::Response { 200, example }; };
    CHECK (fetchLatest ("https://store.test/", "prod_Ve87yi93nh2Rth", fake, nullptr).valid() && lastUrl == "https://store.test/api/version?product=prod_Ve87yi93nh2Rth",
           "asks /api/version for this product");
    CHECK (! fetchLatest ("https://store.test", "x", [] (const juce::String&, license::InFlight*) { return license::Response { 0, {} }; }, nullptr).valid()
           && ! fetchLatest ("https://store.test", "x", [] (const juce::String&, license::InFlight*) { return license::Response { 500, "{}" }; }, nullptr).valid(),
           "offline or server errors fail silently");

    struct MemoryStorage : Storage
    {
        bool on = true; juce::int64 last = 0; juce::String cache, dismissed;
        bool enabled() override { return on; }
        juce::int64 lastCheckMs() override { return last; }
        void setLastCheckMs (juce::int64 v) override { last = v; }
        juce::String cachedJson() override { return cache; }
        void setCachedJson (const juce::String& v) override { cache = v; }
        juce::String dismissedVersion() override { return dismissed; }
        void setDismissedVersion (const juce::String& v) override { dismissed = v; }
    };
    {
        MemoryStorage mem;
        juce::WaitableEvent fetched;
        calls = 0;
        Fetch counting = [&] (const juce::String& url, license::InFlight* r) { auto out = fake (url, r); fetched.signal(); return out; };
        {
            Checker c ("prod_Ve87yi93nh2Rth", "1.3.0", mem, counting, "https://store.test");
            c.start ([] (const Info&) {}, t0);
            CHECK (fetched.wait (3000) && calls == 1 && mem.last == t0, "first open: checks in the background and records when");
        }
        {
            mem.cache = info.toJson();
            Checker c ("prod_Ve87yi93nh2Rth", "1.3.0", mem, counting, "https://store.test");
            juce::String shown;
            c.start ([&] (const Info& i) { shown = i.latestVersion; }, t0 + hour);
            CHECK (calls == 1 && shown == "1.4.0", "within a day: no request, the known update still shows");
            c.dismiss ("1.4.0");
            shown.clear();
            Checker again ("prod_Ve87yi93nh2Rth", "1.3.0", mem, counting, "https://store.test");
            again.start ([&] (const Info& i) { shown = i.latestVersion; }, t0 + 2 * hour);
            CHECK (shown.isEmpty() && mem.dismissed == "1.4.0", "after dismissing, that version stays hidden");
        }
        {
            MemoryStorage off; off.on = false; off.cache = info.toJson();
            calls = 0;
            juce::String shown;
            Checker c ("prod_Ve87yi93nh2Rth", "1.3.0", off, counting, "https://store.test");
            c.start ([&] (const Info& i) { shown = i.latestVersion; }, t0 + 30 * hour);
            juce::Thread::sleep (200);
            CHECK (calls == 0 && shown.isEmpty() && off.last == 0, "switched off in Settings: no request and nothing shown");
        }
    }
    {
        // closing the editor while the server stalls returns at once
        MemoryStorage mem;
        juce::WaitableEvent started;
        Fetch stalled = [&] (const juce::String&, license::InFlight* r)
        {
            started.signal();
            for (int i = 0; i < 600; ++i)
            {
                { const std::lock_guard<std::mutex> g (r->mutex); if (r->cancelled) break; }
                juce::Thread::sleep (10);
            }
            return license::Response {};
        };
        double secs = 0.0;
        {
            auto c = std::make_unique<Checker> ("prod_Ve87yi93nh2Rth", "1.3.0", mem, stalled, "https://store.test");
            c->start ([] (const Info&) {}, t0);
            started.wait (3000);
            const auto t = juce::Time::getMillisecondCounterHiRes();
            c.reset();
            secs = (juce::Time::getMillisecondCounterHiRes() - t) * 0.001;
        }
        CHECK (secs < 1.0, "closing during a stalled check takes " + juce::String (secs, 2) + " s");
    }
}

// Locked (not activated) plug-ins must pass the audio through untouched, time-aligned.
static void testLockedProcessor()
{
    std::cout << "Locked plug-in\n";
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vocalyst-locked-test-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
    auto cfg = license::Config::forProduct (license::PRODUCT_ID);
    cfg.directory = dir;   // empty: nothing activated
    license::setSharedConfigForTesting (cfg);
    {
        VocalystProcessor p;
        TuneProcessor t;
        CHECK (p.license().enabled() && ! p.license().unlocked() && ! t.license().unlocked(), "no licence: both plug-ins start locked");
        for (int which = 0; which < 2; ++which)
        {
            juce::AudioProcessor* proc = which == 0 ? (juce::AudioProcessor*) &p : (juce::AudioProcessor*) &t;
            proc->prepareToPlay (44100.0, 256);
            juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi; juce::Random rng (5);
            std::vector<float> in, out;
            for (int b = 0; b < 60; ++b)
            {
                for (int i = 0; i < 256; ++i) { const float v = 0.3f * (rng.nextFloat() * 2.f - 1.f); buf.setSample (0, i, v); buf.setSample (1, i, v); in.push_back (v); }
                proc->processBlock (buf, midi);
                for (int i = 0; i < 256; ++i) out.push_back (buf.getSample (0, i));
            }
            const int lat = which == 0 ? (int) p.currentLatencySamples() : t.currentLatencySamples();   // the host-facing value follows on the message thread
            float err = 0.f;
            for (size_t i = 4096; i < out.size(); ++i) err = juce::jmax (err, std::abs (out[i] - in[i - (size_t) lat]));
            CHECK (err < 1.0e-5f, proc->getName() + ": locked audio passes through unprocessed (max error " + juce::String (err, 7) + ", latency " + juce::String (lat) + ")");
        }
    }
    dir.deleteRecursively();
}

static void testTunePlugin()
{
    std::cout << "Vocalyst Tune (standalone tuner plugin)\n";
    const double sr = 44100.0; const int block = 512;
    TuneProcessor t;
    auto setParam = [&t] (const juce::String& id, float v) { auto* prm = t.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    CHECK (t.apvts.getParameter ("tune_amount") != nullptr && t.apvts.getParameter ("tune_formant") != nullptr && t.apvts.getParameter (ids::key) != nullptr
           && t.apvts.getParameter ("comp_thresh") == nullptr, "exposes only the tuner's parameters");
    t.prepareToPlay (sr, block);
    t.setKey (9, scales::Minor);                         // A minor: A B C D E F G
    CHECK (t.getNoteMask() == scales::maskForKey (9, scales::Minor), "key and scale set the allowed notes");
    setParam ("tune_speed", 0.f); setParam ("tune_amount", 100.f);
    juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; double phase = 0.0;
    std::vector<float> out;
    for (int b = 0; b < 400; ++b) { fillSine (buf, 226.0, sr, phase, 0.4f); t.processBlock (buf, midi); for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]); }
    const float f = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (f - 220.f) < 2.5f, "226 Hz corrected to " + juce::String (f, 2) + " Hz in A minor");
    CHECK (t.currentLatencySamples() > 0, "studio latency reported (" + juce::String (t.currentLatencySamples()) + " smp)");

    // G#3 (207.65 Hz) is not in A minor: it must be pulled to a neighbour (G or A)
    out.clear();
    for (int b = 0; b < 400; ++b) { fillSine (buf, 207.65, sr, phase, 0.4f); t.processBlock (buf, midi); for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]); }
    const float g = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (g - 196.f) < 2.5f || std::abs (g - 220.f) < 2.5f, "a note outside the scale snaps to a scale note (" + juce::String (g, 1) + " Hz)");

    // detune: with the reference 50 cents sharp, a tone 50 cents above A3 is already in tune
    setParam ("tune_detune", 50.f);
    const double sharpA = 220.0 * std::pow (2.0, 0.5 / 12.0);
    out.clear();
    for (int b = 0; b < 400; ++b) { fillSine (buf, sharpA, sr, phase, 0.4f); t.processBlock (buf, midi); for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]); }
    const float d = measurePitch (out, sr, (int) sr);
    CHECK (std::abs (d - (float) sharpA) < 1.5f, "detune +50 ct moves the tuning reference (" + juce::String (d, 2) + " Hz kept)");
    setParam ("tune_detune", 0.f);

    // live mode reports zero latency
    setParam (ids::live, 1.f);
    for (int b = 0; b < 8; ++b) { fillSine (buf, 220.0, sr, phase, 0.4f); t.processBlock (buf, midi); }
    CHECK (t.currentLatencySamples() == 0, "live mode reports zero latency");
    setParam (ids::live, 0.f);

    // bypass: time-aligned dry signal
    setParam (ids::bypass, 1.f);
    for (int b = 0; b < 20; ++b) { fillSine (buf, 220.0, sr, phase, 0.4f); t.processBlock (buf, midi); }
    std::vector<float> in; out.clear();
    juce::Random noise (5);
    for (int b = 0; b < 40; ++b)
    {
        for (int i = 0; i < block; ++i) { const float v = 0.3f * (noise.nextFloat() * 2.f - 1.f); buf.setSample (0, i, v); buf.setSample (1, i, v); in.push_back (v); }
        t.processBlock (buf, midi);
        for (int i = 0; i < block; ++i) out.push_back (buf.getReadPointer (0)[i]);
    }
    const int lat = t.currentLatencySamples();
    float maxDiff = 0.f;
    for (size_t i = (size_t) lat + 4096; i < out.size(); ++i) maxDiff = juce::jmax (maxDiff, std::abs (out[i] - in[i - (size_t) lat]));
    CHECK (maxDiff < 1.0e-4f, "bypass is the input delayed by the reported latency (max diff " + juce::String (maxDiff, 6) + ")");
    setParam (ids::bypass, 0.f);

    // state round trip
    t.setKey (4, scales::Major); setParam ("tune_speed", 77.f); t.setAutoKeyLinked (true);
    juce::MemoryBlock mb; t.getStateInformation (mb);
    TuneProcessor u; u.setStateInformation (mb.getData(), (int) mb.getSize());
    CHECK (u.getKey() == 4 && u.getScale() == scales::Major && u.isAutoKeyLinked()
           && std::abs (u.apvts.getRawParameterValue ("tune_speed")->load() - 77.f) < 0.01f, "state restores key, scale, link and parameters");
}

static void testState()
{
    std::cout << "State\n";
    VocalystProcessor a;
    CHECK (a.getCurrentPresetName() == "Pop - Radio Ready", "new instance starts on Pop - Radio Ready (full chain, 100 % wet)");
    CHECK (a.isInChain (ModuleId::Tune) && a.isInChain (ModuleId::Compressor) && a.isInChain (ModuleId::Reverb), "fresh instance has tune, compression and space in the chain");
    a.loadFactoryPreset (5);
    a.setChainOrder ({ ModuleId::Reverb, ModuleId::Gate, ModuleId::Tune });
    a.setKey (6, scales::Minor);
    a.setSimpleMode (false);
    a.apvts.getParameter ("reverb_mix")->setValueNotifyingHost (0.77f);
    juce::MemoryBlock mb;
    a.getStateInformation (mb);

    VocalystProcessor b;
    b.setStateInformation (mb.getData(), (int) mb.getSize());
    const auto order = b.getChainOrder();
    CHECK (order.size() == 3 && order[0] == ModuleId::Reverb && order[1] == ModuleId::Gate && order[2] == ModuleId::Tune, "chain order restored");
    CHECK (b.getKey() == 6 && b.getScale() == scales::Minor, "key restored");
    CHECK (! b.isSimpleMode(), "mode restored");
    CHECK (std::abs (b.apvts.getParameter ("reverb_mix")->getValue() - 0.77f) < 1.0e-4f, "parameter restored");
    CHECK (b.getCurrentPresetName() == a.getCurrentPresetName(), "preset name restored");
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;   // message manager for AudioProcessor / parameter attachments
    std::cout << "Vocalyst test runner\n";
    {
        // DSP tests run the processors unlocked; licensing itself is tested in testLicense() and testLockedProcessor()
        auto cfg = license::Config::forProduct (license::PRODUCT_ID);
        cfg.serverBaseUrl.clear();
        license::setSharedConfigForTesting (cfg);
    }
    {
        VocalystProcessor p;
        testRegistry (p);
        testPresets (p);
        testChainStability (p);
        testEachModule (p);
        testTune (p);
        testAnalyzer (p);
        testNewFeatures (p);
        testWetDryAndLatency (p);
        testLiveMode (p);
    }
    testPitchDetector();
    testKeyDetector();
    testScales();
    testState();
    testLicense();
    testTunePlugin();
    testFormantShifter();
    testUpdateCheck();
    testLockedProcessor();   // last: it replaces the shared licence manager
    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\n" + juce::String (failures) + " TEST(S) FAILED\n");
    return failures == 0 ? 0 : 1;
}
