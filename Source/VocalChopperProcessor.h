#pragma once

#include "PbPlugin.h"
#include "VocalChopperDsp.h"

/** FH Vocal Chopper: Schrittmuster im Host-Takt (Gate, Tonhöhe, Vokal, Stutter je Schritt). Latenz 25 ms (gemeldet). */
class VocalChopperProcessor : public pb::Processor
{
public:
    VocalChopperProcessor() : pb::Processor (createLayout()) {}

    static constexpr int numSteps = VocalChopperDsp::numSteps;
    static juce::String sid (const char* base, int i) { return juce::String (base) + juce::String (i + 1); }
    static const juce::StringArray& vowelKeys()
    {
        static const juce::StringArray k { "choice.vowel.off", "choice.vowel.a", "choice.vowel.e", "choice.vowel.i", "choice.vowel.o", "choice.vowel.u" };
        return k;
    }

    static pb::Layout createLayout()
    {
        pb::Layout l;
        l.add (pb::choiceParam ("rate", "param.rate", { "choice.rate.8", "choice.rate.16", "choice.rate.32" }, 1));
        l.add (pb::floatParam ("length", "param.length", 1.0f, 16.0f, 16.0f, {}, 0.0f, 0));
        l.add (pb::percentParam ("swing", "param.swing", 0.0f));
        l.add (pb::floatParam ("gate", "param.gate", 10.0f, 100.0f, 85.0f, "%", 0.0f, 0));
        l.add (pb::msParam ("attack", "param.attack", 0.5f, 50.0f, 2.0f));
        l.add (pb::msParam ("release", "param.release", 2.0f, 300.0f, 30.0f));
        l.add (pb::choiceParam ("stutterDiv", "param.stutterDiv", { "choice.div.2", "choice.div.3", "choice.div.4", "choice.div.6", "choice.div.8" }, 2));
        l.add (pb::choiceParam ("vowelMode", "param.vowelMode", { "choice.vowelMode.steps", "choice.vowelMode.morph" }, 0));
        l.add (pb::choiceParam ("morphRate", "param.morphRate", { "choice.morph.half", "choice.morph.1", "choice.morph.2", "choice.morph.4" }, 1));
        l.add (pb::percentParam ("vowelAmt", "param.vowelAmt", 0.8f));
        l.add (pb::percentParam ("resonance", "param.resonance", 0.5f));
        l.add (pb::percentParam ("mix", "param.mix", 1.0f));
        l.add (pb::dbParam ("output", "param.output", -24.0f, 12.0f, 0.0f));
        for (int i = 0; i < numSteps; ++i)
        {
            const bool on = (i % 4) != 1;   // Standard: 1 . 1 1 je Viertel
            l.add (pb::boolParam (sid ("on", i), sid ("param.on.", i), on));
            l.add (pb::floatParam (sid ("pt", i), sid ("param.pt.", i), -12.0f, 12.0f, 0.0f, "st", 0.0f, 0));
            l.add (pb::choiceParam (sid ("vw", i), sid ("param.vw.", i), vowelKeys(), 0));
            l.add (pb::boolParam (sid ("st", i), sid ("param.st.", i), false));
        }
        return l;
    }

    juce::StringArray getEditorParameters() const override { return { "mix" }; }
    juce::Colour getPluginColour() const override { return juce::Colour (0xffff4f9a); }
    juce::AudioProcessorEditor* createEditor() override;

    /** Muster als Text: Gate "x-" , Tonhöhen, Vokale "AEIOU-", Stutter "s-" je Schritt. */
    static std::vector<pb::Preset::Value> pattern (const char* gates, std::initializer_list<int> pitches = {},
                                                    const char* vowels = nullptr, const char* stutters = nullptr)
    {
        std::vector<pb::Preset::Value> v;
        for (int i = 0; i < numSteps; ++i)
        {
            v.emplace_back (sid ("on", i).toRawUTF8(), gates[i] == 'x' ? 1.0f : 0.0f);
            if (i < (int) pitches.size() && *(pitches.begin() + i) != 0)
                v.emplace_back (sid ("pt", i).toRawUTF8(), (float) *(pitches.begin() + i));
            if (vowels != nullptr)
            {
                const int k = juce::String ("-AEIOU").indexOfChar ((juce::juce_wchar) vowels[i]);
                if (k > 0) v.emplace_back (sid ("vw", i).toRawUTF8(), (float) k);
            }
            if (stutters != nullptr && stutters[i] == 's')
                v.emplace_back (sid ("st", i).toRawUTF8(), 1.0f);
        }
        return v;
    }

