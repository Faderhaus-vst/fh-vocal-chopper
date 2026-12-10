#pragma once

// Faderhaus · Weiteres · Voice FX: gemeinsame Oberflächen-Bausteine der fünf Stimmeffekte (FH Vocoder, Talk Box,
// Harmonizer, Voice Changer, Vocal Chopper). Umsetzung des Claude-Design-Handoffs (PB Inspect\stimmeffekte-design,
// HANDOFF.md + mockups/lib.js) – alle Maße in px bei 960 × 600, die Editoren skalieren das Ganze mit s = Breite / 960.
// Tokens = Profi-Linie §2. In allen fünf Repos gleich (Source/FxUi.h).

#include "PbPlugin.h"
#include "PbI18n.h"

namespace fx
{
    using namespace juce;

    //==============================================================================
    // Tokens und Farben

    struct Tokens
    {
        bool dark = true;
        Colour bgTop, bgBottom, text, muted, faint, line, line2, grid, ctrl, ctrlHi, track, capHi, capLo, capEdge, capRing,
               groove, tick, panel, foot, chipBg, thumb, shadow, stageDot, key, keyBlack, dim, cover;
    };

    inline Colour rgba (int r, int g, int b, float a) { return Colour ((uint8) r, (uint8) g, (uint8) b, a); }

    inline const Tokens& tok()
    {
        static Tokens d, l;
        static bool init = false;
        if (! init)
        {
            init = true;
            d.dark = true;
            d.bgTop = Colour (0xff17191D); d.bgBottom = Colour (0xff0E1012); d.text = Colour (0xffECEEF1); d.muted = Colour (0xffA8AEB6);
            d.faint = Colour (0xff878E97); d.line = rgba (255, 255, 255, .08f); d.line2 = rgba (255, 255, 255, .14f);
            d.grid = rgba (255, 255, 255, .045f); d.ctrl = rgba (255, 255, 255, .06f); d.ctrlHi = rgba (255, 255, 255, .10f);
            d.track = rgba (255, 255, 255, .10f); d.capHi = Colour (0xff4A5059); d.capLo = Colour (0xff1E2125); d.capEdge = Colour (0xff0B0C0E);
            d.capRing = rgba (255, 255, 255, .06f); d.groove = Colour (0xffF2F4F6); d.tick = rgba (255, 255, 255, .16f);
            d.panel = rgba (10, 12, 14, .55f); d.foot = rgba (0, 0, 0, .25f); d.chipBg = rgba (14, 16, 18, .85f); d.thumb = Colour (0xffE9ECF0);
            d.shadow = rgba (0, 0, 0, .6f); d.stageDot = rgba (255, 255, 255, .06f); d.key = Colour (0xffECEEF1); d.keyBlack = Colour (0xff0E1012);
            d.dim = rgba (0, 0, 0, .35f); d.cover = rgba (14, 16, 18, .72f);

            l.dark = false;
            l.bgTop = Colour (0xffFAFAFB); l.bgBottom = Colour (0xffECEEF1); l.text = Colour (0xff202327); l.muted = Colour (0xff50565E);
            l.faint = Colour (0xff666C75); l.line = rgba (20, 24, 30, .09f); l.line2 = rgba (20, 24, 30, .16f);
            l.grid = rgba (20, 24, 30, .055f); l.ctrl = rgba (20, 24, 30, .05f); l.ctrlHi = rgba (20, 24, 30, .08f);
            l.track = rgba (20, 24, 30, .10f); l.capHi = Colour (0xffFFFFFF); l.capLo = Colour (0xffDADDE2); l.capEdge = Colour (0xffB9BEC5);
            l.capRing = rgba (20, 24, 30, .06f); l.groove = Colour (0xff202327); l.tick = rgba (20, 24, 30, .20f);
            l.panel = rgba (255, 255, 255, .75f); l.foot = rgba (255, 255, 255, .55f); l.chipBg = rgba (255, 255, 255, .85f); l.thumb = Colour (0xffFFFFFF);
            l.shadow = rgba (0, 0, 0, .22f); l.stageDot = rgba (20, 24, 30, .07f); l.key = Colour (0xffFFFFFF); l.keyBlack = Colour (0xff2A2E34);
            l.dim = rgba (236, 238, 241, .6f); l.cover = rgba (250, 250, 251, .78f);
        }
        return ds::isDark() ? d : l;
    }

    /** Farbe in drei Varianten (palette.json): dunkel, hell (Flächen/Kurven), hell-Text (kleine Schrift). */
    struct Tri
    {
        Colour dark, light, lightText;
        Colour surface() const { return tok().dark ? dark : light; }
        Colour ink() const     { return tok().dark ? dark : lightText; }
    };

    struct Palette { Tri a, b; };
    inline Palette& palette() { static Palette p; return p; }
    inline Colour ACC()  { return palette().a.surface(); }
    inline Colour ACCT() { return palette().a.ink(); }
    inline Colour ACC2() { return palette().b.surface(); }
    inline Colour ACC2T(){ return palette().b.ink(); }
    inline Colour A (float a)  { return ACC().withAlpha (a); }
    inline Colour A2 (float a) { return ACC2().withAlpha (a); }
    inline Colour mixC (Colour a, Colour b, float t) { return a.interpolatedWith (b, t); }

    //==============================================================================
    // Sprache, Zahlen, Text

    inline bool german() { return pb::i18n::current() == pb::Language::german; }
    inline String T (const String& key) { return pb::tr (key); }

    /** Breite einer Großbuchstaben-Beschriftung in der längeren der beiden Sprachen (Bauteile ändern ihre Größe nicht
        beim Sprachwechsel, deshalb reicht der Platz immer). */
    inline float labelWidthBoth (const String& key, float size, int weight, float ls);

    /** Großschrift mit deutschem Gebietsschema: Ä Ö Ü bleiben, ß wird SS. */
    inline String upper (const String& s)
    {
        return s.replace (String::charToString ((juce_wchar) 0xdf), "SS").toUpperCase()
                .replaceCharacter ((juce_wchar) 0xe4, (juce_wchar) 0xc4)
                .replaceCharacter ((juce_wchar) 0xf6, (juce_wchar) 0xd6)
                .replaceCharacter ((juce_wchar) 0xfc, (juce_wchar) 0xdc);
    }

    inline const String& minus() { static const String m = String::fromUTF8 ("\xe2\x88\x92"); return m; }
    inline const String& thin()  { static const String t = String::fromUTF8 ("\xe2\x80\x89"); return t; }
    inline const String& dot()   { static const String d = String::fromUTF8 ("\xc2\xb7"); return d; }

