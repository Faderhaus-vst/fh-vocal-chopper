// Messprogramm für FH Vocal Chopper - prüft die DSP-Klasse direkt (ohne Host).
#include "VocalChopperDsp.h"
#include "PbTest.h"

using namespace juce;

namespace
{
    constexpr double sr = 48000.0;
    constexpr int block = 512;

    /** Host läuft ab ppq 0 mit 120 BPM (1/16 = 6000 Samples), wenn playing. */
    void run (VocalChopperDsp& dsp, pbtest::Buffer& io, const VocalChopperDsp::Settings& s, bool playing = true)
    {
        for (int start = 0; start < io.getNumSamples(); start += block)
        {
            AudioBuffer<float> view (io.getArrayOfWritePointers(), io.getNumChannels(), start, jmin (block, io.getNumSamples() - start));
            VocalChopperDsp::Transport t;
            t.playing = playing;
            t.bpm = 120.0;
            t.ppq = start / sr * 2.0;
            dsp.process (view, t, s);
        }
    }

    VocalChopperDsp::Settings pattern (const char* gates)
    {
        VocalChopperDsp::Settings s;
        for (int i = 0; i < 16; ++i)
            s.steps[(size_t) i].on = gates[i] == 'x';
        s.gate = 1.0f;
        s.attackMs = 1.0f;
        s.releaseMs = 5.0f;
        return s;
    }

    float rmsRange (const pbtest::Buffer& b, int from, int to) { return pbtest::rms (b, from, to - from); }
}

