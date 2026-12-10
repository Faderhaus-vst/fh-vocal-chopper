#include "VocalChopperDsp.h"

using namespace juce;

namespace
{
    // Formanten A E I O U (Hz) und Pegel der drei Bänder
    constexpr float table[5][3] { { 730.0f, 1090.0f, 2440.0f }, { 530.0f, 1840.0f, 2480.0f }, { 270.0f, 2290.0f, 3010.0f },
                                  { 570.0f, 840.0f, 2410.0f },  { 300.0f, 870.0f, 2240.0f } };
    constexpr float bandGain[3] { 1.0f, 0.55f, 0.28f };
}

void VocalChopperDsp::prepare (double sampleRate, int, int)
{
    sr = sampleRate;
    engine.prepare (sr, 1);
    dryL.assign ((size_t) engine.getLatency() + 1, 0.0f);
    dryR.assign ((size_t) engine.getLatency() + 1, 0.0f);
    // Stutter-Puffer: längster Schritt (1/8 bei 40 BPM) = 0,75 s
    capL.assign ((size_t) (0.8 * sr), 0.0f);
    capR.assign ((size_t) (0.8 * sr), 0.0f);
    mixSmooth.reset (sr, 0.03);
    outSmooth.reset (sr, 0.03);
    reset();
}

void VocalChopperDsp::reset()
{
    engine.reset();
    std::fill (dryL.begin(), dryL.end(), 0.0f);
    std::fill (dryR.begin(), dryR.end(), 0.0f);
    std::fill (capL.begin(), capL.end(), 0.0f);
    std::fill (capR.begin(), capR.end(), 0.0f);
    dryPos = 0;
    freePpq = 0.0;
    wasPlaying = false;
    lastStep = -1;
    stepSample = 0;
    env = pitchMix = vowelAmt = 0.0f;
    vowelPos = 0.0f;
    for (auto& c : bp) for (auto& f : c) f.reset();
    filterCount = 0;
    firstBlock = true;
}

void VocalChopperDsp::setVowel (float v, float res)
{
    // v: 0..5 (5 = wieder A), linear zwischen den Vokalen
    v = std::fmod (jmax (0.0f, v), 5.0f);
    const int a = (int) v, b = (a + 1) % 5;
    const float t = v - (float) a;
    for (int k = 0; k < 3; ++k)
    {
        const double f = table[a][k] * std::pow (table[b][k] / table[a][k], t);
        const double q = 5.0 + 14.0 * res + 2.0 * k;
        for (auto& c : bp)
            c[(size_t) k].set (Svf::Mode::bandpass, f, q, 0.0, sr);
    }
}

