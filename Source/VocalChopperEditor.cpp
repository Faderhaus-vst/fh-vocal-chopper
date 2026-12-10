#include "VocalChopperEditor.h"

using namespace juce;
using namespace fx;

namespace
{
    void setPalette()
    {
        palette().a = { Colour (0xffFF4F9A), Colour (0xffDB1A6E), Colour (0xffC8125F) };
        palette().b = { Colour (0xff7CF2FF), Colour (0xff0092A2), Colour (0xff007481) };
    }

    constexpr float SX = 16, SY = 60, SW = 928, SH = 290;
    constexpr float GX = SX + 96, GW = SX + SW - 14 - GX, CW = GW / 16;
    struct Lane { float y, h; };
    constexpr Lane laneGate { SY + 42, 46 }, lanePitch { SY + 96, 96 }, laneVowel { SY + 200, 28 }, laneStutter { SY + 236, 20 };
    constexpr float MID = lanePitch.y + lanePitch.h / 2;

    const String vowelLetters[] { "", "A", "E", "I", "O", "U" };
}

//==============================================================================
class VocalChopperPage : public Page
{
public:
    explicit VocalChopperPage (VocalChopperProcessor& p) : proc (p), presets (p), bypass (p.params)
    {
        auto& st = p.params;
        demo = SystemStats::getEnvironmentVariable ("FH_SNAPSHOT", {}).isNotEmpty();
        if (demo) p.presets().loadFactory (4);   // Vorschaubild: Chop Lead
        setPalette();

        rate = add (std::make_unique<Pills> (st, "rate", StringArray { "choice.rate.8", "choice.rate.16", "choice.rate.32" }));
        rate->h = 20; rate->size = 11.5f;
        length = add (std::make_unique<Stepper> (st, "length", "param.length", 24, 24));

        swing = add (std::make_unique<Ring> (st, "swing", "param.swing"));
        swing->format = [] (float v) { return pct (v * 100); };
        swing->activity = [this] { return outMeter.value; };
        gate = add (std::make_unique<Knob> (st, "gate", "ui.gateLen", 44.0f));
        gate->format = [] (float v) { return pct (v); };
        stutter = add (std::make_unique<Pills> (st, "stutterDiv", StringArray { String::fromUTF8 ("2\xc3\x97"), String::fromUTF8 ("3\xc3\x97"),
                                                                               String::fromUTF8 ("4\xc3\x97"), String::fromUTF8 ("6\xc3\x97"), String::fromUTF8 ("8\xc3\x97") }));
        stutter->translate = false; stutter->minW = 30; stutter->size = 11.5f; stutter->h = 22;
        attack = add (std::make_unique<Knob> (st, "attack", "param.attack", 44.0f));
        attack->format = [] (float v) { return ms (v); };
        release = add (std::make_unique<Knob> (st, "release", "param.release", 44.0f));
        release->format = [] (float v) { return ms (v); };
        vowelMode = add (std::make_unique<Pills> (st, "vowelMode", StringArray { "choice.vowelMode.steps", "choice.vowelMode.morph" }));
        vowelMode->h = 22; vowelMode->size = 11.5f;
        morphRate = add (std::make_unique<Dropdown> (st, "morphRate", String()));
        morphRate->h = 26; morphRate->valueSize = 13;
        morphRate->isActive = [this] { return roundToInt (proc.param ("vowelMode")) == 1; };
        amount = add (std::make_unique<Knob> (st, "vowelAmt", "param.vowelAmt", 44.0f));
        amount->format = [] (float v) { return pct (v * 100); };
        resonance = add (std::make_unique<Knob> (st, "resonance", "param.resonance", 44.0f));
        resonance->format = [] (float v) { return pct (v * 100); };
        mix = add (std::make_unique<Knob> (st, "mix", "param.mix", 44.0f));
        mix->format = [] (float v) { return pct (v * 100); };
        output = add (std::make_unique<Knob> (st, "output", "param.output", 44.0f, true));
        output->format = [] (float v) { return db (v); };
        addAndMakeVisible (presets);
        addAndMakeVisible (bypass);

        const float GY = 372, KY = 462;
        swing->place (74, KY);
        gate->place (176, KY);
        stutter->place (236, GY + 32);
        attack->place (290, KY);
        release->place (400, KY);
        vowelMode->place (490, GY + 32);
        morphRate->place (490 + vowelMode->totalWidth() + 8, GY + 28);
        amount->place (532, KY);
        resonance->place (632, KY);
        mix->place (834, KY);
        output->place (908, KY);
    }