int main()
{
    pbtest::Report r ("FH Vocal Chopper");
    VocalChopperDsp probe;
    probe.prepare (sr, block, 2);
    const int L = probe.getLatencySamples();
    constexpr int step = 6000;

    //--- 1. Gate im Host-Takt -----------------------------------------------------------
    {
        VocalChopperDsp dsp;
        dsp.prepare (sr, block, 2);
        auto s = pattern ("x.x.x.x.x.x.x.x.");
        s.gate = 0.85f;
        auto x = pbtest::sine (220.0, 1.0, sr, 0.5f);
        run (dsp, x, s);
        const float on = rmsRange (x, L + 1000, L + 4500), off = rmsRange (x, L + step + 1000, L + 2 * step - 1000);
        r.check (on > 0.3f && off < on * 0.01f, "Gate 1/16 bei 120 BPM: Schritt 1 an (" + pbtest::fmt (pbtest::toDb (on), 1) + " dB), Schritt 2 aus ("
                                                     + pbtest::fmt (pbtest::toDb (off), 1) + " dB)");
        const float tail = rmsRange (x, L + 5300, L + 5900);
        r.check (tail < on * 0.1f, "Gate 85 %: Ende des Schritts ist leise");
        r.check (dsp.getCurrentStep() >= 0, "Lauflicht meldet den Schritt");
    }

    //--- 2. Swing ------------------------------------------------------------------------
    {
        auto onset = [&] (float swing)
        {
            VocalChopperDsp dsp;
            dsp.prepare (sr, block, 2);
            auto s = pattern (".x.x.x.x.x.x.x.x");
            s.swing = swing;
            auto x = pbtest::sine (220.0, 0.6, sr, 0.5f);
            run (dsp, x, s);
            for (int i = L + 200; i < x.getNumSamples(); ++i)
                if (std::abs (x.getSample (0, i)) > 0.1f)
                    return i - L;
            return -1;
        };
        const int straight = onset (0.0f), swung = onset (1.0f);
        r.check (std::abs (straight - step) < 200, "ohne Swing: Schritt 2 beginnt nach 1/16 (" + String (straight) + " Samples)");
        r.check (std::abs (swung - (int) (1.66 * step)) < 300, "Swing 100 %: Schritt 2 beginnt 66 % später (" + String (swung) + " Samples)");
    }

    //--- 3. Tonhöhe je Schritt -------------------------------------------------------------
    {
        VocalChopperDsp dsp;
        dsp.prepare (sr, block, 2);
        auto s = pattern ("xxxxxxxxxxxxxxxx");
        for (int i = 0; i < 16; ++i) s.steps[(size_t) i].pitch = (i < 8 ? 12.0f : 0.0f);
        auto x = pbtest::silence (2.0, sr);   // 16 Schritte = 2 s bei 120 BPM
        for (int i = 0; i < x.getNumSamples(); ++i)
        {
            float v = 0.0f;
            for (int h = 1; h <= 5; ++h) v += (0.3f / h) * (float) std::sin (MathConstants<double>::twoPi * 220.0 * h * i / sr);
            x.setSample (0, i, v); x.setSample (1, i, v);
        }
        run (dsp, x, s);
        const int a = L + 2 * step, len = 4 * step;
        const float up = pbtest::magnitudeAt (x, 440.0, sr, 0, a, len), base = pbtest::magnitudeAt (x, 220.0, sr, 0, a, len);
        const float laterBase = pbtest::magnitudeAt (x, 220.0, sr, 0, L + 9 * step, 4 * step);
        r.check (up > 3.0f * base, "Schritte 1-8 mit +12: A3 klingt als A4");
        r.check (laterBase > 0.05f, "Schritte 9-16 ohne Tonhöhe: A3 bleibt");
    }

    //--- 4. Stutter -----------------------------------------------------------------------
    {
        VocalChopperDsp dsp;
        dsp.prepare (sr, block, 2);
        auto s = pattern ("xxxxxxxxxxxxxxxx");
        s.steps[2].stutter = true;
        s.stutterDiv = 2;   // 4x -> Slice 1500 Samples
        auto x = pbtest::noise (0.6, sr, 0.5f);
        run (dsp, x, s);
        const int s2 = L + 2 * step;
        float diff = 0.0f, ref = 0.0f;
        for (int i = 200; i < 1300; ++i)
        {
            diff = jmax (diff, std::abs (x.getSample (0, s2 + i) - x.getSample (0, s2 + 1500 + i)));
            ref = jmax (ref, std::abs (x.getSample (0, s2 + i)));
        }
        r.check (ref > 0.1f && diff < 1.0e-4f, "Stutter 4x: zweite Slice wiederholt die erste (Abweichung " + pbtest::fmt (diff, 6) + ")");
        float other = 0.0f;
        for (int i = 200; i < 1300; ++i)
            other = jmax (other, std::abs (x.getSample (0, s2 + step + i) - x.getSample (0, s2 + step + 1500 + i)));
        r.check (other > 0.1f, "Schritt ohne Stutter wiederholt nichts");
    }

    //--- 5. Vokalfilter -------------------------------------------------------------------
    {
        auto ratio = [&] (int vowel)
        {
            VocalChopperDsp dsp;
            dsp.prepare (sr, block, 2);
            auto s = pattern ("xxxxxxxxxxxxxxxx");
            for (auto& st : s.steps) st.vowel = vowel;
            s.vowelAmount = 1.0f;
            auto x = pbtest::noise (1.0, sr, 0.3f);
            run (dsp, x, s);
            const int a = (int) (0.3 * sr);
            float lo = 0.0f, hi = 0.0f;
            for (double f = 650.0; f < 820.0; f += 10.0) lo += pbtest::magnitudeAt (x, f, sr, 0, a);
            for (double f = 2150.0; f < 2400.0; f += 10.0) hi += pbtest::magnitudeAt (x, f, sr, 0, a);
            return lo / jmax (1.0e-9f, hi);
        };
        const float a = ratio (1), i = ratio (3);
        r.check (a > 4.0f * i, "Vokal A gegen I: 730 Hz / 2,3 kHz um " + pbtest::fmt (pbtest::toDb (a / i), 1) + " dB verschieden");
    }

    //--- 6. Ohne laufenden Host: frei im Tempo -------------------------------------------
    {
        VocalChopperDsp dsp;
        dsp.prepare (sr, block, 2);
        auto s = pattern ("x.x.x.x.x.x.x.x.");
        auto x = pbtest::sine (220.0, 1.0, sr, 0.5f);
        run (dsp, x, s, false);
        float lo = 1.0f, hi = 0.0f;
        for (int k = 2; k < 7; ++k)
        {
            const float v = rmsRange (x, k * step + 1000, k * step + 3000);
            lo = jmin (lo, v); hi = jmax (hi, v);
        }
        r.check (hi > 0.3f && lo < 0.01f, "Host gestoppt: Muster läuft frei weiter");
    }

    //--- 7. Mix 0, keine NaN, Stille ----------------------------------------------------
    {
        VocalChopperDsp dsp;
        dsp.prepare (sr, block, 2);
        auto s = pattern ("x...x...x...x...");
        s.mix = 0.0f;
        s.steps[0].pitch = 7.0f;
        s.steps[0].stutter = true;
        s.steps[4].vowel = 2;
        auto x = pbtest::noise (0.5, sr, 0.5f);
        const auto ref = x;
        run (dsp, x, s);
        float diff = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = L; i < x.getNumSamples(); ++i)
                diff = jmax (diff, std::abs (x.getSample (ch, i) - ref.getSample (ch, i - L)));
        r.check (diff == 0.0f, "Mix 0: Ausgang = Eingang um 25 ms verzögert (Abweichung " + pbtest::fmt (diff, 9) + ")");

        bool finite = true;
        for (int rate = 0; rate < 3; ++rate)
            for (int mode = 0; mode < 2; ++mode)
            {
                VocalChopperDsp d;
                d.prepare (sr, block, 2);
                auto t = pattern ("xx.xs.xx.xxx.x.x");
                for (int i = 0; i < 16; ++i)
                {
                    t.steps[(size_t) i].pitch = (float) ((i * 5) % 25 - 12);
                    t.steps[(size_t) i].vowel = i % 6;
                    t.steps[(size_t) i].stutter = i % 3 == 0;
                }
                t.rate = rate; t.vowelMode = mode; t.swing = 1.0f; t.resonance = 1.0f; t.stutterDiv = 4; t.outputDb = 12.0f;
                auto a = pbtest::noise (0.5, sr, 1.0f, 2, rate * 2 + mode + 1);
                run (d, a, t);
                finite = finite && pbtest::allFinite (a);
            }
        r.check (finite, "keine NaN/Inf: alle Raten, Schritt- und Morph-Vokale, Resonanz 100 %, Swing 100 %");

        VocalChopperDsp q;
        q.prepare (sr, block, 2);
        auto z = pbtest::silence (0.5, sr);
        run (q, z, pattern ("xxxxxxxxxxxxxxxx"));
        r.check (pbtest::peak (z) < 1.0e-6f, "Stille bleibt still");
    }

    return r.finish();
}