    inline String num (double v, int d)
    {
        String s (std::abs (v), d);
        if (german()) s = s.replaceCharacter ('.', ',');
        return (v < 0.0 && std::abs (v) >= 0.5 * std::pow (10.0, -d) ? minus() : String()) + s;
    }
    inline String sgn (double v, int d)
    {
        const double eps = 0.5 * std::pow (10.0, -d);
        return (v > eps ? String ("+") : v < -eps ? minus() : String()) + num (std::abs (v), d);
    }
    inline String pct (double v) { return String (roundToInt (v)) + thin() + "%"; }
    inline String hz (double v)  { return v < 1000.0 ? String (roundToInt (v)) + " Hz" : num (v / 1000.0, v < 10000.0 ? 2 : 1) + " kHz"; }
    inline String ms (double v)  { return v < 10.0 ? num (v, 1) + " ms" : v >= 1000.0 ? num (v / 1000.0, 2) + " s" : String (roundToInt (v)) + " ms"; }
    inline String db (double v)  { return sgn (v, 1) + " dB"; }
    inline String st (double v)  { return sgn (v, 1) + " st"; }
    inline String noteName (double m)
    {
        static const char* names[] { "C", "C\xe2\x99\xaf", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B" };
        const int n = roundToInt (m);
        return String::fromUTF8 (names[((n % 12) + 12) % 12]) + String ((int) std::floor (n / 12.0) - 1);
    }

    inline Font fontOf (float size, int weight, float ls = 0.0f)
    {
        const auto w = weight >= 800 ? ds::Weight::extraBold : weight >= 700 ? ds::Weight::bold : weight >= 600 ? ds::Weight::semiBold
                     : weight >= 500 ? ds::Weight::medium : ds::Weight::regular;
        return Font (ds::alu::font (size, w, true, ls));
    }

    inline float tw (const String& s, float size, int weight = 600, float ls = 0.0f, bool up = false)
    {
        return GlyphArrangement::getStringWidth (fontOf (size, weight, ls), up ? upper (s) : s);
    }

    inline float labelWidthBoth (const String& key, float size, int weight, float ls)
    {
        float w = 0.0f;
        for (auto lang : { pb::Language::english, pb::Language::german })
        {
            auto str = pb::i18n::lookup (key, lang);
            if (str.isEmpty()) str = key;
            w = jmax (w, tw (str, size, weight, ls, true));
        }
        return w;
    }

    enum class Anchor { start, middle, end };

    /** Text an der Grundlinie y (wie SVG <text>). ls = Sperrung in em. */
    inline void text (Graphics& g, const String& s, float x, float y, float size, int weight, Colour col,
                      Anchor anchor = Anchor::start, float ls = 0.0f, bool up = false)
    {
        const String str = up ? upper (s) : s;
        const auto f = fontOf (size, weight, ls);
        const float w = GlyphArrangement::getStringWidth (f, str);
        const float x0 = anchor == Anchor::middle ? x - w * 0.5f : anchor == Anchor::end ? x - w : x;
        GlyphArrangement ga;
        ga.addLineOfText (f, str, x0, y);
        g.setColour (col);
        ga.draw (g);
    }

    //==============================================================================
    // Geometrie (0° = oben, im Uhrzeigersinn)

    inline Point<float> P (float cx, float cy, float r, float deg)
    {
        const float a = degreesToRadians (deg);
        return { cx + r * std::sin (a), cy - r * std::cos (a) };
    }

    inline Path arcPath (float cx, float cy, float r, float a0, float a1)
    {
        Path p;
        if (std::abs (a1 - a0) < 0.01f) a1 = a0 + 0.01f;
        p.addCentredArc (cx, cy, r, r, 0.0f, degreesToRadians (jmin (a0, a1)), degreesToRadians (jmax (a0, a1)), true);
        return p;
    }

    inline void strokeArc (Graphics& g, float cx, float cy, float r, float a0, float a1, float w, Colour c)
    {
        g.setColour (c);
        g.strokePath (arcPath (cx, cy, r, a0, a1), PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
    }

    /** Weicher Schatten (Ersatz für Gauß 2,5 px). */
    inline void softCircle (Graphics& g, float cx, float cy, float r, Colour c)
    {
        Path p;
        p.addEllipse (cx - r, cy - r, 2 * r, 2 * r);
        DropShadow (c, 5, {}).drawForPath (g, p);
    }

    inline void cap (Graphics& g, float cx, float cy, float r)
    {
        const auto& t = tok();
        ColourGradient grad (t.capHi, cx - r + 2 * r * 0.38f, cy - r + 2 * r * 0.28f, t.capLo, cx - r + 2 * r * 0.38f + 1.6f * r, cy - r + 2 * r * 0.28f, true);
        g.setGradientFill (grad);
        g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
        g.setColour (t.capEdge);
        g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, 1.0f);
    }

    //==============================================================================
    // Icons (Outline, 20 × 20, Strich 1,5)

    inline Path iconPath (const char* name)
    {
        static std::map<String, Path> cache;
        auto it = cache.find (name);
        if (it != cache.end()) return it->second;
        static const std::map<String, const char*> src {
            { "power", "M10 3.5v6 M6.2 5.6a6 6 0 1 0 7.6 0" },
            { "chevL", "M12 5l-5 5 5 5" }, { "chevR", "M8 5l5 5-5 5" }, { "chevD", "M5 8l5 5 5-5" },
            { "mic", "M10 2.5a2.5 2.5 0 0 1 2.5 2.5v5a2.5 2.5 0 0 1-5 0V5A2.5 2.5 0 0 1 10 2.5z M5 9.5a5 5 0 0 0 10 0 M10 14.5v3" },
            { "midi", "M3 6h14v9H3z M6 6v5 M9 6v5 M12 6v5 M15 6v5" },
            { "sc", "M3 10h6 M9 10l3-3 M9 10l3 3 M14 5v10 M17 7v6" },
            { "sync", "M4 8a6 6 0 0 1 11-2 M15 3v3h-3 M16 12a6 6 0 0 1-11 2 M5 17v-3h3" } };
        Path p = Drawable::parseSVGPath (src.at (name));
        cache[name] = p;
        return p;
    }

    inline void icon (Graphics& g, const char* name, float x, float y, Colour col, float size = 20.0f, float sw = 1.5f)
    {
        auto p = iconPath (name);
        const float s = size / 20.0f;
        p.applyTransform (AffineTransform::scale (s).translated (x, y));
        g.setColour (col);
        g.strokePath (p, PathStrokeType (sw, PathStrokeType::curved, PathStrokeType::rounded));
    }

    inline void mark (Graphics& g, float x, float y, Colour col)
    {
        static const Path p = Drawable::parseSVGPath (
            "M2.5 8.35C2.5 7.88 2.83 7.3 3.23 7.06L9.38 3.37C9.72 3.17 10.28 3.17 10.62 3.37L16.77 7.06C17.17 7.3 17.5 7.88 17.5 8.35"
            "V14.35C17.5 15.26 16.76 16 15.85 16H4.15C3.24 16 2.5 15.26 2.5 14.35ZM7 10.5C6.45 10.5 6 10.95 6 11.5C6 12.05 6.45 12.5 7 12.5"
            "H13C13.55 12.5 14 12.05 14 11.5C14 10.95 13.55 10.5 13 10.5ZM11 17.25V18.5C11 19.05 10.55 19.5 10 19.5C9.45 19.5 9 19.05 9 18.5"
            "V17.25ZM10 0.5C10.55 0.5 11 0.95 11 1.5V2.02L10.81 1.9C10.37 1.61 9.63 1.61 9.19 1.9L9 2.02V1.5C9 0.95 9.45 0.5 10 0.5Z");
        g.setColour (col);
        g.fillPath (p, AffineTransform::translation (x, y));
    }

    //==============================================================================
    // Zeichen-Bausteine ohne Bedienung

    /** Wert-Chip (Profi §4.9). Liefert die Breite. */
    inline float chip (Graphics& g, float x, float y, const String& s, Anchor anchor = Anchor::start, float h = 22.0f, float size = 12.0f,
                       std::optional<Colour> col = {}, std::optional<Colour> tc = {}, bool dashed = false)
    {
        const auto& t = tok();
        const float w = tw (s, size, 700) + 20.0f;
        const float x0 = anchor == Anchor::middle ? x - w / 2 : anchor == Anchor::end ? x - w : x;
        g.setColour (t.chipBg);
        g.fillRoundedRectangle (x0, y, w, h, h / 2);
        g.setColour (dashed ? t.line2 : col.value_or (ACC()));
        g.drawRoundedRectangle (x0 + 0.5f, y + 0.5f, w - 1, h - 1, h / 2, 1.0f);
        text (g, s, x0 + w / 2, y + h / 2 + size * 0.36f, size, 700, tc.value_or (t.text), Anchor::middle);
        return w;
    }

    inline void groupHead (Graphics& g, float x, float y, float w, const String& label)
    {
        const auto& t = tok();
        text (g, label, x, y, 10.5f, 700, t.muted, Anchor::start, 0.16f, true);
        const float lw = tw (label, 10.5f, 700, 0.16f, true);
        g.setColour (t.line);
        g.fillRect (x + lw + 10, y - 4.0f, w - lw - 10, 1.0f);
    }

    inline void label (Graphics& g, float x, float y, const String& s, Anchor a = Anchor::start)
    {
        text (g, s, x, y, 10.5f, 700, tok().muted, a, 0.13f, true);
    }

    /** Bühne: Panel r 12, optional Punktraster 12 px, Name im Kopf. */
    inline void stage (Graphics& g, Rectangle<float> r, const String& name, bool dots = true)
    {
        const auto& t = tok();
        g.setColour (t.panel);
        g.fillRoundedRectangle (r, 12.0f);
        if (dots)
        {
            Graphics::ScopedSaveState ss (g);
            Path clip;
            clip.addRoundedRectangle (r.reduced (1.0f), 11.0f);
            g.reduceClipRegion (clip);
            g.setColour (t.stageDot);
            for (float y = r.getY() + 6; y < r.getBottom(); y += 12)
                for (float x = r.getX() + 6; x < r.getRight(); x += 12)
                    g.fillEllipse (x - 0.9f, y - 0.9f, 1.8f, 1.8f);
        }
        g.setColour (t.line2);
        g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);
        if (name.isNotEmpty())
            text (g, name, r.getX() + 14, r.getY() + 19, 10.5f, 700, t.muted, Anchor::start, 0.16f, true);
    }