    void refresh() override
    {
        setPalette();
        inMeter.push (demo ? 0.4f : proc.getAndResetInputPeak());
        outMeter.push (demo ? 0.7f : proc.getAndResetOutputPeak());
        voiceHold.push (demo || inMeter.value > 0.0f);
        // Kopf der Bühne: Rate-Pillen und Länge hinter dem Namen
        float hx = SX + 14 + tw (T ("ui.pattern"), 10.5f, 700, .16f, true) + 20;
        hx += tw (T ("param.rate"), 10.5f, 700, .13f, true) + 8;
        rate->place (hx, SY + 8);
        length->place (hx + rate->totalWidth() + 16, SY + 6);
        morphRate->place (490 + vowelMode->totalWidth() + 8, 372 + 28);
        repaint();
    }

    void paint (Graphics& g) override
    {
        const auto& t = tok();
        const String latency = num (proc.getLatencySamples() * 1000.0 / (proc.getProcessingSampleRate() > 0 ? proc.getProcessingSampleRate() : 48000.0), 1) + " ms";
        paintHeader (g, "Vocal Chopper", bypass.bypassed() ? 0.0f : outMeter.value, latency);
        paintPattern (g);

        const float GY = 372, KY = 462;
        groupHead (g, 16, GY, 200, T ("ui.rhythm"));
        groupHead (g, 236, GY, 234, T ("ui.slices"));
        fx::label (g, 236, GY + 24, T ("ui.stutter"));
        groupHead (g, 490, GY, 290, T ("ui.vfilter"));
        fx::label (g, 490, GY + 24, T ("ui.vowel"));
        // Morph-Leiste A–U mit Positionspunkt (0–5 aus dem DSP)
        const float pos = demo ? 1.0f : proc.getDsp().getVowelPosition();
        const int cur = roundToInt (pos) % 5;
        const float mx0 = 690, my0 = KY - 6;
        for (int i = 0; i < 5; ++i)
        {
            const bool on = i == cur;
            g.setColour (on ? A (t.dark ? .2f : .14f) : t.ctrl);
            g.fillRoundedRectangle (mx0 + i * 18, my0, 16, 22, 5);
            if (on) { g.setColour (ACC()); g.drawRoundedRectangle (mx0 + i * 18 + .5f, my0 + .5f, 15, 21, 5, 1.0f); }
            text (g, vowelLetters[i + 1], mx0 + i * 18 + 8, my0 + 15.5f, 11.5f, 700, on ? ACCT() : t.faint, Anchor::middle);
        }
        g.setColour (t.track);
        g.fillRoundedRectangle (mx0, my0 + 30, 88, 3, 1.5f);
        g.setColour (ACC());
        const float dotX = mx0 + 8 + 18 * jlimit (0.0f, 4.0f, std::fmod (pos, 5.0f));
        g.fillEllipse (dotX - 4, my0 + 31.5f - 4, 8, 8);
        groupHead (g, 800, GY, 144, T ("ui.out"));

        paintFooter (g, { { "voice", voiceHold.on() } }, T ("ui.hint"), inMeter.value, outMeter.value);
    }

    void paintOverChildren (Graphics& g) override
    {
        if (bypass.bypassed())
        {
            g.setColour (tok().bgBottom.withAlpha (0.6f));
            g.fillRect (0, 50, 960, 520);
        }
    }

    //--- Schrittraster bedienen ------------------------------------------------------------
    void mouseDown (const MouseEvent& e) override
    {
        dragLane = -1;
        const int i = stepAt (e.position.x);
        if (i < 0) return;
        const bool reset = e.mods.isPopupMenu();
        const float y = e.position.y;
        if (reset && y >= laneGate.y && y < laneStutter.y + laneStutter.h)
        {
            set ("on", i, 1.0f); set ("pt", i, 0.0f); set ("vw", i, 0.0f); set ("st", i, 0.0f);
            return;
        }
        if (y >= laneGate.y && y < laneGate.y + laneGate.h)
        {
            paintValue = value ("on", i) > 0.5f ? 0.0f : 1.0f;
            set ("on", i, paintValue);
            dragLane = 0;
        }
        else if (y >= lanePitch.y && y < lanePitch.y + lanePitch.h) { dragLane = 1; mouseDrag (e); }
        else if (y >= laneVowel.y && y < laneVowel.y + laneVowel.h) set ("vw", i, (float) ((roundToInt (value ("vw", i)) + 1) % 6));
        else if (y >= laneStutter.y && y < laneStutter.y + laneStutter.h) set ("st", i, value ("st", i) > 0.5f ? 0.0f : 1.0f);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        const int i = stepAt (e.position.x);
        if (i < 0) return;
        if (dragLane == 0 && std::abs (value ("on", i) - paintValue) > 0.1f)
            set ("on", i, paintValue);
        else if (dragLane == 1)
        {
            const float v = jlimit (-12.0f, 12.0f, std::round ((MID - e.position.y) / 38.0f * 12.0f));
            if (std::abs (v - value ("pt", i)) > 0.1f) set ("pt", i, v);
        }
    }
    void mouseUp (const MouseEvent&) override { dragLane = -1; }

private:
    template <typename C> C* add (std::unique_ptr<C> c) { addAndMakeVisible (*c); auto* raw = c.get(); owned.emplace_back (std::move (c)); return raw; }

