#include "FormantShifter.h"

namespace vocalyst::dsp
{

namespace
{
    constexpr float  kStartCorr = 0.60f;     // periodicity needed to start (and to extend backwards)
    constexpr float  kKeepCorr  = 0.45f;     // periodicity needed to keep going
    constexpr float  kSilence   = 1.0e-9f;   // mean square below this is silence (-90 dBFS)
    constexpr float  kLockRatio = 0.002f;    // within 3.5 cents of unity the grains lock onto the marks
    constexpr double kPiD       = 3.14159265358979323846;
    constexpr juce::int64 kBase = 1 << 22;   // sample counter starts here so positions never go negative
}

void FormantShifter::prepare (double sampleRate, int numChannels)
{
    sr = sampleRate;
    channels = juce::jmax (1, numChannels);
    latency = (int) std::lround (0.029 * sr);
    size = juce::nextPowerOfTwo ((int) (0.15 * sr));
    mask = size - 1;
    minPeriod = (float) (sr / 1500.0);
    selfInterval = juce::nextPowerOfTwo ((int) (0.005 * sr));
    maxPeriod = (float) (sr / 38.0);
    input.assign ((size_t) channels, std::vector<float> ((size_t) size, 0.f));
    ola.assign ((size_t) channels, std::vector<float> ((size_t) size, 0.f));
    mono.assign ((size_t) size, 0.f);
    edge.assign ((size_t) size, 0.f);
    reset();
}

void FormantShifter::reset()
{
    for (auto& c : input) std::fill (c.begin(), c.end(), 0.f);
    for (auto& c : ola)   std::fill (c.begin(), c.end(), 0.f);
    std::fill (mono.begin(), mono.end(), 0.f);
    std::fill (edge.begin(), edge.end(), 0.f);
    now = kBase; hintedStarts = 0;
    lo = hi = 0;
    tracking = false; running = false;
    period = lastP = (float) (0.005 * sr);
    mismatch = 0; retryAt = 0;
    lastRunEnd = lastS = -1.0e18; lastK = -1;
    hintPeriod = 0.f; hintVoiced = false;
    ratio = formant = 1.f;
}

void FormantShifter::setPeriodHint (float periodSamples, bool voiced)
{
    hintVoiced = voiced && periodSamples >= minPeriod && periodSamples <= maxPeriod;
    if (hintVoiced) hintPeriod = periodSamples;
}

//==============================================================================
void FormantShifter::write (const float* in, int numChannels)
{
    const auto w = (size_t) (now & mask);
    float sum = 0.f;
    for (int ch = 0; ch < channels; ++ch)
    {
        const float x = in[juce::jmin (ch, numChannels - 1)];
        input[(size_t) ch][w] = x;
        sum += x;
    }
    mono[w] = sum / (float) channels;
    ++now;
}

void FormantShifter::feed (const float* in, int numChannels)
{
    write (in, numChannels);
    const auto idx = (size_t) ((now - 1 - latency) & mask);
    for (auto& c : ola) c[idx] = 0.f;
    edge[idx] = 0.f;
    tracking = false; running = false;
    lo = hi = 0; lastK = -1;
}

void FormantShifter::processFrame (const float* in, float* out, int numChannels)
{
    write (in, numChannels);
    analyse();

    const juce::int64 tOut = now - 1 - latency;      // the sample this call hands back
    schedule (tOut);

    // Inside a voiced run the grains are the whole signal. At its edges the fading grain windows are
    // topped up with the delayed input, and overlapping edges of two runs are normalised, so a run
    // can begin or end anywhere without a bump.
    const auto idx = (size_t) (tOut & mask);
    const float e = edge[idx];
    const float dryGain = e < 0.f ? 0.f : juce::jmax (0.f, 1.f - e);
    const float norm = e > 1.f ? 1.f / e : 1.f;
    for (int ch = 0; ch < juce::jmin (numChannels, channels); ++ch)
    {
        out[ch] = (ola[(size_t) ch][idx] + dryGain * input[(size_t) ch][idx]) * norm;
        ola[(size_t) ch][idx] = 0.f;
    }
    for (int ch = numChannels; ch < channels; ++ch) ola[(size_t) ch][idx] = 0.f;
    edge[idx] = 0.f;

    // forget marks the output has left behind
    while (hi - lo > 1 && mark (lo).pos < (double) tOut - 2.5 * (double) mark (lo).right - 8.0) ++lo;
}

//==============================================================================
// Analysis: pitch marks

float FormantShifter::energy (juce::int64 q, int length, int stride) const
{
    float e = 0.f;
    for (int i = 0; i < length; i += stride) { const float v = mono[(size_t) ((q - i) & mask)]; e += v * v; }
    return e;
}

// Where the energy of a period is concentrated: the position in [from, to] whose surrounding
// 2 * half + 1 samples carry the most. A grain centred there holds one whole glottal pulse; a grain
// centred between pulses would hold two halves, which comb-filter each other once re-spaced.
juce::int64 FormantShifter::energyPeak (juce::int64 from, juce::int64 to, int half, juce::int64 probe, float& atProbe, float& best) const
{
    auto sq = [this] (juce::int64 i) { const float v = mono[(size_t) (i & mask)]; return v * v; };
    float e = 0.f;
    for (juce::int64 i = from - half; i <= from + half; ++i) e += sq (i);
    juce::int64 bestAt = from; best = e; atProbe = probe == from ? e : 0.f;
    for (juce::int64 t = from + 1; t <= to; ++t)
    {
        e += sq (t + half) - sq (t - 1 - half);
        if (e > best) { best = e; bestAt = t; }
        if (t == probe) atProbe = e;
    }
    return bestAt;
}

// Find the lag (in [lagLo, lagHi], towards `direction`) at which the `length` samples ending at
// q + direction * lag look most like the `length` samples ending at q. Returns the lag with
// sub-sample precision and leaves the normalised correlation in corr (0 when there is no signal).
float FormantShifter::search (juce::int64 q, int direction, int lagLo, int lagHi, int length, float& corr) const
{
    const int stride = juce::jmax (1, length / 128);
    const float eRef = energy (q, length, stride);
    corr = 0.f;
    if (lagHi < lagLo || eRef < kSilence * (float) (length / stride + 1)) return (float) lagLo;

    auto ncc = [&] (int lag)
    {
        const juce::int64 q2 = q + direction * lag;
        float c = 0.f, e = 0.f;
        for (int i = 0; i < length; i += stride)
        {
            const float a = mono[(size_t) ((q - i) & mask)], b = mono[(size_t) ((q2 - i) & mask)];
            c += a * b; e += b * b;
        }
        return c / std::sqrt (eRef * e + 1.0e-20f);
    };

    int best = lagLo; float bestC = -2.f;
    for (int lag = lagLo; lag <= lagHi; ++lag)
    {
        const float c = ncc (lag);
        if (c > bestC) { bestC = c; best = lag; }
    }
    float frac = 0.f;
    if (best > 1)
    {
        const float cm = ncc (best - 1), cp = ncc (best + 1);
        const float den = cm - 2.f * bestC + cp;
        if (den < -1.0e-9f) frac = juce::jlimit (-0.5f, 0.5f, 0.5f * (cm - cp) / den);
    }
    corr = bestC;
    return (float) best + frac;
}

// Grains two real periods apart sound rough; grains half a period apart are merely shorter. So when
// half the lag repeats nearly as well, take the half.
void FormantShifter::preferShorter (juce::int64 q, int direction, float& lag, float& corr) const
{
    for (int pass = 0; pass < 2; ++pass)
    {
        const float h = 0.5f * lag;
        if (h < minPeriod) return;
        float ch = 0.f;
        const float lh = search (q, direction, juce::jmax ((int) minPeriod, (int) std::floor (h * 0.94f)), (int) std::ceil (h * 1.06f), corrLength (lag), ch);
        if (ch < corr - 0.08f) return;
        lag = lh; corr = ch;
    }
}

void FormantShifter::analyse()
{
    const juce::int64 newest = now - 1;
    if (! tracking)
    {
        if (hintVoiced && (now & (juce::jmax (32, selfInterval / 8) - 1)) == 0) { ++hintedStarts; tryStart (hintPeriod); }   // about every 0.7 ms at any rate
        if (! tracking && (now & (selfInterval - 1)) == 0)      // the detector has not caught up (new note, jump): look for ourselves
        {
            const float p = widePeriod();
            if (p > 0.f) tryStart (p);
        }
        return;
    }
    for (int guard = 0; tracking && guard < 4; ++guard)
    {
        const auto need = (juce::int64) std::ceil (mark (hi - 1).pos) + (juce::int64) std::ceil (period * 1.15f) + 4;
        if (newest < juce::jmax (need, retryAt)) break;
        stepForward();
    }
}

// A coarse look at the newest audio for any period in range: the shortest lag that repeats about as
// well as the best one. 0 when nothing repeats.
float FormantShifter::widePeriod() const
{
    const juce::int64 newest = now - 1;
    const int minLen = (int) std::lround (0.0025 * sr);
    std::array<float, 256> cs; std::array<int, 256> lags;
    int count = 0; float best = 0.f;
    for (float l = minPeriod; l <= maxPeriod && count < (int) cs.size(); l = juce::jmax (l + 1.f, l * 1.02f))
    {
        const int lag = (int) std::lround (l);
        const int len = juce::jmax (lag, minLen), stride = juce::jmax (1, len / 96);
        float c = 0.f, e1 = 0.f, e2 = 0.f;
        for (int i = 0; i < len; i += stride)
        {
            const float a = mono[(size_t) ((newest - i) & mask)], b = mono[(size_t) ((newest - lag - i) & mask)];
            c += a * b; e1 += a * a; e2 += b * b;
        }
        const float v = e1 < kSilence * (float) (len / stride + 1) ? 0.f : c / std::sqrt (e1 * e2 + 1.0e-20f);
        cs[(size_t) count] = v; lags[(size_t) count] = lag; ++count;
        best = juce::jmax (best, v);
    }
    if (best < kStartCorr) return 0.f;
    for (int i = 0; i < count; ++i)
    {
        const float v = cs[(size_t) i];
        if (v >= best - 0.05f && (i == 0 || v >= cs[(size_t) (i - 1)]) && (i + 1 >= count || v >= cs[(size_t) (i + 1)])) return (float) lags[(size_t) i];
    }
    return 0.f;
}

// A voiced run begins: put the first mark on the strongest peak of the newest period, then walk
// backwards through the audio that is still waiting in the latency buffer so the onset is covered.
void FormantShifter::tryStart (float p0)
{
    const juce::int64 newest = now - 1;
    const juce::int64 tOut = newest - latency;

    // the detector can be an octave out, so its double and half are tried too
    float c = 0.f, lag = 0.f;
    for (float cand : { p0, 2.f * p0, 0.5f * p0 })
    {
        if (cand < minPeriod || cand > maxPeriod) continue;
        lag = search (newest, -1, juce::jmax ((int) minPeriod, (int) std::floor (cand * 0.88f)),
                      juce::jmin ((int) maxPeriod, (int) std::ceil (cand * 1.12f)), corrLength (cand), c);
        if (c >= kStartCorr) break;
    }
    if (c < kStartCorr) return;
    if (2.f * lag <= maxPeriod)      // twice as long and clearly more periodic: that is the real period
    {
        float cd = 0.f;
        const float ld = search (newest, -1, (int) std::floor (lag * 1.88f), juce::jmin ((int) maxPeriod, (int) std::ceil (lag * 2.12f)), corrLength (2.f * lag), cd);
        if (cd > c + 0.1f) { lag = ld; c = cd; }
    }
    preferShorter (newest, -1, lag, c);
    const float p = juce::jlimit (minPeriod, maxPeriod, lag);

    // strongest peak in the newest period, clear of the previous run
    const juce::int64 from = juce::jmax (newest - (juce::int64) std::lround (p) + 1,
                                         (juce::int64) std::ceil (lastRunEnd + 0.7 * (double) p));
    if (from > newest - 2) return;
    const int half = juce::jmax (2, (int) (p / 8.f));
    if (from + half > newest - half) return;
    float unused = 0.f, bestE = 0.f;
    const juce::int64 peak = energyPeak (from + half, newest - half, half, -1, unused, bestE);

    if (hi - lo > kMaxMarks - 64) lo = hi - (kMaxMarks - 64);
    const int first = hi;
    mark (hi++) = { (double) peak, p, p, p, false, false };
    period = p; mismatch = 0; retryAt = 0; tracking = true;

    // backwards, no further than the output position or the previous run
    const double minPos = juce::jmax ((double) (tOut + 2), lastRunEnd + (double) p);
    const int room = kMaxMarks - 8 - (hi - lo);
    std::array<Mark, 64> back;
    int n = 0;
    double pos = (double) peak; float bp = p;
    while (n < juce::jmin (room, (int) back.size()))
    {
        if (pos - 1.15 * (double) bp - 2.0 < minPos) break;
        float cb = 0.f;
        const float lb = search ((juce::int64) std::llround (pos), -1, juce::jmax ((int) minPeriod, (int) std::floor (bp * 0.85f)),
                                 juce::jmin ((int) maxPeriod, (int) std::ceil (bp * 1.15f)), corrLength (bp), cb);
        if (cb < kStartCorr) break;
        pos -= (double) lb;
        if (pos < minPos) break;
        back[(size_t) n++] = { pos, lb, lb, lb, true, false };
        bp = juce::jlimit (minPeriod, maxPeriod, lb);
    }
    if (n > 0)
    {
        // marks must stay in time order: slot the earlier ones in before the first mark
        const Mark head = mark (first);
        for (int i = 0; i < n; ++i) mark (first + i) = back[(size_t) (n - 1 - i)];
        mark (first + n) = head;
        for (int i = 0; i < n; ++i)
        {
            auto& b = mark (first + i);
            b.right = (float) (mark (first + i + 1).pos - b.pos);
            b.left  = i > 0 ? (float) (b.pos - mark (first + i - 1).pos) : b.right;
            b.ready = true; b.last = false;
        }
        mark (first + n).left = mark (first + n - 1).right;
        hi = first + n + 1;
    }
}

void FormantShifter::endRun()
{
    auto& m = mark (hi - 1);
    m.right = juce::jmin (period, m.left > 0.f ? m.left * 1.15f : period);
    m.period = period; m.ready = true; m.last = true;
    lastRunEnd = m.pos;
    tracking = false;
}

// The next mark: where the waveform repeats best, about one period after the newest mark.
void FormantShifter::stepForward()
{
    const juce::int64 newest = now - 1;
    auto& m = mark (hi - 1);
    const auto q = (juce::int64) std::llround (m.pos);
    const int length = corrLength (period);

    float c = 0.f;
    float lag = search (q, +1, juce::jmax ((int) minPeriod, (int) std::floor (period * 0.85f)),
                        juce::jmin ((int) maxPeriod, (int) std::ceil (period * 1.15f)), length, c);
    if ((hi & 3) == 0 && c >= kKeepCorr) preferShorter (q, +1, lag, c);   // every fourth mark: are we an octave low?
    bool ok = c >= kKeepCorr;

    // The detector is the referee when tracking is lost or has settled on another octave.
    if (hintVoiced && (! ok || std::abs (hintPeriod / juce::jmax (1.f, lag) - 1.f) > 0.2f))
    {
        if (! ok || ++mismatch >= 6)
        {
            const int hLo = juce::jmax ((int) minPeriod, (int) std::floor (hintPeriod * 0.9f));
            const int hHi = juce::jmin ((int) maxPeriod, (int) std::ceil (hintPeriod * 1.1f));
            const juce::int64 need = q + hHi + 3;
            if (newest < need) { retryAt = need; return; }      // wait for the audio this needs
            float c2 = 0.f;
            const float lag2 = search (q, +1, hLo, hHi, corrLength (hintPeriod), c2);
            // a shorter period is believed readily (octave-low tracking); a longer one must be clearly better
            if (c2 >= kStartCorr && (! ok || (lag2 < lag ? c2 >= c - 0.1f : c2 >= c + 0.1f))) { lag = lag2; c = c2; ok = true; }
            mismatch = 0;
        }
    }
    else mismatch = 0;
    retryAt = 0;

    if (! ok) { endRun(); return; }

    // Keep the marks on the energetic part of each period: if this one sits clearly off it, the next
    // is placed a little early or late (at most 4 % of a period, so it takes a few marks to get there).
    float nudge = 0.f;
    {
        const int half = juce::jmax (2, (int) (lag / 8.f));
        const auto span = (juce::int64) (lag * 0.5f);
        float here = 0.f, best = 0.f;
        const juce::int64 at = energyPeak (q - span, q + span, half, q, here, best);
        if (here < 0.85f * best) nudge = juce::jlimit (-0.04f * lag, 0.04f * lag, (float) (at - q));
    }
    m.period = lag; m.right = lag + nudge; m.ready = true;
    if (hi - lo > kMaxMarks - 8) ++lo;
    mark (hi) = { m.pos + (double) m.right, m.right, lag, lag, false, false };
    ++hi;
    period = juce::jlimit (minPeriod, maxPeriod, lag);
}

//==============================================================================
// Synthesis: overlap-add

float FormantShifter::grainGain (bool locked) const
{
    // Re-spacing changes how much the grains overlap; this keeps the loudness of a pulsed voice.
    const float r = locked ? 1.f : ratio;
    if (juce::approximatelyEqual (formant, 1.f) && juce::approximatelyEqual (r, 1.f)) return 1.f;
    return std::sqrt (formant / r);
}

// The ready mark nearest to s. When analysis is still catching up (very low notes) the newest ready
// mark is reused; when the voiced run ended before s there is nothing to use (-1).
int FormantShifter::pickSource (double s) const
{
    int best = -1; double bestD = 1.0e30;
    for (int i = hi - 1; i >= lo; --i)
    {
        const auto& m = mark (i);
        if (! m.ready) continue;
        const double d = std::abs (m.pos - s);
        if (d < bestD) { bestD = d; best = i; }
        else if (m.pos < s) break;
    }
    if (best < 0) return -1;
    const auto& b = mark (best);
    if (s - b.pos > 0.75 * (double) b.right && (b.last || best + 1 >= hi || mark (best + 1).ready)) return -1;
    if (b.pos - s > 0.75 * (double) b.left) return -1;
    return best;
}

// Add one grain centred on s. headLen is the length of its fade-in in output samples: the natural
// half period, or less for the first grain of a run squeezed in right behind the output.
void FormantShifter::placeGrain (const Mark& m, double s, float gain, bool first, juce::int64 tOut, double headLen)
{
    const double f = (double) formant;
    const double right = juce::jmax (1.0, (double) m.right) / f;      // fade-out length in output samples
    headLen = juce::jmax (1.0, headLen);
    const juce::int64 newest = now - 1;
    const juce::int64 i0 = juce::jmax (tOut, (juce::int64) std::ceil (s - headLen));
    const juce::int64 i1 = juce::jmin (tOut + size - 2, (juce::int64) std::floor (s + right));
    const juce::int64 centre = (juce::int64) std::ceil (s);

    if (! first)   // between the previous centre and this one the grains carry everything
        for (juce::int64 i = juce::jmax (tOut, (juce::int64) std::ceil (lastS)); i < centre; ++i) edge[(size_t) (i & mask)] = -1.f;

    const double kl = kPiD / headLen, kr = kPiD / right;
    for (juce::int64 i = i0; i <= i1; ++i)
    {
        const double d = (double) i - s;                        // offset from the centre, in output samples
        const float  w = (float) (0.5 + 0.5 * std::cos (d * (d < 0.0 ? kl : kr)));
        const auto   o = (size_t) (i & mask);

        const double pos = m.pos + d * f;                       // where this sample comes from
        const double whole = std::round (pos);
        if (std::abs (pos - whole) < 1.0e-7)
        {
            const auto r = (size_t) (juce::jmin ((juce::int64) whole, newest) & mask);
            for (int ch = 0; ch < channels; ++ch) ola[(size_t) ch][o] += gain * w * input[(size_t) ch][r];
        }
        else
        {
            juce::int64 ip = (juce::int64) std::floor (pos);
            float t = (float) (pos - (double) ip);
            if (ip + 2 > newest) { ip = newest - 2; t = 1.f; }
            for (int ch = 0; ch < channels; ++ch) ola[(size_t) ch][o] += gain * w * readCubic (input[(size_t) ch].data(), ip, t);
        }

        // edge windows: every fade-out (it stays an edge only if no grain follows) and a run's first fade-in
        if ((i >= centre || first) && edge[o] >= 0.f) edge[o] += w;
    }
}

// Begin overlap-adding at the earliest usable mark. The first grain sits exactly on its mark, so its
// fade-in is the input itself and may be as short as the room behind the output allows.
bool FormantShifter::startRun (juce::int64 tOut)
{
    const double f = (double) formant;
    const bool unity = std::abs (ratio - 1.f) < kLockRatio;
    for (int i = lo; i < hi; ++i)
    {
        const auto& m = mark (i);
        if (! m.ready) continue;
        const double natural = (double) m.left / f;
        const double head = juce::jmin (natural, m.pos - lastS, m.pos - (double) tOut);
        if (head < 0.25 * natural || head < 2.0) continue;
        placeGrain (m, m.pos, grainGain (unity), true, tOut, head);
        lastS = m.pos; lastP = juce::jmax (1.f, m.period); lastK = i; running = true;
        return true;
    }
    // analysis running behind the output (very low notes): use the newest ready mark, whole periods later
    if (! unity && tracking && hi - lo >= 2)   // at unity the delayed input is exact: never reuse a stale mark
    {
        const auto& m = mark (hi - 2);
        if (m.ready && ! m.last && m.period >= 1.f)
        {
            const double natural = (double) m.left / f;
            const double need = juce::jmax ((double) (tOut + 1), lastS) + natural;
            const int periods = (int) std::ceil ((need - m.pos) / (double) m.period);
            const double s = m.pos + (double) periods * (double) m.period;
            if (periods >= 1 && periods <= 4)
            {
                placeGrain (m, s, grainGain (false), true, tOut, natural);
                lastS = s; lastP = juce::jmax (1.f, m.period); lastK = hi - 2; running = true;
                return true;
            }
        }
    }
    return false;
}

void FormantShifter::schedule (juce::int64 tOut)
{
    for (int guard = 0; guard < 6; ++guard)
    {
        if (! running)
        {
            if (! startRun (tOut)) return;
            continue;
        }

        const double f = (double) formant;
        const float  r = ratio;
        const bool unity = std::abs (r - 1.f) < kLockRatio;
        int k = -1; double s = 0.0;

        if (unity && lastK >= lo && lastK + 1 < hi && lastS == mark (lastK).pos && ! mark (lastK).last)
        {
            if (! mark (lastK + 1).ready)
            {
                // very low notes: the next mark is not analysed in time. The delayed input tops up this
                // fade-out (exact at unity) and a new run starts on the next mark once it is ready.
                if ((double) (tOut + 1) >= lastS) running = false;
                return;
            }
            // riding the marks: every grain sits on its own mark and the output is the input itself
            k = lastK + 1; s = mark (k).pos;
        }
        else
        {
            s = lastS + (double) lastP / (double) r;
            // nothing is due until the output reaches the previous centre or this grain's first sample
            if ((double) (tOut + 1) < juce::jmin (lastS, s - 1.25 * (double) lastP / f)) return;

            k = pickSource (s);
            bool sameRun = k >= 0;
            for (int i = juce::jmax (lo, lastK); sameRun && i < k; ++i) sameRun = ! mark (i).last;
            if (! sameRun)
            {
                // This voiced run is over. Its last fade-out is topped up by the input, and the next run
                // starts on a mark of its own, which keeps a join at unity exact.
                running = false;
                if (k < 0) return;
                continue;
            }
            if (unity && std::abs (mark (k).pos - s) < 0.6 * (double) mark (k).right)
            {
                // creep onto the mark (at most 3.5 cents of detour)
                const double d = mark (k).pos - s, lim = (double) kLockRatio * (double) mark (k).period;
                s = std::abs (d) <= lim ? mark (k).pos : s + juce::jlimit (-lim, lim, d);
            }
        }

        const auto& m = mark (k);
        const double head = (double) m.left / f;
        const double start = s - head;
        if ((double) (tOut + 1) < juce::jmin (lastS, start)) return;
        if (start < (double) tOut) s += (double) tOut - start;   // never write behind the output

        placeGrain (m, s, grainGain (unity), false, tOut, head);
        lastS = s; lastP = juce::jmax (1.f, m.period); lastK = k;
    }
}

} // namespace vocalyst::dsp
