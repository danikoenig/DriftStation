#pragma once
#include <juce_graphics/juce_graphics.h>
#include <array>

// Themes wie bei den anderen Plugins von Dani Koenig: Init, Light Gray, Dark, Colorblind.
// Die Farbnamen (card, text, accent ...) zeigen immer auf das aktive Theme. Der Editor aktiviert
// vor dem Zeichnen sein Theme (activate), so kommen sich zwei offene Fenster nicht in die Quere.
namespace DriftColours
{
    struct Theme
    {
        const char* name = "Init";
        const char* fontName = "";   // leer = JUCE-Standardschrift
        juce::Colour bgTop, bgBottom, card, cardBorder, inset;
        juce::Colour accent, accent2, clip, warn, ok, rec;
        juce::Colour text, textDim, knobTrack, knobBody;
        juce::Colour frame;          // Rahmen ums Fenster
        std::array<juce::Colour, 4> algoCols;   // 2 Delays, 4 Delays, Reverb, Granular
    };

    inline const Theme& themeFor (int index)
    {
        static const std::array<Theme, 4> all = []
        {
            std::array<Theme, 4> a;
            auto C = [] (juce::uint32 v) { return juce::Colour (v); };
            {
                auto& t = a[0];
                t.name = "Init";
                t.bgTop = C (0xff14161c);   t.bgBottom = C (0xff0c0d11);
                t.card = C (0xff1b1d24);    t.cardBorder = C (0xff2a2d36);  t.inset = C (0xff111218);
                t.accent = C (0xff5ce1e6);  t.accent2 = C (0xffa78bfa);     t.clip = C (0xffff4d5e);
                t.warn = C (0xffffd54f);    t.ok = C (0xff69f0ae);          t.rec = C (0xffff5a5f);
                t.text = C (0xffeceef2);    t.textDim = C (0xff7d828c);
                t.knobTrack = C (0xff2a2d35); t.knobBody = C (0xff24262d);
                t.frame = C (0xffff7a2f);
                t.algoCols = { C (0xff5ce1e6), C (0xff4fa3ff), C (0xffa78bfa), C (0xffffb347) };
            }
            {
                auto& t = a[1];
                t.name = "Light Gray";
                t.fontName = "Avenir Next";
                t.bgTop = C (0xff535353);   t.bgBottom = C (0xff494949);
                t.card = C (0xff5c5c5c);    t.cardBorder = C (0xff2a2a2a);  t.inset = C (0xff1f1f1f);
                t.accent = C (0xff6fe6ea);  t.accent2 = C (0xffc4b2ff);     t.clip = C (0xffff5a64);
                t.warn = C (0xffffd95e);    t.ok = C (0xff7ef0b4);          t.rec = C (0xffff6268);
                t.text = C (0xffeeeeee);    t.textDim = C (0xffb4b4b4);
                t.knobTrack = C (0xff3b3b3b); t.knobBody = C (0xff676767);
                t.frame = C (0xff151515);
                t.algoCols = { C (0xff6fe6ea), C (0xff7ab8ff), C (0xffc4b2ff), C (0xffffc46e) };
            }
            {
                auto& t = a[2];
                t.name = "Dark";
                t.fontName = "Helvetica Neue";
                t.bgTop = C (0xff0a0a0b);   t.bgBottom = C (0xff030304);
                t.card = C (0xff111214);    t.cardBorder = C (0xff373b40);  t.inset = C (0xff050506);
                t.accent = C (0xff3fb6bb);  t.accent2 = C (0xff8a75d6);     t.clip = C (0xffd94a55);
                t.warn = C (0xffd9b648);    t.ok = C (0xff4fc48d);          t.rec = C (0xffd94a55);
                t.text = C (0xffeef1f4);    t.textDim = C (0xff868d95);
                t.knobTrack = C (0xff24272b); t.knobBody = C (0xff141518);
                t.frame = C (0xff6d747c);
                t.algoCols = { C (0xff3fb6bb), C (0xff3d86d6), C (0xff8a75d6), C (0xffd9963a) };
            }
            {
                // Okabe-Ito-Farben: fuer alle Arten von Farbenblindheit unterscheidbar
                auto& t = a[3];
                t.name = "Colorblind";
                t.bgTop = C (0xff14161c);   t.bgBottom = C (0xff0c0d11);
                t.card = C (0xff1b1d24);    t.cardBorder = C (0xff3a3e46);  t.inset = C (0xff111218);
                t.accent = C (0xff56b4e9);  t.accent2 = C (0xffcc79a7);     t.clip = C (0xffd55e00);
                t.warn = C (0xfff0e442);    t.ok = C (0xff009e73);          t.rec = C (0xffd55e00);
                t.text = C (0xfff4f4f4);    t.textDim = C (0xff8d929c);
                t.knobTrack = C (0xff2c2f36); t.knobBody = C (0xff26282e);
                t.frame = C (0xffe69f00);
                t.algoCols = { C (0xff56b4e9), C (0xff0072b2), C (0xffcc79a7), C (0xffe69f00) };
            }
            return a;
        }();
        return all[(size_t) juce::jlimit (0, (int) all.size() - 1, index)];
    }

    inline juce::StringArray themeNames()
    {
        juce::StringArray n;
        for (int i = 0; i < 4; ++i) n.add (themeFor (i).name);
        return n;
    }

    // Aktives Theme (Kopie, damit die Namen unten feste Referenzen sein koennen)
    inline Theme& active()       { static Theme t = themeFor (0); return t; }
    inline int& activeIndex()    { static int i = 0; return i; }
    inline void activate (int index)
    {
        index = juce::jlimit (0, 3, index);
        if (index == activeIndex()) return;
        activeIndex() = index;
        active() = themeFor (index);
    }

    inline juce::Colour& bgTop      = active().bgTop;
    inline juce::Colour& bgBottom   = active().bgBottom;
    inline juce::Colour& card       = active().card;
    inline juce::Colour& cardBorder = active().cardBorder;
    inline juce::Colour& inset      = active().inset;
    inline juce::Colour& accent     = active().accent;    // Cyan
    inline juce::Colour& accent2    = active().accent2;   // Violett
    inline juce::Colour& clip       = active().clip;      // Rot (Limiter)
    inline juce::Colour& warn       = active().warn;      // Gelb
    inline juce::Colour& ok         = active().ok;        // Gruen
    inline juce::Colour& rec        = active().rec;       // Record
    inline juce::Colour& text       = active().text;
    inline juce::Colour& textDim    = active().textDim;
    inline juce::Colour& knobTrack  = active().knobTrack;
    inline juce::Colour& knobBody   = active().knobBody;
    inline juce::Colour& frame      = active().frame;

    // Algorithmus-Farben
    inline juce::Colour algo (int i) { return active().algoCols[(size_t) juce::jlimit (0, 3, i)]; }

    // Schrift des aktiven Themes (auf dem Mac; sonst Standardschrift)
    inline juce::FontOptions fontOpts (float size, int style = juce::Font::plain)
    {
        juce::FontOptions f (size, style);
       #if JUCE_MAC
        if (active().fontName[0] != 0) f = f.withName (active().fontName);
       #endif
        return f;
    }
}
