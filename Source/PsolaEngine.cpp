#include "PsolaEngine.h"

#include <cmath>

using namespace juce;

namespace fhvox
{
//==============================================================================
// YIN (aus FH Tune)

void PitchDetector::prepare (double newSampleRate, double minHz, double maxHz)
{
    sampleRate = newSampleRate;
    minLag = jmax (2, (int) std::floor (sampleRate / maxHz));
    maxLag = (int) std::ceil (sampleRate / minHz);
    fftSize = (int) nextPowerOfTwo (2 * maxLag);
    fft = std::make_unique<dsp::FFT> ((int) std::round (std::log2 ((double) fftSize)));
    fa.assign ((size_t) (2 * fftSize), 0.0f);
    fb.assign ((size_t) (2 * fftSize), 0.0f);
    prefix.assign ((size_t) (2 * maxLag + 2), 0.0);
    diff.assign ((size_t) (maxLag + 2), 0.0);
}

double PitchDetector::analyse (const float* data, int window, int lagMax, float& quality)
{
    quality = 0.0f;
    lagMax = jlimit (minLag + 2, maxLag, lagMax);
    window = jlimit (minLag, maxLag, window);
    const int total = window + lagMax;

    prefix[0] = 0.0;
    for (int i = 0; i < total; ++i)
        prefix[(size_t) i + 1] = prefix[(size_t) i] + (double) data[i] * data[i];

    const double e0 = prefix[(size_t) window];
    if (e0 / window < 1.0e-7)
        return 0.0;

    std::fill (fa.begin(), fa.end(), 0.0f);
    std::fill (fb.begin(), fb.end(), 0.0f);
    std::copy (data, data + total, fa.begin());
    std::copy (data, data + window, fb.begin());
    fft->performRealOnlyForwardTransform (fa.data());
    fft->performRealOnlyForwardTransform (fb.data());
    for (int k = 0; k < fftSize; ++k)
    {
        const float ar = fa[(size_t) (2 * k)], ai = fa[(size_t) (2 * k + 1)];
        const float br = fb[(size_t) (2 * k)], bi = fb[(size_t) (2 * k + 1)];
        fa[(size_t) (2 * k)]     = br * ar + bi * ai;
        fa[(size_t) (2 * k + 1)] = br * ai - bi * ar;
    }
    fft->performRealOnlyInverseTransform (fa.data());
    if (fa[0] <= 0.0f)
        return 0.0;
    const double scale = e0 / fa[0];

    double running = 0.0;
    diff[0] = 1.0;
    for (int t = 1; t <= lagMax; ++t)
    {
        const double et = prefix[(size_t) (t + window)] - prefix[(size_t) t];
        const double d = jmax (0.0, e0 + et - 2.0 * scale * fa[(size_t) t]);
        running += d;
        diff[(size_t) t] = running > 0.0 ? d * t / running : 1.0;
    }

    constexpr double threshold = 0.12;
    int best = -1;
    for (int t = minLag; t < lagMax; ++t)
        if (diff[(size_t) t] < threshold)
        {
            while (t + 1 < lagMax && diff[(size_t) t + 1] < diff[(size_t) t])
                ++t;
            best = t;
            break;
        }

    if (best < 0)
    {
        best = minLag;
        for (int t = minLag; t < lagMax; ++t)
            if (diff[(size_t) t] < diff[(size_t) best])
                best = t;
        if (diff[(size_t) best] > 0.3)
        {
            quality = (float) (1.0 - diff[(size_t) best]);
            return 0.0;
        }
    }

    for (int mult : { 2, 3 })
    {
        const int centre = best * mult, span = jmax (2, centre / 25);
        if (centre + span >= lagMax)
            break;
        int cand = centre - span;
        for (int t = centre - span; t <= centre + span; ++t)
            if (diff[(size_t) t] < diff[(size_t) cand])
                cand = t;
        if (diff[(size_t) best] > 0.04 && diff[(size_t) cand] < 0.5 * diff[(size_t) best] && diff[(size_t) cand] < threshold)
        {
            best = cand;
            break;
        }
    }

    if (best <= minLag || best >= lagMax - 1)
        return 0.0;

    const double a = diff[(size_t) best - 1], b = diff[(size_t) best], c = diff[(size_t) best + 1];
    const double denom = a - 2.0 * b + c;
    const double delta = denom > 1.0e-12 ? jlimit (-1.0, 1.0, 0.5 * (a - c) / denom) : 0.0;
    quality = (float) jlimit (0.0, 1.0, 1.0 - b);
    return (double) best + delta;
}

//==============================================================================
void PsolaEngine::prepare (double sampleRate, int streamsWanted)
{
    sr = sampleRate;
    numStreams = jlimit (1, maxStreams, streamsWanted);
    hop = jmax (16, (int) std::round (0.002 * sr));
    detector.prepare (sr, 55.0, 1100.0);
    latency = (int) std::round (0.025 * sr);
    halfMax = latency / 2 - 2;
    unvoicedHop = jmin (halfMax, (int) std::round (0.005 * sr) - 2);

    const int maxDelay = (int) std::ceil (0.045 * sr);
    ringSize = (int) nextPowerOfTwo (detector.getMaxLength() + 2 * latency + maxDelay + 2 * detector.getMaxLag() + 512);
    ringMask = ringSize - 1;
    ring.assign ((size_t) ringSize, 0.0f);
    lowpassed.assign ((size_t) ringSize, 0.0f);
    analysis.assign ((size_t) detector.getMaxLength() + 4, 0.0f);
    marks.assign (1024, {});
    for (auto& s : streams)
    {
        s.ola.assign ((size_t) ringSize, 0.0f);
        s.wsum.assign ((size_t) ringSize, 0.0f);
    }
    reset();
}

void PsolaEngine::reset()
{
    std::fill (ring.begin(), ring.end(), 0.0f);
    std::fill (lowpassed.begin(), lowpassed.end(), 0.0f);
    for (auto& s : streams)
    {
        std::fill (s.ola.begin(), s.ola.end(), 0.0f);
        std::fill (s.wsum.begin(), s.wsum.end(), 0.0f);
        s.nextSyn = 0.0;
    }
    written = 0;
    hopCounter = 0;
    markHead = markCount = 0;
    lastMarkPos = 0;
    lp1 = lp2 = 0.0f;
    period = pitchNow = 0.0;
    voiced = false;
    missCount = octaveCount = 0;
}

float PsolaEngine::read (double pos) const noexcept
{
    const auto i = (int64) std::floor (pos);
    const auto frac = (float) (pos - (double) i);
    const float a = ring[(size_t) (i & ringMask)], b = ring[(size_t) ((i + 1) & ringMask)];
    return a + frac * (b - a);
}

void PsolaEngine::runDetector()
{
    int window = detector.getMaxLag(), lagMax = detector.getMaxLag();
    if (voiced && period > 0.0)
    {
        lagMax = jmin (detector.getMaxLag(), (int) std::ceil (2.3 * period));
        window = jlimit (detector.getMinLag() * 2, detector.getMaxLag(), (int) std::ceil (2.0 * period));
    }
    const int total = window + lagMax;
    const int64 start = written - total;
    for (int i = 0; i < total; ++i)
        analysis[(size_t) i] = ring[(size_t) ((start + i) & ringMask)];

    float quality = 0.0f;
    double p = detector.analyse (analysis.data(), window, lagMax, quality);

    if (p > 0.0 && voiced && period > 0.0)
    {
        const double r = p / period;
        const bool octave = std::abs (r - 0.5) < 0.06 || std::abs (r - 2.0) < 0.24 || std::abs (r - 1.0 / 3.0) < 0.04;
        if (octave && ++octaveCount * hop < (int) (0.030 * sr))
            p = period;
        else
            octaveCount = 0;
    }

    if (p > 0.0)
    {
        missCount = 0;
        voiced = true;
        period = p;
        pitchNow = 69.0 + 12.0 * std::log2 (sr / (p * 440.0));
        const double f0 = sr / p;
        lpCoeff = (float) (1.0 - std::exp (-MathConstants<double>::twoPi * jmin (f0, 0.45 * sr) / sr));
    }
    else if (! (voiced && ++missCount <= 4))
    {
        voiced = false;
        period = 0.0;
        lpCoeff = (float) (1.0 - std::exp (-MathConstants<double>::twoPi * 300.0 / sr));
    }
}

void PsolaEngine::placeMarks()
{
    const int64 newest = written - 1;
    if (lastMarkPos < newest - ringSize / 2)
        lastMarkPos = newest - latency;

    for (;;)
    {
        const bool v = voiced && period > 0.0;
        const double step = v ? period : (double) unvoicedHop;
        const int radius = v ? (int) (0.25 * period) : 0;
        const int64 candidate = lastMarkPos + (int64) std::llround (step);
        if (candidate + radius > newest)
            break;

        int64 pos = candidate;
        if (radius > 0)
        {
            float best = -1.0e9f;
            for (int64 p = candidate - radius; p <= candidate + radius; ++p)
            {
                const float value = lowpassed[(size_t) (p & ringMask)];
                if (value > best && p > lastMarkPos + (int64) (0.5 * step))
                {
                    best = value;
                    pos = p;
                }
            }
        }
        marks[(size_t) markHead] = { pos, (float) step, v };
        markHead = (markHead + 1) % (int) marks.size();
        markCount = jmin (markCount + 1, (int) marks.size());
        lastMarkPos = pos;
    }
}

void PsolaEngine::placeGrain (Stream& s, const Voice& v)
{
    const int64 newest = written - 1;
    const int64 tau = newest - latency;
    const auto centre = (int64) std::llround (s.nextSyn);
    const double analysisTime = s.nextSyn - jlimit (0.0, 0.045 * sr, v.delaySamples);
    const double f = jlimit (0.25, 4.0, v.formant);
    const double fmax = jmax (1.0, f);
    const int leftRoom = (int) (centre - tau - 1);

    const Mark* chosen = nullptr;
    double bestDist = 1.0e18;
    int chosenHalf = 0;
    for (int i = 1; i <= markCount; ++i)
    {
        const auto& m = marks[(size_t) ((markHead - i + (int) marks.size()) % (int) marks.size())];
        const double dist = std::abs ((double) m.pos - analysisTime);
        if (chosen != nullptr && (double) m.pos < analysisTime && dist > bestDist)
            break;
        const int half = jmin (m.voiced ? (int) std::lround (m.period) : unvoicedHop, halfMax, leftRoom);
        if ((double) m.pos + half * fmax + 1.0 > (double) newest)
            continue;
        if (dist < bestDist)
        {
            bestDist = dist;
            chosen = &m;
            chosenHalf = half;
        }
    }

    if (chosen == nullptr || chosenHalf < 8)
    {
        s.nextSyn += unvoicedHop;
        return;
    }

    const int half = chosenHalf;
    double spacing = (double) unvoicedHop;
    if (chosen->voiced)
    {
        const double cents = v.detuneCents * 0.01;
        if (v.targetMidi >= 0.0)
            spacing = sr / (440.0 * std::pow (2.0, (v.targetMidi + cents - 69.0) / 12.0));
        else
            spacing = (voiced && period > 0.0 ? period : (double) chosen->period) / std::pow (2.0, (v.shiftSt + cents) / 12.0);
        spacing = jlimit (16.0, (double) halfMax * 2.0, spacing);
    }

    int ramp = half;
    if (chosen->voiced && half < (int) std::lround (chosen->period))
        ramp = jlimit (8, half, (int) std::lround (2.0 * half - spacing));
    const int flat = half - ramp;
    const double invRamp = MathConstants<double>::pi / ramp;

    for (int k = -half + 1; k < half; ++k)
    {
        const int a = std::abs (k);
        const auto w = a <= flat ? 1.0f : (float) (0.5 + 0.5 * std::cos ((a - flat) * invRamp));
        const auto idx = (size_t) ((centre + k) & ringMask);
        s.ola[idx] += w * read ((double) chosen->pos + k * f);
        s.wsum[idx] += w;
    }
    s.nextSyn += spacing;
}

void PsolaEngine::processSample (float in, const Voice* voices, float* out, float& dry)
{
    const auto w = (size_t) (written & ringMask);
    ring[w] = in;
    lp1 += lpCoeff * (in - lp1);
    lp2 += lpCoeff * (lp1 - lp2);
    lowpassed[w] = lp2;
    ++written;

    if (++hopCounter >= hop)
    {
        hopCounter = 0;
        runDetector();
    }
    placeMarks();

    const int64 tau = written - 1 - latency;
    const auto t = (size_t) (tau & ringMask);
    for (int i = 0; i < numStreams; ++i)
    {
        auto& s = streams[(size_t) i];
        const auto& v = voices[i];
        if (v.active)
        {
            if (s.nextSyn < (double) tau + 1.0)
                s.nextSyn = (double) (tau + halfMax + 1);
            while (s.nextSyn - halfMax - 1.0 <= (double) tau)
                placeGrain (s, v);
            out[i] = s.ola[t] / jmax (s.wsum[t], 1.0f);
        }
        else
        {
            s.nextSyn = 0.0;
            out[i] = 0.0f;
        }
        s.ola[t] = s.wsum[t] = 0.0f;
    }
    dry = ring[t];
}
}