    /** Stimmlinie: 9 Balken, Form [.35 .6 .85 1 .7 .9 .55 .4 .25]. */
    inline void voiceLine (Graphics& g, float x, float cy, float level, Colour col, float sc = 1.0f)
    {
        static const float shape[] { .35f, .6f, .85f, 1.0f, .7f, .9f, .55f, .4f, .25f };
        for (int i = 0; i < 9; ++i)
        {
            const float h = jmax (3.0f, 18.0f * shape[i] * level) * sc;
            g.setColour (col.withMultipliedAlpha (0.55f + 0.45f * shape[i]));
            g.fillRoundedRectangle (x + i * 6 * sc, cy - h / 2, 3 * sc, h, 1.5f * sc);
        }
    }

    /** Leucht-Schild (Profi §4.5): Breite für ein Label. */
    inline float lampWidth (const String& s) { return 12 + 6 + 7 + tw (s, 10, 700, 0.14f, true) + 12; }

    inline void lamp (Graphics& g, float x, float y, const String& s, bool on, float h = 24.0f, std::optional<Colour> c = {})
    {
        const auto& t = tok();
        const Colour col = c.value_or (ACC());
        const float w = lampWidth (s);
        if (on)
        {
            g.setColour (col.withAlpha (t.dark ? .16f : .12f));
            g.fillRoundedRectangle (x, y, w, h, h / 2);
        }
        g.setColour (on ? col : t.line2);
        g.drawRoundedRectangle (x + 0.5f, y + 0.5f, w - 1, h - 1, h / 2, 1.0f);
        if (on)
        {
            softCircle (g, x + 15, y + h / 2, 4.0f, col.withAlpha (.35f));
            g.setColour (col);
            g.fillEllipse (x + 12, y + h / 2 - 3, 6, 6);
        }
        else
        {
            g.setColour (t.faint);
            g.drawEllipse (x + 12, y + h / 2 - 3, 6, 6, 1.2f);
        }
        text (g, s, x + 25, y + h / 2 + 3.6f, 10, 700, on ? (t.dark ? col : t.text) : t.muted, Anchor::start, 0.14f, true);
    }

    /** Leerzustand: Abdeckung + Karte mit Icon, Titel, Zeile. alpha 0..1 (Überblendung). */
    inline void emptyState (Graphics& g, Rectangle<float> cover, float cx, float cy, const char* iconName,
                            const String& title, const String& sub, float alpha)
    {
        if (alpha <= 0.01f) return;
        const auto& t = tok();
        Graphics::ScopedSaveState ss (g);
        g.setOpacity (alpha);
        g.beginTransparencyLayer (alpha);
        g.setColour (t.cover);
        g.fillRoundedRectangle (cover, 8.0f);
        const float w = jmax (tw (title, 14, 700), sub.isNotEmpty() ? tw (sub, 12, 400) : 0.0f) + 64;
        const float h = sub.isNotEmpty() ? 64.0f : 46.0f;
        const float x0 = cx - w / 2, y0 = cy - 30;
        g.setColour (t.chipBg);
        g.fillRoundedRectangle (x0, y0, w, h, 10.0f);
        g.setColour (t.line2);
        g.drawRoundedRectangle (x0 + .5f, y0 + .5f, w - 1, h - 1, 10.0f, 1.0f);
        g.setColour (A (.14f));
        g.fillEllipse (x0 + 28 - 13, y0 + 23 - 13, 26, 26);
        g.setColour (A (.6f));
        g.drawEllipse (x0 + 28 - 13, y0 + 23 - 13, 26, 26, 1.0f);
        icon (g, iconName, x0 + 21, y0 + 16, ACC(), 14, 1.5f);
        text (g, title, x0 + 50, y0 + 27.5f, 14, 700, t.text);
        if (sub.isNotEmpty())
            text (g, sub, x0 + 50, y0 + 47, 12, 400, t.muted);
        g.endTransparencyLayer();
    }