    static int stepAt (float x)
    {
        if (x < GX || x >= GX + GW) return -1;
        return jlimit (0, 15, (int) ((x - GX) / CW));
    }
    float value (const char* base, int i) const { return proc.param (VocalChopperProcessor::sid (base, i)); }
    void set (const char* base, int i, float v)
    {
        if (auto* p = proc.params.getParameter (VocalChopperProcessor::sid (base, i)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    }

    void paintPattern (Graphics& g)
    {
        const auto& t = tok();
        stage (g, { SX, SY, SW, SH }, T ("ui.pattern"), false);
        const float hx = SX + 14 + tw (T ("ui.pattern"), 10.5f, 700, .16f, true) + 20;
        text (g, T ("param.rate"), hx, SY + 20, 10.5f, 700, t.muted, Anchor::start, .13f, true);
        const bool playing = demo || proc.isHostPlaying();
        const float bw = chip (g, SX + SW - 14, SY + 7, String (roundToInt (proc.getHostBpm())) + " BPM", Anchor::end, 20, 11.5f, t.line2);
        const String running = T (playing ? "ui.running" : "ui.freeRun");
        lamp (g, SX + SW - 14 - bw - 8 - lampWidth (running), SY + 7, running, playing, 20);

        const int len = jlimit (1, 16, roundToInt (proc.param ("length")));
        const int play = demo ? 6 : proc.getDsp().getCurrentStep();
        const float gateLen = jlimit (0.1f, 1.0f, proc.param ("gate") / 100.0f);
        const String stutterText = String (VocalChopperDsp::stutterDivision (roundToInt (proc.param ("stutterDiv")))) + String::fromUTF8 ("\xc3\x97");

        for (int b : { 0, 8 })
        {
            g.setColour (t.dark ? Colour (0x06ffffff) : Colour (0x0814181e));
            g.fillRect (GX + b * CW, SY + 36, CW * 4, SH - 62);
        }
        if (play >= 0)
        {
            g.setColour (A (t.dark ? .10f : .08f));
            g.fillRoundedRectangle (GX + play * CW + 1, SY + 36, CW - 2, SH - 62, 6);
            g.setColour (A (.35f));
            g.drawRoundedRectangle (GX + play * CW + 1.5f, SY + 36.5f, CW - 3, SH - 63, 6, 1.0f);
            Path tri;
            tri.addTriangle (GX + play * CW + CW / 2 - 5, SY + 36, GX + play * CW + CW / 2 + 5, SY + 36, GX + play * CW + CW / 2, SY + 42);
            g.setColour (ACC());
            g.fillPath (tri);
        }
        const std::pair<const char*, Lane> lanes[] { { "ui.gate", laneGate }, { "ui.pitch", lanePitch }, { "ui.vowel", laneVowel }, { "ui.stutter", laneStutter } };
        for (auto& [k, l] : lanes)
            text (g, T (k), SX + 14, l.y + l.h / 2 + 3.8f, 10.5f, 700, t.muted, Anchor::start, .13f, true);
        {
            Path m, dm;
            m.startNewSubPath (GX, MID); m.lineTo (GX + GW, MID);
            const float d[] { 2.0f, 3.0f };
            PathStrokeType (1.0f).createDashedStroke (dm, m, d, 2);
            g.setColour (t.line2);
            g.fillPath (dm);
        }
        for (int i = 0; i < 16; ++i)
        {
            const float x = GX + i * CW;
            const bool pl = i == play;
            Dim dim (g, i >= len, 0.3f);
            // Gate
            if (value ("on", i) > 0.5f)
            {
                g.setColour (A (.25f));
                g.fillRoundedRectangle (x + 4, laneGate.y, CW - 8, laneGate.h, 6);
                g.setGradientFill (ColourGradient (ACC(), 0, laneGate.y, mixC (ACC(), t.dark ? Colours::black : Colours::white, .25f), 0, laneGate.y + laneGate.h, false));
                g.fillRoundedRectangle (x + 4, laneGate.y, (CW - 8) * gateLen, laneGate.h, 6);
                if (pl) { g.setColour (t.dark ? Colours::white : t.text); g.drawRoundedRectangle (x + 4.75f, laneGate.y + .75f, CW - 9.5f, laneGate.h - 1.5f, 6, 1.5f); }
            }
            else
            {
                g.setColour (t.ctrl);
                g.fillRoundedRectangle (x + 4.5f, laneGate.y + .5f, CW - 9, laneGate.h - 1, 6);
                g.setColour (t.line2);
                g.drawRoundedRectangle (x + 4.5f, laneGate.y + .5f, CW - 9, laneGate.h - 1, 6, 1.0f);
            }
            // Tonhöhe
            const float pt = std::round (value ("pt", i));
            if (std::abs (pt) > 0.01f)
            {
                const float hgt = 38 * pt / 12, top = pt > 0 ? MID - hgt : MID;
                g.setColour (A2 (t.dark ? .9f : 1.0f));
                g.fillRoundedRectangle (x + CW / 2 - 7, top, 14, std::abs (hgt), 4);
                text (g, sgn (pt, 0), x + CW / 2, pt > 0 ? top - 6 : top + std::abs (hgt) + 14, 11, 700, ACC2T(), Anchor::middle);
            }
            else
            {
                g.setColour (t.faint.withAlpha (.6f));
                g.fillRoundedRectangle (x + CW / 2 - 7, MID - 1.5f, 14, 3, 1.5f);
            }
            // Vokal
            const int vw = jlimit (0, 5, roundToInt (value ("vw", i)));
            if (vw > 0) { g.setColour (A (t.dark ? .16f : .12f)); g.fillRoundedRectangle (x + 6, laneVowel.y, CW - 12, laneVowel.h, 6); }
            g.setColour (vw > 0 ? A (.8f) : t.line);
            g.drawRoundedRectangle (x + 6.5f, laneVowel.y + .5f, CW - 13, laneVowel.h - 1, 6, 1.0f);
            text (g, vw > 0 ? vowelLetters[vw] : String::fromUTF8 ("\xe2\x80\x93"), x + CW / 2, laneVowel.y + laneVowel.h / 2 + 5, 14, 700,
                  vw > 0 ? ACCT() : t.faint, Anchor::middle);
            // Stutter
            const bool stt = value ("st", i) > 0.5f;
            if (stt) { g.setColour (A2 (t.dark ? .2f : .14f)); g.fillRoundedRectangle (x + 10, laneStutter.y, CW - 20, laneStutter.h, laneStutter.h / 2); }
            g.setColour (stt ? ACC2() : t.line2);
            g.drawRoundedRectangle (x + 10.5f, laneStutter.y + .5f, CW - 21, laneStutter.h - 1, laneStutter.h / 2, 1.0f);
            if (stt) text (g, stutterText, x + CW / 2, laneStutter.y + 14.5f, 11, 700, t.dark ? ACC2() : t.text, Anchor::middle);
            // Schrittnummer
            text (g, String (i + 1), x + CW / 2, SY + SH - 12, 11, i % 4 == 0 ? 700 : 600,
                  pl ? ACCT() : (i % 4 == 0 ? t.muted : t.faint), Anchor::middle);
        }
        if (len < 16)
        {
            Path l, dl;
            l.startNewSubPath (GX + len * CW, SY + 36); l.lineTo (GX + len * CW, SY + SH - 26);
            const float d[] { 4.0f, 3.0f };
            PathStrokeType (1.5f).createDashedStroke (dl, l, d, 2);
            g.setColour (ACC());
            g.fillPath (dl);
        }
    }

    VocalChopperProcessor& proc;
    bool demo = false;
    PresetBar presets;
    Bypass bypass;
    std::vector<std::unique_ptr<Component>> owned;
    Pills *rate = nullptr, *stutter = nullptr, *vowelMode = nullptr;
    Stepper* length = nullptr;
    Ring* swing = nullptr;
    Knob *gate = nullptr, *attack = nullptr, *release = nullptr, *amount = nullptr, *resonance = nullptr, *mix = nullptr, *output = nullptr;
    Dropdown* morphRate = nullptr;
    int dragLane = -1;
    float paintValue = 1.0f;
    Meter inMeter, outMeter;
    Hold voiceHold;
};

AudioProcessorEditor* VocalChopperProcessor::createEditor() { return new Editor (*this, std::make_unique<VocalChopperPage> (*this)); }