void VocalChopperDsp::process (AudioBuffer<float>& io, const Transport& tr, const Settings& s)
{
    const int n = io.getNumSamples();
    const int chans = jmin (2, io.getNumChannels());
    if (n == 0 || chans == 0)
        return;

    mixSmooth.setTargetValue (jlimit (0.0f, 1.0f, s.mix));
    outSmooth.setTargetValue (Decibels::decibelsToGain (s.outputDb));
    if (firstBlock)
    {
        mixSmooth.setCurrentAndTargetValue (mixSmooth.getTargetValue());
        outSmooth.setCurrentAndTargetValue (outSmooth.getTargetValue());
        firstBlock = false;
    }

    const double bpm = jlimit (20.0, 400.0, tr.bpm > 0.0 ? tr.bpm : 120.0);
    const double beatsPerSample = bpm / 60.0 / sr;
    // Host läuft: Position vom Host (minus Latenz, damit das Raster auf der Zeitleiste sitzt). Sonst frei.
    if (tr.playing && ! wasPlaying) lastStep = -1;
    wasPlaying = tr.playing;
    double ppq = tr.playing ? tr.ppq - engine.getLatency() * beatsPerSample : freePpq;

    const double stepsPerBeat = s.rate == 0 ? 2.0 : (s.rate == 2 ? 8.0 : 4.0);
    const int len = jlimit (1, numSteps, s.length);
    const double stepSeconds = 1.0 / (stepsPerBeat * bpm / 60.0);
    const float attack = (float) jmax (1.0, s.attackMs * 0.001 * sr);
    const float relCoef = (float) std::exp (-1.0 / jmax (1.0, s.releaseMs * 0.001 * sr / 4.6));
    const float sw = jlimit (0.0f, 1.0f, s.swing) * 0.66f;
    const int div = stutterDivision (s.stutterDiv);
    const double morphBeats = std::array<double, 4> { 0.5, 1.0, 2.0, 4.0 }[(size_t) jlimit (0, 3, s.morphRate)] * jmax (1, tr.beatsPerBar);
    const float glide = 1.0f - std::exp (-1.0f / (float) (0.015 * sr));
    const float pitchGlide = 1.0f - std::exp (-1.0f / (float) (0.005 * sr));
    const int lat = (int) dryL.size() - 1;

    auto* l = io.getWritePointer (0);
    auto* r = io.getWritePointer (chans > 1 ? 1 : 0);
    float peak = 0.0f;
    std::array<float, fhvox::PsolaEngine::maxStreams> out {};

    for (int i = 0; i < n; ++i, ppq += beatsPerSample)
    {
        // Schritt und Phase (mit Swing: jeder zweite Schritt beginnt später)
        const double pos = ppq * stepsPerBeat;
        const double pair = std::floor (pos / 2.0);
        const double within = pos - 2.0 * pair;
        const double boundary = 1.0 + sw;
        int stepAbs;
        double phase;
        if (within < boundary) { stepAbs = (int) (2.0 * pair); phase = within / boundary; }
        else                   { stepAbs = (int) (2.0 * pair) + 1; phase = (within - boundary) / (2.0 - boundary); }
        const double thisLen = stepSeconds * (stepAbs % 2 == 0 ? boundary : 2.0 - boundary);
        const int step = ((stepAbs % len) + len) % len;
        const auto& st = s.steps[(size_t) step];

        if (stepAbs != lastStep)
        {
            lastStep = stepAbs;
            stepSample = 0;
            voices[0].shiftSt = st.pitch;
        }
        voices[0].active = true;

        // Quelle: verzögert trocken oder per PSOLA verschoben (weich überblendet)
        const float inL = l[i], inR = chans > 1 ? r[i] : l[i];
        float dryMono = 0.0f;
        engine.processSample (0.5f * (inL + inR), voices.data(), out.data(), dryMono);
        dryL[(size_t) dryPos] = inL;
        dryR[(size_t) dryPos] = inR;
        const int rd = (dryPos + 1) % (lat + 1);
        const float dL = dryL[(size_t) rd], dR = dryR[(size_t) rd];
        dryPos = rd;

        pitchMix += ((std::abs (st.pitch) > 0.01f ? 1.0f : 0.0f) - pitchMix) * pitchGlide;
        float sL = dL + (out[0] - dL) * pitchMix;
        float sR = dR + (out[0] - dR) * pitchMix;

        // Stutter: den Anfang des Schritts wiederholen
        const int sliceLen = jlimit (16, (int) capL.size() - 1, (int) (thisLen * sr / div));
        if (stepSample < sliceLen)
        {
            capL[(size_t) stepSample] = sL;
            capR[(size_t) stepSample] = sR;
        }
        if (st.stutter && st.on)
        {
            const int k = stepSample % sliceLen;
            const int fade = jmin (sliceLen / 4, (int) (0.0015 * sr));
            float g = 1.0f;
            if (k < fade && stepSample >= sliceLen) g = (float) k / (float) fade;
            else if (k > sliceLen - fade) g = (float) (sliceLen - k) / (float) fade;
            sL = capL[(size_t) k] * g;
            sR = capR[(size_t) k] * g;
        }
        ++stepSample;

        // Vokalfilter
        float vTarget = vowelPos, aTarget = 0.0f;
        if (s.vowelMode == 1)
        {
            vTarget = (float) (std::fmod (ppq / morphBeats, 1.0) * 5.0);
            aTarget = s.vowelAmount;
            vowelPos = vTarget;   // Morph läuft schon stetig
        }
        else if (st.vowel > 0)
        {
            vTarget = (float) (st.vowel - 1);
            aTarget = s.vowelAmount;
            // kürzester Weg auf dem Kreis A..U
            float d = vTarget - vowelPos;
            if (d > 2.5f) vowelPos += 5.0f;
            if (d < -2.5f) vowelPos -= 5.0f;
            vowelPos += (vTarget - vowelPos) * glide;
        }
        if (vowelPos >= 5.0f) vowelPos -= 5.0f;
        if (vowelPos < 0.0f) vowelPos += 5.0f;
        vowelAmt += (aTarget - vowelAmt) * glide;
        if (filterCount-- <= 0)
        {
            filterCount = 32;
            setVowel (vowelPos, s.resonance);
        }
        if (vowelAmt > 1.0e-4f)
        {
            float fl = 0.0f, fr = 0.0f;
            for (int k = 0; k < 3; ++k)
            {
                fl += bp[0][(size_t) k].process (sL) * bandGain[k];
                fr += bp[1][(size_t) k].process (sR) * bandGain[k];
            }
            const float makeup = 2.2f;
            sL += (fl * makeup - sL) * vowelAmt;
            sR += (fr * makeup - sR) * vowelAmt;
        }
        else
            for (int k = 0; k < 3; ++k) { bp[0][(size_t) k].process (sL); bp[1][(size_t) k].process (sR); }

        // Gate-Hüllkurve
        const double t = phase * thisLen * sr;   // Samples seit Schrittbeginn
        const double gateEnd = jlimit (0.1f, 1.0f, s.gate) * thisLen * sr;
        float target = 0.0f;
        if (st.on && t < gateEnd)
            target = (float) jmin (1.0, t / attack);
        env = target >= env ? target : target + (env - target) * relCoef;

        const float m = mixSmooth.getNextValue(), g = outSmooth.getNextValue();
        const float oL = (dL + (sL * env - dL) * m) * g, oR = (dR + (sR * env - dR) * m) * g;
        l[i] = chans > 1 ? oL : 0.5f * (oL + oR);
        if (chans > 1) r[i] = oR;
        peak = jmax (peak, std::abs (oL), std::abs (oR));
        currentStep.store (step);
    }

    if (! tr.playing)
        freePpq = ppq;
    vowelShown.store (vowelPos);
    level.store (peak);
}
