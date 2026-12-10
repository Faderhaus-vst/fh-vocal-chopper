#pragma once

// FH Vocal Chopper: zerhackt die Stimme rhythmisch im Host-Takt. 16 Schritte, je Schritt Gate, Tonhöhe
// (PSOLA, ±12 Halbtöne), Vokal (A E I O U als Formantfilter) und Stutter (Retrigger: der Anfang des Schritts
// wird 2-8-mal wiederholt). Global: Rate (1/8, 1/16, 1/32), Länge, Swing, Gate-Länge, Attack/Release der Slices,
// Vokal-Modus (je Schritt oder A-E-I-O-U-Morph über 1/2-4 Takte), Filter-Anteil und Resonanz, Mix.
// Läuft der Host nicht, läuft das Muster frei im Host-Tempo (120 BPM ohne Host). Latenz 25 ms (PSOLA) - das
// Raster gilt für die Zeitleiste (der Host gleicht die Latenz aus). Ohne JUCE-Processor.

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <vector>
#include "PsolaEngine.h"
#include "Svf.h"

class VocalChopperDsp
{
public:
    static constexpr int numSteps = 16;

    struct Step { bool on = true; float pitch = 0.0f; int vowel = 0; bool stutter = false; };   // vowel 0 = aus, 1..5 = A E I O U

    struct Settings
    {
        std::array<Step, numSteps> steps {};
        int length = 16;
        int rate = 1;               // 0 = 1/8, 1 = 1/16, 2 = 1/32
        float swing = 0.0f;         // 0..1
        float gate = 0.85f;         // Anteil des Schritts, 0.1..1
        float attackMs = 2.0f, releaseMs = 30.0f;
        int stutterDiv = 2;         // Index in {2, 3, 4, 6, 8}
        int vowelMode = 0;          // 0 = je Schritt, 1 = Morph
        int morphRate = 1;          // 0 = 1/2 Takt, 1 = 1 Takt, 2 = 2 Takte, 3 = 4 Takte
        float vowelAmount = 0.8f;   // 0..1
        float resonance = 0.5f;     // 0..1
        float mix = 1.0f;
        float outputDb = 0.0f;
    };

    struct Transport
    {
        bool playing = false;
        double ppq = 0.0;           // Position am Blockanfang (Viertel)
        double bpm = 120.0;
        int beatsPerBar = 4;
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void process (juce::AudioBuffer<float>&, const Transport&, const Settings&);

    int getLatencySamples() const noexcept { return engine.getLatency(); }
    static int stutterDivision (int index) { static const int d[] { 2, 3, 4, 6, 8 }; return d[juce::jlimit (0, 4, index)]; }

    // Anzeige
    int getCurrentStep() const noexcept   { return currentStep.load(); }
    float getVowelPosition() const noexcept { return vowelShown.load(); }
    float getLevel() const noexcept       { return level.load(); }

private:
    struct Formant { float f1, f2, f3; };
    void setVowel (float v, float res);

    double sr = 48000.0;
    fhvox::PsolaEngine engine;
    std::array<fhvox::PsolaEngine::Voice, fhvox::PsolaEngine::maxStreams> voices {};
    std::vector<float> dryL, dryR, capL, capR;
    int dryPos = 0;

    double freePpq = 0.0;
    bool wasPlaying = false;
    int lastStep = -1;
    int stepSample = 0;
    float env = 0.0f, pitchMix = 0.0f, vowelPos = 0.0f, vowelAmt = 0.0f;
    std::array<std::array<Svf, 3>, 2> bp;
    int filterCount = 0;
    juce::SmoothedValue<float> mixSmooth { 1.0f }, outSmooth { 1.0f };
    bool firstBlock = true;

    std::atomic<int> currentStep { -1 };
    std::atomic<float> vowelShown { 0.0f }, level { 0.0f };
};
