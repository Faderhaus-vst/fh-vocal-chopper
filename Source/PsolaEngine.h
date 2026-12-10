#pragma once

// PSOLA-Engine der FH-Stimmeffekte (FH Harmonizer, FH Voice Changer, FH Vocal Chopper), nach dem Verfahren von
// FH Tune: Tonhöhe per YIN (alle ~2 ms) auf der Mono-Summe, Analysemarken im Abstand einer Periode (auf den Gipfeln
// des tiefpassgefilterten Signals), je Stimme Grains (Hann, 2 Perioden bzw. flache Mitte) im Abstand der
// Zielperiode neu gesetzt. Formanten bleiben dabei stehen; der Formant-Faktor streckt den Inhalt jedes Grains,
// ohne seinen Abstand zu ändern - Tonhöhe und Formanten sind getrennt.
//
// Jede Stimme hat: Verschiebung in Halbtönen (relativ zur gesungenen Tonhöhe) ODER eine feste Zieltonhöhe
// (MIDI-Note, z.B. Harmonie aus MIDI oder Roboter-Monoton), Formant-Faktor, Versatz (Timing) und Verstimmung.
// Stimmlose Abschnitte (S, T, Atmen) gehen mit festen 5-ms-Grains durch (Formant-Faktor wirkt dort auch).
// Latenz fest 25 ms (Grains bis ~60 Hz). In allen Repos gleich (Source/PsolaEngine.*).

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace fhvox
{
    /** Tonhöhenerkennung nach YIN, Differenzfunktion über FFT (aus FH Tune). */
    class PitchDetector
    {
    public:
        void prepare (double sampleRate, double minHz, double maxHz);
        int getMaxLength() const noexcept { return 2 * maxLag; }
        int getMaxLag() const noexcept    { return maxLag; }
        int getMinLag() const noexcept    { return minLag; }
        /** Analysiert data[0 .. window + lagMax). Periode in Samples oder 0 (stimmlos). */
        double analyse (const float* data, int window, int lagMax, float& quality);

    private:
        double sampleRate = 48000.0;
        int minLag = 40, maxLag = 800, fftSize = 2048;
        std::unique_ptr<juce::dsp::FFT> fft;
        std::vector<float> fa, fb;
        std::vector<double> prefix, diff;
    };

    class PsolaEngine
    {
    public:
        static constexpr int maxStreams = 6;

        struct Voice
        {
            double shiftSt = 0.0;        // relativ zur gesungenen Tonhöhe (wenn targetMidi < 0)
            double targetMidi = -1.0;    // >= 0: feste Zieltonhöhe (MIDI, Kommazahl) solange stimmhaft
            double detuneCents = 0.0;
            double formant = 1.0;        // Streckung des Grain-Inhalts (>1 = Formanten höher, kleinere Stimme)
            double delaySamples = 0.0;   // Versatz der Analyse (Timing-Streuung, max. ~40 ms)
            bool active = true;
        };

        void prepare (double sampleRate, int numStreams);
        void reset();

        /** Ein Mono-Sample rein; danach out[0..numStreams) = Stimmen zum Zeitpunkt (jetzt - Latenz).
            dry = Eingang zum selben Zeitpunkt (zeitgleich mit den Stimmen). */
        void processSample (float in, const Voice* voices, float* out, float& dry);

        int getLatency() const noexcept { return latency; }
        int getNumStreams() const noexcept { return numStreams; }

        /** Gesungene Tonhöhe (MIDI, Kommazahl) oder 0, wenn stimmlos. */
        double getPitch() const noexcept { return voiced ? pitchNow : 0.0; }
        bool isVoiced() const noexcept   { return voiced; }

    private:
        struct Mark { juce::int64 pos = 0; float period = 0.0f; bool voiced = false; };
        struct Stream
        {
            double nextSyn = 0.0;
            std::vector<float> ola, wsum;
        };

        void runDetector();
        void placeMarks();
        void placeGrain (Stream&, const Voice&);
        float read (double pos) const noexcept;

        double sr = 48000.0;
        int numStreams = 1;
        int latency = 1200, halfMax = 590, unvoicedHop = 238, hop = 96, hopCounter = 0;
        int ringSize = 0, ringMask = 0;
        juce::int64 written = 0;

        std::vector<float> ring, lowpassed, analysis;
        float lp1 = 0.0f, lp2 = 0.0f, lpCoeff = 0.1f;
        PitchDetector detector;

        std::vector<Mark> marks;
        int markHead = 0, markCount = 0;
        juce::int64 lastMarkPos = 0;

        double period = 0.0, pitchNow = 0.0;
        bool voiced = false;
        int missCount = 0, octaveCount = 0;

        std::array<Stream, maxStreams> streams;
    };
}