    /** Abgedunkelt zeichnen (40 %): Transparenzebene, gilt für alles bis zum Ende des Gültigkeitsbereichs. */
    struct Dim
    {
        Dim (Graphics& gr, bool dim, float alpha = 0.4f) : g (gr), on (dim) { if (on) g.beginTransparencyLayer (alpha); }
        ~Dim() { if (on) g.endTransparencyLayer(); }
        Graphics& g;
        bool on;
    };

    //==============================================================================
    // Bedienbare Bauteile

    /** Basis: an einen Parameter gebunden, senkrecht ziehen (Shift = fein), Doppelklick = Standard, Mausrad. */
    class ParamCtl : public Component, public SettableTooltipClient
    {
    public:
        ParamCtl (AudioProcessorValueTreeState& state, const String& id) : paramId (id)
        {
            param = state.getParameter (id);
            jassert (param != nullptr);
            attachment = std::make_unique<ParameterAttachment> (*param, [this] (float) { repaint(); }, state.undoManager);
            attachment->sendInitialUpdate();
        }

        float norm() const                 { return param->getValue(); }
        float value() const                { return param->convertFrom0to1 (param->getValue()); }
        RangedAudioParameter& getParam()   { return *param; }
        std::function<bool()> isActive;   // false = abgedunkelt (40 %)
        std::function<String (float)> format;
        bool dragging = false;
        float dragPixels = 220.0f;

        String valueText() const { return format ? format (value()) : param->getCurrentValueAsText(); }
        bool active() const      { return ! isActive || isActive(); }

        void setNorm (float v)
        {
            v = jlimit (0.0f, 1.0f, v);
            attachment->setValueAsPartOfGesture (param->convertFrom0to1 (v));
        }

        void mouseDown (const MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) return;
            dragging = true;
            startNorm = norm();
            attachment->beginGesture();
            repaint();
        }
        void mouseDrag (const MouseEvent& e) override
        {
            if (! dragging) return;
            const float d = (float) (-(e.getDistanceFromDragStartY()) + e.getDistanceFromDragStartX() * 0.5f) / dragPixels;
            setNorm (startNorm + d * (e.mods.isShiftDown() ? 0.15f : 1.0f));
        }
        void mouseUp (const MouseEvent&) override
        {
            if (dragging) attachment->endGesture();
            dragging = false;
            repaint();
        }
        void mouseDoubleClick (const MouseEvent&) override
        {
            attachment->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
        }
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
        {
            const auto range = param->getNormalisableRange();
            const float step = range.interval > 0.0f ? range.interval / (range.end - range.start) : 0.02f;
            attachment->setValueAsCompleteGesture (param->convertFrom0to1 (jlimit (0.0f, 1.0f, norm() + (w.deltaY > 0 ? step : -step))));
        }

