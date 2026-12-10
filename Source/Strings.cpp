// FH Vocal Chopper: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: PB Kit\I18N.md.
// Die 64 Schritt-Parameter ("param.on.1" ... "param.st.16") werden unten erzeugt.
#include "PbI18n.h"
#include <string>
#include <deque>

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table = []
    {
        Table t {
            { "param.rate",       "Rate",            "Raster" },
            { "param.length",     "Length",          "Länge" },
            { "param.swing",      "Swing",           "Swing" },
            { "param.gate",       "Gate",            "Gate" },
            { "param.attack",     "Attack",          "Attack" },
            { "param.release",    "Release",         "Release" },
            { "param.stutterDiv", "Stutter",         "Stutter" },
            { "param.vowelMode",  "Vowel Mode",      "Vokal-Modus" },
            { "param.morphRate",  "Morph Rate",      "Morph-Tempo" },
            { "param.vowelAmt",   "Vowel",           "Vokal" },
            { "param.resonance",  "Resonance",       "Resonanz" },
            { "param.mix",        "Mix",             "Mix" },
            { "param.output",     "Output",          "Ausgang" },

            { "choice.rate.8",    "1/8",   "1/8" },
            { "choice.rate.16",   "1/16",  "1/16" },
            { "choice.rate.32",   "1/32",  "1/32" },
            { "choice.div.2",     "2x",    "2x" },
            { "choice.div.3",     "3x",    "3x" },
            { "choice.div.4",     "4x",    "4x" },
            { "choice.div.6",     "6x",    "6x" },
            { "choice.div.8",     "8x",    "8x" },
            { "choice.vowelMode.steps", "Per step", "Je Schritt" },
            { "choice.vowelMode.morph", "Morph",    "Morph" },
            { "choice.morph.half", "1/2 bar", "1/2 Takt" },
            { "choice.morph.1",    "1 bar",   "1 Takt" },
            { "choice.morph.2",    "2 bars",  "2 Takte" },
            { "choice.morph.4",    "4 bars",  "4 Takte" },
            { "choice.vowel.off",  "-",  "-" },
            { "choice.vowel.a",    "A",  "A" },
            { "choice.vowel.e",    "E",  "E" },
            { "choice.vowel.i",    "I",  "I" },
            { "choice.vowel.o",    "O",  "O" },
            { "choice.vowel.u",    "U",  "U" },

            { "ui.pattern",    "Pattern",            "Muster" },
            { "ui.gate",       "Gate",               "Gate" },
            { "ui.pitch",      "Pitch",              "Tonhöhe" },
            { "ui.vowel",      "Vowel",              "Vokal" },
            { "ui.stutter",    "Stutter",            "Stutter" },
            { "ui.rhythm",     "Rhythm",             "Rhythmus" },
            { "ui.slices",     "Slices",             "Schnitte" },
            { "ui.vfilter",    "Vowel filter",       "Vokalfilter" },
            { "ui.out",        "Output",             "Ausgang" },
            { "ui.gateLen",    "Gate length",        "Gate-Länge" },
            { "ui.running",    "Host running",       "Host läuft" },
            { "ui.freeRun",    "Free run",           "Freier Lauf" },
            { "ui.hint",       "Click toggles · drag paints · right-click resets a step",
                               "Klick schaltet · Ziehen malt · Rechtsklick setzt zurück" },
            { "route.voice",   "Voice",              "Stimme" },
            { "route.midi",    "MIDI",               "MIDI" },
            { "route.sc",      "Sidechain",          "Sidechain" },
            { "inout",         "In · Out",           "Ein · Aus" },
            { "tip.swing",     "Delays every second step",                     "Verzögert jeden zweiten Schritt" },
            { "tip.gate",      "How long each slice sounds within its step",   "Wie lang jede Slice innerhalb ihres Schritts klingt" },
            { "tip.stutterDiv", "Stutter steps repeat their start this often", "Stutter-Schritte wiederholen ihren Anfang so oft" },

            { "cat.gate",              "Gate",                "Gate" },
            { "cat.vowel",             "Vowels",              "Vokale" },
            { "cat.lead",              "Lead",                "Lead" },
            { "preset.tranceGate",     "Trance Gate Vox",     "Trance-Gate-Vox" },
            { "preset.halfTimeStutter", "Half-Time Stutter",  "Half-Time-Stutter" },
            { "preset.vowelBounce",    "Vowel Bounce",        "Vokal-Hüpfer" },
            { "preset.formantMorph",   "Formant Morph",       "Formant-Morph" },
            { "preset.chopLead",       "Chop Lead",           "Chop-Lead" },
            { "preset.pitchLadder",    "Pitch Ladder",        "Tonleiter" },
        };

        static std::deque<std::string> store;   // hält die erzeugten Texte am Leben
        auto keep = [] (std::string s) { store.push_back (std::move (s)); return store.back().c_str(); };
        const char* names[][3] { { "on", "Gate", "Gate" }, { "pt", "Pitch", "Tonh\xc3\xb6he" }, { "vw", "Vowel", "Vokal" }, { "st", "Stutter", "Stutter" } };
        for (int i = 1; i <= 16; ++i)
            for (auto& n : names)
                t.push_back ({ keep ("param." + std::string (n[0]) + "." + std::to_string (i)),
                               keep ("Step " + std::to_string (i) + " " + n[1]),
                               keep ("Schritt " + std::to_string (i) + " " + n[2]) });
        return t;
    }();
    return table;
}