    static std::vector<pb::Preset::Value> with (std::vector<pb::Preset::Value> a, std::initializer_list<pb::Preset::Value> extra)
    {
        for (auto& e : extra) a.push_back (e);
        return a;
    }

    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "cat.gate",   "preset.tranceGate",  with (pattern ("x-xxx-xxx-xxx-xx"), { { "gate", 70 }, { "attack", 1 }, { "release", 15 } }) },
            { "cat.gate",   "preset.halfTimeStutter", with (pattern ("xxxxxxxxxxxxxxxx", {}, nullptr, "---s---s----s-ss"),
                                                            { { "rate", 0 }, { "stutterDiv", 2 }, { "gate", 100 }, { "release", 10 } }) },
            { "cat.vowel",  "preset.vowelBounce", with (pattern ("xxxxxxxxxxxxxxxx", {}, "AEIOUOIEAEIOUOIE"),
                                                       { { "rate", 0 }, { "gate", 95 }, { "vowelAmt", 90 }, { "resonance", 60 } }) },
            { "cat.vowel",  "preset.formantMorph", with (pattern ("xxxxxxxxxxxxxxxx"), { { "vowelMode", 1 }, { "morphRate", 1 }, { "gate", 100 }, { "vowelAmt", 75 } }) },
            { "cat.lead",   "preset.chopLead",    with (pattern ("xx-xx-x-xx-xxx-x", { 0, 0, 0, 12, 7, 0, 5, 0, 0, 3, 0, 7, 12, 10, 0, 5 }, nullptr, "---------------s"),
                                                       { { "gate", 60 }, { "attack", 1 }, { "release", 12 }, { "swing", 15 } }) },
            { "cat.lead",   "preset.pitchLadder", with (pattern ("xxxxxxxxxxxxxxxx", { 0, 2, 4, 5, 7, 9, 11, 12, 12, 11, 9, 7, 5, 4, 2, 0 }),
                                                       { { "gate", 75 }, { "release", 20 } }) },
        };
    }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
        setDspLatency (dsp.getLatencySamples());
    }
    void resetDsp() override { dsp.reset(); }

    void processDsp (juce::AudioBuffer<float>& buffer) override
    {
        VocalChopperDsp::Transport t;
        if (auto* ph = getPlayHead())
            if (const auto pos = ph->getPosition())
            {
                t.playing = pos->getIsPlaying();
                if (const auto b = pos->getBpm()) t.bpm = *b;
                if (const auto q = pos->getPpqPosition()) t.ppq = *q;
                if (const auto ts = pos->getTimeSignature()) t.beatsPerBar = juce::jmax (1, ts->numerator);
            }
        hostBpm.store (t.bpm);
        hostPlaying.store (t.playing);
        dsp.process (buffer, t, settings());
    }

    VocalChopperDsp::Settings settings() const
    {
        VocalChopperDsp::Settings s;
        for (int i = 0; i < numSteps; ++i)
        {
            auto& st = s.steps[(size_t) i];
            st.on = param (sid ("on", i)) > 0.5f;
            st.pitch = std::round (param (sid ("pt", i)));
            st.vowel = juce::roundToInt (param (sid ("vw", i)));
            st.stutter = param (sid ("st", i)) > 0.5f;
        }
        s.length = juce::roundToInt (param ("length"));
        s.rate = juce::roundToInt (param ("rate"));
        s.swing = param ("swing");
        s.gate = param ("gate") / 100.0f;
        s.attackMs = param ("attack");
        s.releaseMs = param ("release");
        s.stutterDiv = juce::roundToInt (param ("stutterDiv"));
        s.vowelMode = juce::roundToInt (param ("vowelMode"));
        s.morphRate = juce::roundToInt (param ("morphRate"));
        s.vowelAmount = param ("vowelAmt");
        s.resonance = param ("resonance");
        s.mix = param ("mix");
        s.outputDb = param ("output");
        return s;
    }

    const VocalChopperDsp& getDsp() const noexcept { return dsp; }
    double getHostBpm() const noexcept { return hostBpm.load(); }
    bool isHostPlaying() const noexcept { return hostPlaying.load(); }

private:
    VocalChopperDsp dsp;
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> hostPlaying { false };
};