    protected:
        String paramId;
        RangedAudioParameter* param = nullptr;
        std::unique_ptr<ParameterAttachment> attachment;
        float startNorm = 0.0f;
    };

    /** Drehregler (Profi §4.2). Komponente zentriert auf den Regler: setCentre (cx, cy) im Elternsystem. */
    class Knob : public ParamCtl
    {
    public:
        Knob (AudioProcessorValueTreeState& st, const String& id, const String& labelKey, float size, bool bipolar = false)
            : ParamCtl (st, id), key (labelKey), s (size), bip (bipolar) {}

        std::optional<Tri> colour;

        void place (float cx, float cy)
        {
            const float r = 0.46f * s;
            const float w = jmax (s + 30.0f, 84.0f, labelWidthBoth (key, s >= 70 ? 11.5f : 10.5f, 700, 0.13f) + 8.0f);
            const float top = r + 12.0f, bottom = r + 9 + 15 + 15 + 6;
            setBounds (Rectangle<float> (cx - w / 2, cy - top, w, top + bottom).getSmallestIntegerContainer());
            ox = cx - (float) getX(); oy = cy - (float) getY();
        }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            const Colour col = colour ? colour->surface() : ACC();
            const Colour colT = colour ? colour->ink() : ACCT();
            Dim dim (g, ! active());
            const float cx = ox, cy = oy, r = 0.46f * s, cr = 0.34f * s, sw = s >= 80 ? 4.0f : s >= 56 ? 3.2f : 2.6f;
            const float v = norm(), ang = -135.0f + 270.0f * v, a0 = bip ? 0.0f : -135.0f;
            const int n = s >= 70 ? 11 : 7;
            for (int i = 0; i < n; ++i)
            {
                const float a = -135.0f + 270.0f * i / (n - 1);
                const bool lng = i == 0 || i == n - 1 || i * 2 == n - 1;
                const auto p0 = P (cx, cy, r + 5, a), p1 = P (cx, cy, r + (lng ? 9.0f : 7.5f), a);
                g.setColour (t.tick);
                g.drawLine ({ p0, p1 }, 1.2f);
            }
            strokeArc (g, cx, cy, r, -135, 135, sw, t.track);
            if (std::abs (ang - a0) > 0.5f)
            {
                strokeArc (g, cx, cy, r, a0, ang, sw * 3.4f, col.withAlpha (dragging ? .38f : .18f));
                strokeArc (g, cx, cy, r, a0, ang, sw, col);
            }
            const auto tip = P (cx, cy, r, ang);
            g.setColour (t.dark ? Colours::white : col);
            g.fillEllipse (tip.x - 0.85f * sw, tip.y - 0.85f * sw, 1.7f * sw, 1.7f * sw);
            softCircle (g, cx, cy + (t.dark ? 3.0f : 2.0f), cr, t.shadow.withMultipliedAlpha (t.dark ? .6f : .5f));
            cap (g, cx, cy, cr);
            g.setColour (t.groove);
            g.drawLine ({ P (cx, cy, cr * 0.22f, ang), P (cx, cy, cr * 0.8f, ang) }, jmax (2.0f, s * 0.045f));
            const bool big = s >= 70;
            const float ny = cy + r + 9 + (big ? 17.0f : 15.0f);
            text (g, T (key), cx, ny, big ? 11.5f : 10.5f, 700, t.muted, Anchor::middle, 0.13f, true);
            text (g, valueText(), cx, ny + (big ? 17.0f : 15.0f), big ? 13.0f : 12.0f, 600, dragging ? colT : t.text, Anchor::middle);
        }

    private:
        String key;
        float s;
        bool bip;
        float ox = 0, oy = 0;
    };

    /** Hauptregler „Ring“ (Profi §4.1), 112 px. activity: 0..1 äußerer Segmentring. */
    class Ring : public ParamCtl
    {
    public:
        Ring (AudioProcessorValueTreeState& st, const String& id, const String& labelKey, bool bipolar = false)
            : ParamCtl (st, id), key (labelKey), bip (bipolar) {}

        std::function<float()> activity;

        void place (float cx, float cy)
        {
            setBounds (Rectangle<float> (cx - 64, cy - 64, 128, 64 + 100).getSmallestIntegerContainer());
            ox = cx - (float) getX(); oy = cy - (float) getY();
        }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            Dim dim (g, ! active());
            const float k = 0.875f, cx = ox, cy = oy;
            const float act = activity ? jlimit (0.0f, 1.0f, activity()) : 0.0f;
            for (int i = 0; i < 30; ++i)
            {
                const float a0 = -135.0f + 9 * i + 1.6f, a1 = -135.0f + 9 * (i + 1) - 1.6f;
                const bool on = i < act * 30;
                g.setColour (on ? A (0.5f + 0.5f * i / 29.0f) : t.track);
                g.strokePath (arcPath (cx, cy, 61 * k, a0, a1), PathStrokeType (3 * k));
            }
            const float v = norm(), ang = -135.0f + 270.0f * v, a0 = bip ? 0.0f : -135.0f;
            strokeArc (g, cx, cy, 51 * k, -135, 135, 6 * k, t.track);
            strokeArc (g, cx, cy, 51 * k, a0, ang, 14 * k, A (dragging ? .32f : .18f));
            strokeArc (g, cx, cy, 51 * k, a0, ang, 6 * k, ACC());
            softCircle (g, cx, cy + 3, 41 * k, t.shadow.withMultipliedAlpha (.55f));
            cap (g, cx, cy, 41 * k);
            g.setColour (t.capRing);
            g.drawEllipse (cx - 36 * k, cy - 36 * k, 72 * k, 72 * k, 1.0f);
            g.setColour (t.dark ? Colours::white : mixC (ACC(), Colours::black, .4f));
            g.drawLine ({ P (cx, cy, 14 * k, ang), P (cx, cy, 35 * k, ang) }, 3.5f * k);
            text (g, T (key), cx, cy + 56 + 18, 11.5f, 700, t.text, Anchor::middle, 0.16f, true);
            text (g, valueText(), cx, cy + 56 + 38, 16.5f, 700, ACCT(), Anchor::middle);
        }

    private:
        String key;
        bool bip;
        float ox = 0, oy = 0;
    };

    /** Bogenschieber (Profi §4.3). place (x, y) = linke Kante / Oberkante wie im Mockup. */
    class ArcSlider : public ParamCtl
    {
    public:
        ArcSlider (AudioProcessorValueTreeState& st, const String& id, const String& labelKey, float width, bool bipolar = false)
            : ParamCtl (st, id), key (labelKey), w (width), bip (bipolar) { dragPixels = 180.0f; }

        std::optional<Tri> colour;
        /** Abbildung Parameter (0..1 normiert) -> Position auf dem Bogen 0..1 und zurück (z.B. Wurzel-Skala). */
        std::function<float (float)> toPos, fromPos;

        void place (float x, float y)
        {
            const float lw = jmax (w + 12.0f, labelWidthBoth (key, 10, 700, 0.13f) + 8.0f);
            setBounds (Rectangle<float> (x + w / 2 - lw / 2, y - 6, lw, 66).getSmallestIntegerContainer());
            ox = x - (float) getX(); oy = y - (float) getY();
        }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            const Colour col = colour ? colour->surface() : ACC();
            Dim dim (g, ! active());
            auto q = [this] (float tt) -> Point<float>
            {
                const float mt = 1 - tt;
                return { ox + mt * mt * 4 + 2 * mt * tt * (w / 2) + tt * tt * (w - 4), oy + mt * mt * 5 + 2 * mt * tt * 21 + tt * tt * 5 };
            };
            auto seg = [&] (float t0, float t1)
            {
                Path p;
                for (int i = 0; i <= 24; ++i)
                {
                    const auto pt = q (t0 + (t1 - t0) * i / 24.0f);
                    if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
                }
                return p;
            };
            const float v = toPos ? toPos (norm()) : norm();
            g.setColour (t.track);
            g.strokePath (seg (0, 1), PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded));
            const float t0 = bip ? 0.5f : 0.0f, lo = jmin (t0, v), hi = jmax (t0, v);
            if (hi - lo > 0.005f)
            {
                g.setColour (col.withAlpha (dragging ? .32f : .18f));
                g.strokePath (seg (lo, hi), PathStrokeType (7, PathStrokeType::curved, PathStrokeType::rounded));
                g.setColour (col);
                g.strokePath (seg (lo, hi), PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded));
            }
            const auto th = q (v);
            g.setColour (t.thumb);
            g.fillEllipse (th.x - 5, th.y - 5, 10, 10);
            g.setColour (col);
            g.drawEllipse (th.x - 5, th.y - 5, 10, 10, 2.0f);
            text (g, T (key), ox + w / 2, oy + 40, 10, 700, t.muted, Anchor::middle, 0.13f, true);
            text (g, valueText(), ox + w / 2, oy + 54, 11.5f, 600, t.text, Anchor::middle);
        }

        void mouseDrag (const MouseEvent& e) override
        {
            if (! dragging) return;
            // waagerecht und senkrecht, auf der Bogenposition (fromPos)
            const float base = toPos ? toPos (startNorm) : startNorm;
            const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (w * 1.6f);
            const float pos = jlimit (0.0f, 1.0f, base + d * (e.mods.isShiftDown() ? 0.15f : 1.0f));
            setNorm (fromPos ? fromPos (pos) : pos);
        }

    private:
        String key;
        float w;
        bool bip;
        float ox = 0, oy = 0;
    };

    /** Pillen (Profi §4.6): Auswahl. values[i] = Parameterwert (Anzeigeeinheit) je Pille. */
    class Pills : public Component
    {
    public:
        Pills (AudioProcessorValueTreeState& st, const String& id, StringArray itemKeys, std::vector<float> vals = {})
            : keys (std::move (itemKeys)), values (std::move (vals))
        {
            param = st.getParameter (id);
            if (values.empty())
                for (int i = 0; i < keys.size(); ++i) values.push_back ((float) i);
            attachment = std::make_unique<ParameterAttachment> (*param, [this] (float) { repaint(); }, st.undoManager);
            attachment->sendInitialUpdate();
        }

        float h = 24, size = 12, gap = 2, minW = 0;
        bool frame = true, translate = true;
        std::function<bool()> isActive;

        int activeIndex() const
        {
            const float v = param->convertFrom0to1 (param->getValue());
            for (size_t i = 0; i < values.size(); ++i)
                if (std::abs (values[i] - v) < 0.01f) return (int) i;
            return -1;
        }

        float itemWidth (int i) const { return jmax (minW, tw (item (i), size, 700) + 20); }
        float totalWidth() const
        {
            float w = 0;
            for (int i = 0; i < keys.size(); ++i) w += itemWidth (i);
            return w + gap * (keys.size() - 1) + (frame ? 4.0f : 0.0f);
        }

        /** Position wie im Mockup: x, y = Oberkante der Pillen (Rahmen ragt 2 px darüber). */
        void place (float x, float y)
        {
            setBounds (Rectangle<float> (x, y - 2, totalWidth(), h + 4).getSmallestIntegerContainer());
            ox = x - (float) getX(); oy = y - (float) getY();
        }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            Dim dim (g, isActive && ! isActive());
            float cx = ox;
            if (frame)
            {
                g.setColour (t.ctrl);
                g.fillRoundedRectangle (ox, oy - 2, totalWidth(), h + 4, (h + 4) / 2);
                cx += 2;
            }
            const int act = activeIndex();
            for (int i = 0; i < keys.size(); ++i)
            {
                const float w = itemWidth (i);
                const bool on = i == act;
                if (on)
                {
                    g.setColour (ACC().withAlpha (t.dark ? .15f : .10f));
                    g.fillRoundedRectangle (cx, oy, w, h, h / 2);
                    g.setColour (ACC());
                    g.drawRoundedRectangle (cx + .5f, oy + .5f, w - 1, h - 1, h / 2, 1.0f);
                }
                text (g, item (i), cx + w / 2, oy + h / 2 + size * 0.36f, size, 700, on ? (t.dark ? ACC() : t.text) : t.muted, Anchor::middle);
                cx += w + gap;
            }
        }

        void mouseDown (const MouseEvent& e) override
        {
            float cx = ox + (frame ? 2.0f : 0.0f);
            for (int i = 0; i < keys.size(); ++i)
            {
                const float w = itemWidth (i);
                if (e.position.x >= cx && e.position.x < cx + w + gap)
                {
                    attachment->setValueAsCompleteGesture (values[(size_t) i]);
                    return;
                }
                cx += w + gap;
            }
        }

    private:
        String item (int i) const { return translate ? T (keys[i]) : keys[i]; }
        StringArray keys;
        std::vector<float> values;
        RangedAudioParameter* param = nullptr;
        std::unique_ptr<ParameterAttachment> attachment;
        float ox = 0, oy = 0;
    };

    /** Leucht-Schild für einen Bool-Parameter. */
    class Lamp : public Component
    {
    public:
        Lamp (AudioProcessorValueTreeState& st, const String& id, const String& labelKey, float height = 24.0f) : key (labelKey), h (height)
        {
            param = st.getParameter (id);
            attachment = std::make_unique<ParameterAttachment> (*param, [this] (float) { repaint(); }, st.undoManager);
            attachment->sendInitialUpdate();
        }
        bool on() const { return param->getValue() > 0.5f; }
        float width() const { return lampWidth (T (key)); }
        void place (float x, float y) { setBounds (Rectangle<float> (x, y, width(), h).getSmallestIntegerContainer()); }
        void paint (Graphics& g) override { lamp (g, 0, 0, T (key), on(), h); }
        void mouseDown (const MouseEvent&) override { attachment->setValueAsCompleteGesture (on() ? 0.0f : 1.0f); }

    private:
        String key;
        float h;
        RangedAudioParameter* param = nullptr;
        std::unique_ptr<ParameterAttachment> attachment;
    };

    /** Dropdown-Kapsel (Profi §4.7) für eine Auswahl: Klick öffnet die Liste. */
    class Dropdown : public Component
    {
    public:
        Dropdown (AudioProcessorValueTreeState& st, const String& id, const String& labelKey, StringArray itemKeys = {})
            : key (labelKey), keys (std::move (itemKeys))
        {
            param = st.getParameter (id);
            choice = dynamic_cast<AudioParameterChoice*> (param);
            if (keys.isEmpty() && choice != nullptr) keys = choice->choices;
            attachment = std::make_unique<ParameterAttachment> (*param, [this] (float) { repaint(); }, st.undoManager);
            attachment->sendInitialUpdate();
        }

        float h = 30, fixedW = 0, valueSize = 14;
        std::function<bool()> isActive;
        std::function<String (int)> itemText;   // Anzeige je Index (Standard: Übersetzung der Schlüssel)

        int index() const { return roundToInt (param->convertFrom0to1 (param->getValue())); }
        String shown (int i) const { return itemText ? itemText (i) : T (keys[i]); }

        float width() const
        {
            if (fixedW > 0) return fixedW;
            const float lw = key.isNotEmpty() ? tw (T (key), 10.5f, 700, .13f, true) + 10 : 0.0f;
            return 14 + lw + tw (shown (index()), valueSize, 700) + 12 + 10 + 12;
        }

        void place (float x, float y) { setBounds (Rectangle<float> (x, y, width(), h).getSmallestIntegerContainer()); }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            Dim dim (g, isActive && ! isActive());
            const float w = (float) getWidth();
            g.setColour (t.ctrl);
            g.fillRoundedRectangle (0, 0, w, h, h / 2);
            g.setColour (t.line2);
            g.drawRoundedRectangle (.5f, .5f, w - 1, h - 1, h / 2, 1.0f);
            float cx = 14;
            if (key.isNotEmpty())
            {
                text (g, T (key), cx, h / 2 + 3.8f, 10.5f, 700, t.muted, Anchor::start, .13f, true);
                cx += tw (T (key), 10.5f, 700, .13f, true) + 10;
            }
            text (g, shown (index()), cx, h / 2 + valueSize * 0.36f, valueSize, 700, t.dark && valueSize >= 14 ? ACC() : t.text);
            icon (g, "chevD", w - 24, h / 2 - 5, t.muted, 10, 1.5f);
        }

        void mouseDown (const MouseEvent&) override
        {
            if (isActive && ! isActive()) return;
            PopupMenu m;
            const int n = choice != nullptr ? choice->choices.size() : keys.size();
            for (int i = 0; i < n; ++i)
                m.addItem (i + 1, shown (i), true, i == index());
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                             [safe = SafePointer<Dropdown> (this)] (int id)
                             {
                                 if (safe != nullptr && id > 0)
                                     safe->attachment->setValueAsCompleteGesture ((float) (id - 1));
                             });
        }

    private:
        String key;
        StringArray keys;
        RangedAudioParameter* param = nullptr;
        AudioParameterChoice* choice = nullptr;
        std::unique_ptr<ParameterAttachment> attachment;
    };

    /** Stufen-Kapsel ‹ Wert › für ganzzahlige Parameter (Octave, Length). */
    class Stepper : public Component
    {
    public:
        Stepper (AudioProcessorValueTreeState& st, const String& id, const String& labelKey, float height = 30, float valueWidth = 30)
            : key (labelKey), h (height), valW (valueWidth)
        {
            param = st.getParameter (id);
            attachment = std::make_unique<ParameterAttachment> (*param, [this] (float) { repaint(); }, st.undoManager);
            attachment->sendInitialUpdate();
        }
        std::function<String (float)> format;

        float labelW() const { return key.isNotEmpty() ? tw (T (key), 10.5f, 700, .13f, true) + 8 : 0.0f; }
        float width() const { return 14 + labelW() + 14 + valW + 14 + 10; }
        void place (float x, float y) { setBounds (Rectangle<float> (x, y, width(), h).getSmallestIntegerContainer()); }
        float value() const { return param->convertFrom0to1 (param->getValue()); }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            const float w = width();
            g.setColour (t.ctrl);
            g.fillRoundedRectangle (0, 0, w, h, h / 2);
            g.setColour (t.line2);
            g.drawRoundedRectangle (.5f, .5f, w - 1, h - 1, h / 2, 1.0f);
            if (key.isNotEmpty()) text (g, T (key), 14, h / 2 + 3.8f, 10.5f, 700, t.muted, Anchor::start, .13f, true);
            const float cx = 14 + labelW();
            icon (g, "chevL", cx - 2, h / 2 - 7, t.muted, 14);
            const float v = value();
            text (g, format ? format (v) : String (roundToInt (v)), cx + 14 + valW / 2, h / 2 + 5, 14, 700, t.dark ? ACC() : t.text, Anchor::middle);
            icon (g, "chevR", cx + 14 + valW, h / 2 - 7, t.muted, 14);
        }

        void stepBy (int d)
        {
            const auto r = param->getNormalisableRange();
            attachment->setValueAsCompleteGesture (jlimit (r.start, r.end, std::round (value()) + (float) d));
        }

        void mouseDown (const MouseEvent& e) override
        {
            const float cx = 14 + labelW();
            dragStartValue = std::round (value());
            draggedSteps = 0;
            if (e.position.x < cx + 12)                 { stepBy (-1); clicked = true; }
            else if (e.position.x > cx + 14 + valW - 2) { stepBy (1); clicked = true; }
            else                                        { clicked = false; attachment->beginGesture(); }
        }
        void mouseDrag (const MouseEvent& e) override
        {
            if (clicked) return;
            const int steps = -e.getDistanceFromDragStartY() / 12;
            if (steps != draggedSteps)
            {
                draggedSteps = steps;
                const auto r = param->getNormalisableRange();
                attachment->setValueAsPartOfGesture (jlimit (r.start, r.end, dragStartValue + (float) steps));
            }
        }
        void mouseUp (const MouseEvent&) override { if (! clicked) attachment->endGesture(); }
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { stepBy (w.deltaY > 0 ? 1 : -1); }
        void mouseDoubleClick (const MouseEvent&) override
        {
            attachment->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
        }

    private:
        String key;
        float h, valW;
        RangedAudioParameter* param = nullptr;
        std::unique_ptr<ParameterAttachment> attachment;
        float dragStartValue = 0;
        int draggedSteps = 0;
        bool clicked = false;
    };

    //==============================================================================
    // Rahmen: Hintergrund, Kopf, Fuß, Preset-Leiste, Bypass

    struct Route { const char* kind; bool on; };   // "voice" | "midi" | "sc"

    /** Hintergrund + Schimmer + Leuchtschiene + Kopfzeile (ohne Preset-Leiste und Bypass: eigene Komponenten). */
    inline void paintHeader (Graphics& g, const String& name, float level, const String& latency)
    {
        const auto& t = tok();
        g.setGradientFill (ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, 600, false));
        g.fillRect (0, 0, 960, 600);
        {
            ColourGradient glow (A (t.dark ? .16f : .12f), 480, -60, A (0), 480 + 0.6f * 0.7f * 960, -60, true);
            Graphics::ScopedSaveState ss (g);
            g.addTransform (AffineTransform::scale (1.0f, 0.7f / 0.9f, 480, -60));
            g.setGradientFill (glow);
            g.fillRect (0, -60, 960, 900);
        }
        ColourGradient rail (A (0), 0, 0, A (0), 960, 0, false);
        rail.addColour (0.3, A (.3f * .9f));
        rail.addColour (0.7, A (.9f * .9f));
        g.setGradientFill (rail);
        g.fillRect (0.0f, 0.0f, 960.0f, 2.0f);
        g.setColour (t.line);
        g.fillRect (0.0f, 49.0f, 960.0f, 1.0f);
        mark (g, 16, 16, t.text);
        text (g, "FH", 46, 31, 12, 700, t.muted, Anchor::start, .2f);
        text (g, name, 70, 33.5f, 21, 700, ACCT());
        voiceLine (g, 70 + tw (name, 21, 700) + 12, 26, level, ACC());
        if (latency.isNotEmpty())
        {
            const float w = tw (latency, 11.5f, 600) + 18, x = 960 - 12 - 30 - 10 - w;
            g.setColour (t.ctrl);
            g.fillRoundedRectangle (x, 15, w, 22, 11);
            text (g, latency, x + w / 2, 30, 11.5f, 600, t.muted, Anchor::middle);
        }
    }

    /** Fuß: Signalweg-Chips, Hinweis, Mini-Pegel In/Out. */
    inline void paintFooter (Graphics& g, std::initializer_list<Route> routes, const String& hint, float inL, float outL)
    {
        const auto& t = tok();
        g.setColour (t.foot);
        g.fillRect (0.0f, 570.0f, 960.0f, 30.0f);
        g.setColour (t.line);
        g.fillRect (0.0f, 570.0f, 960.0f, 1.0f);
        float x = 14;
        for (auto& r : routes)
        {
            const String kind (r.kind);
            const String s = T (kind == "voice" ? "route.voice" : kind == "midi" ? "route.midi" : "route.sc");
            const float w = 22 + tw (s, 10, 700, .12f, true) + 10;
            if (r.on)
            {
                g.setColour (A (t.dark ? .14f : .10f));
                g.fillRoundedRectangle (x, 576, w, 18, 9);
            }
            g.setColour (r.on ? A (.7f) : t.line2);
            g.drawRoundedRectangle (x + .5f, 576.5f, w - 1, 17, 9, 1.0f);
            icon (g, kind == "voice" ? "mic" : kind == "midi" ? "midi" : "sc", x + 6, 579, r.on ? ACC() : t.faint, 12, 1.4f);
            text (g, s, x + 22, 588.6f, 10, 700, r.on ? (t.dark ? ACC() : t.text) : t.muted, Anchor::start, .12f, true);
            x += w + 6;
        }
        if (hint.isNotEmpty())
            text (g, hint, x + 8, 589, 12, 400, t.muted);
        g.setColour (t.track);
        g.fillRoundedRectangle (902, 580, 44, 3, 1.5f);
        g.fillRoundedRectangle (902, 586, 44, 3, 1.5f);
        g.setColour (t.faint);
        g.fillRoundedRectangle (902, 580, 44 * jlimit (0.0f, 1.0f, inL), 3, 1.5f);
        g.setColour (ACC());
        g.fillRoundedRectangle (902, 586, 44 * jlimit (0.0f, 1.0f, outL), 3, 1.5f);
        text (g, T ("inout"), 896, 589, 10, 700, t.faint, Anchor::end, .1f, true);
    }

    /** Preset-Leiste: ‹ [Kapsel 250 × 30] › mittig im Kopf (x 321..639). */
    class PresetBar : public Component
    {
    public:
        explicit PresetBar (pb::Processor& p) : processor (p), menu (p.presets(), *this)
        {
            processor.presets().onChange = [this] { repaint(); };
            setBounds (480 - 125 - 36, 8, 250 + 72, 36);
        }
        ~PresetBar() override { processor.presets().onChange = nullptr; }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            const float px = 36;
            icon (g, "chevL", px - 34, 8, t.muted, 18);
            g.setColour (t.ctrl);
            g.fillRoundedRectangle (px, 3, 250, 30, 15);
            g.setColour (t.line);
            g.drawRoundedRectangle (px + .5f, 3.5f, 249, 29, 15, 1.0f);
            auto& pm = processor.presets();
            String name = pm.getCurrentDisplayName();
            if (pm.isModified()) name << " *";
            {
                Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (Rectangle<int> ((int) px + 10, 3, 250 - 44, 30));
                text (g, name, px + 16, 23, 13, 600, t.text);
            }
            icon (g, "chevD", px + 250 - 26, 13, t.muted, 10);
            icon (g, "chevR", px + 250 + 16, 8, t.muted, 18);
        }

        void mouseDown (const MouseEvent& e) override
        {
            if (e.x < 34)                     processor.presets().step (-1);
            else if (e.x > 36 + 250 + 2)      processor.presets().step (1);
            else
                menu.show (PopupMenu::Options().withTargetComponent (this).withMinimumWidth (250).withStandardItemHeight (24));
            repaint();
        }

    private:
        pb::Processor& processor;
        pb::PresetMenu menu;
    };

    /** Bypass rechts im Kopf: Kreis 30, an = Akzent mit Schein. */
    class Bypass : public Component
    {
    public:
        explicit Bypass (AudioProcessorValueTreeState& st)
        {
            param = st.getParameter ("bypass");
            attachment = std::make_unique<ParameterAttachment> (*param, [this] (float)
            {
                repaint();
                if (auto* p = getParentComponent()) p->repaint();
            }, st.undoManager);
            attachment->sendInitialUpdate();
            setBounds (960 - 12 - 30 - 2, 26 - 15 - 2, 34, 34);
        }
        bool bypassed() const { return param->getValue() > 0.5f; }

        void paint (Graphics& g) override
        {
            const auto& t = tok();
            const float cx = 17, cy = 17;
            if (! bypassed())
            {
                softCircle (g, cx, cy, 15, A (.35f));
                g.setColour (A (.14f));
                g.fillEllipse (cx - 15, cy - 15, 30, 30);
                g.setColour (ACC());
                g.drawEllipse (cx - 15, cy - 15, 30, 30, 1.5f);
                icon (g, "power", cx - 8, cy - 8, ACC(), 16, 1.6f);
            }
            else
            {
                g.setColour (t.line2);
                g.drawEllipse (cx - 15, cy - 15, 30, 30, 1.5f);
                icon (g, "power", cx - 8, cy - 8, t.faint, 16, 1.6f);
            }
        }
        void mouseDown (const MouseEvent&) override { attachment->setValueAsCompleteGesture (bypassed() ? 0.0f : 1.0f); }

    private:
        RangedAudioParameter* param = nullptr;
        std::unique_ptr<ParameterAttachment> attachment;
    };

    //==============================================================================
    /** Geglätteter Pegel (Anstieg ~10 ms, Abfall ~300 ms bei 30 Hz) und Chip-Halten (300 ms). */
    struct Meter
    {
        float value = 0.0f;
        void push (float peak)
        {
            const float lv = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (peak, -60.0f) + 60.0f) / 60.0f);
            value = lv > value ? value + (lv - value) * 0.95f : value + (lv - value) * 0.105f;
        }
    };

    struct Hold
    {
        int frames = 0;
        bool push (bool on) { frames = on ? 9 : jmax (0, frames - 1); return frames > 0; }
        bool on() const { return frames > 0; }
    };

    /** Überblendung eines Leerzustands: nach 1 s ohne Signal einblenden, sofort ausblenden. */
    struct EmptyFade
    {
        int quiet = 0;
        float alpha = 0.0f;
        void push (bool empty, int delayFrames = 30)
        {
            quiet = empty ? quiet + 1 : 0;
            const float target = quiet > delayFrames ? 1.0f : 0.0f;
            alpha = target > alpha ? jmin (1.0f, alpha + 0.22f) : jmax (0.0f, alpha - 0.22f);
        }
    };

    //==============================================================================
    /** Seite eines Editors (960 × 600): zeichnet sich selbst, refresh() kommt mit 30 Hz. */
    class Page : public Component
    {
    public:
        virtual void refresh() {}
    };

    /** Grundeditor der Familie: 960 × 600, skalierbar (8 : 5), Inhalt in einer Seite mit Transform. */
    class Editor : public AudioProcessorEditor,
                   private Timer,
                   private ChangeListener,
                   private pb::i18n::Listener
    {
    public:
        Editor (pb::Processor& p, std::unique_ptr<Page> pageToOwn) : AudioProcessorEditor (p), page (std::move (pageToOwn))
        {
            addAndMakeVisible (*page);
            setResizable (true, true);
            setResizeLimits (960 * 3 / 4, 600 * 3 / 4, 960 * 2, 600 * 2);
            if (auto* c = getConstrainer())
                c->setFixedAspectRatio (960.0 / 600.0);
            setSize (960, 600);
            ds::Theme::get().addChangeListener (this);
            page->refresh();
            startTimerHz (30);
        }
        ~Editor() override
        {
            stopTimer();
            ds::Theme::get().removeChangeListener (this);
        }
        void paint (Graphics& g) override { g.fillAll (tok().bgBottom); }
        void resized() override
        {
            // alte/gespeicherte Größen mit anderem Seitenverhältnis: Breite behalten (Offener Punkt 1)
            if (std::abs (getHeight() * 960 - getWidth() * 600) > 960)
            {
                setSize (getWidth(), roundToInt (getWidth() * 600.0 / 960.0));
                return;
            }
            page->setTransform (AffineTransform::scale ((float) getWidth() / 960.0f));
            page->setBounds (0, 0, 960, 600);
        }

    private:
        void timerCallback() override { page->refresh(); }
        void changeListenerCallback (ChangeBroadcaster*) override { repaintAll (*page); }
        void languageChanged() override { repaintAll (*page); }
        static void repaintAll (Component& c)
        {
            c.repaint();
            for (auto* ch : c.getChildren()) repaintAll (*ch);
        }

        std::unique_ptr<Page> page;
    };
}
