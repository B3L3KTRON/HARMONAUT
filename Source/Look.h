#pragma once
// Harmonaut – Look & Feel: zwei Looks (Vintage / Minimal), Moog-Knöpfe, Wippschalter, Holz.
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace hm
{
using juce::Colour; using juce::Graphics; using juce::Rectangle;

inline Colour C (juce::uint32 argb) { return Colour (argb); }
inline juce::String upper (const juce::String& t)
{
    return t.toUpperCase().replace (juce::String::fromUTF8 ("ä"), juce::String::fromUTF8 ("Ä")).replace (juce::String::fromUTF8 ("ö"), juce::String::fromUTF8 ("Ö")).replace (juce::String::fromUTF8 ("ü"), juce::String::fromUTF8 ("Ü"));
}

struct Palette
{
    bool min = false;
    Colour bg, deck, deckText, dim, lamp, ivory, led;
    Colour zone[7];        // 1..6 (Index 0 ungenutzt), Vintage: Lackfarbe, Minimal: Akzent
    Colour zoneText[7];
};

inline Palette makePalette (bool minimal)
{
    Palette p; p.min = minimal;
    p.lamp = C (0xffff7a2e); p.ivory = C (0xffe8eef0); p.led = C (0xffff3b28);
    if (! minimal)
    {
        p.bg = C (0xff121212); p.deck = C (0xff1a1a1a); p.deckText = C (0xffe9e3d6); p.dim = C (0xffa8a194);
        p.zone[1] = C (0xff6a9bbd); p.zone[2] = C (0xffe1b75e); p.zone[3] = C (0xffb5443a); p.zone[4] = C (0xff86964f); p.zone[5] = C (0xff181818); p.zone[6] = C (0xff242424);
        for (auto& c : p.zoneText) c = C (0xfff6f1e6);
        p.zoneText[2] = C (0xff2b2418);
    }
    else
    {
        p.bg = C (0xff141415); p.deck = C (0xffece5d3); p.deckText = C (0xff1b1b1b); p.dim = C (0xffa9a59c);
        p.zone[1] = C (0xffff6a4a); p.zone[2] = C (0xfff4a13a); p.zone[3] = C (0xffe9dd7c); p.zone[4] = C (0xff7fe0b4); p.zone[5] = C (0xffb8c2e8); p.zone[6] = C (0xffff8fc8);
        for (int i = 0; i < 7; ++i) p.zoneText[i] = p.zone[i];
    }
    return p;
}

// ---------- Holztextur (prozedural, Walnuss) ----------
inline juce::Image woodImage()
{
    static juce::Image img;
    if (img.isValid()) return img;
    const int W = 1600, H = 260; img = juce::Image (juce::Image::RGB, W, H, false);
    auto hsh = [] (int x, int y) { double s = std::sin (x * 127.1 + y * 311.7) * 43758.5453; return s - std::floor (s); };
    auto N = [&] (double x, double y) {
        const int xi = (int) std::floor (x), yi = (int) std::floor (y); const double xf = x - xi, yf = y - yi;
        const double u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf);
        const double a = hsh (xi, yi), b = hsh (xi + 1, yi), c = hsh (xi, yi + 1), d = hsh (xi + 1, yi + 1);
        return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v; };
    auto F = [&] (double x, double y, int o) { double t = 0, a = .5, f = 1; for (int i = 0; i < o; ++i) { t += a * N (x * f, y * f); a *= .5; f *= 2.03; } return t; };
    const float L[3] = { 146, 88, 54 }, M[3] = { 101, 55, 32 }, D[3] = { 46, 22, 12 };
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            const double warp = F (x * .0016, y * .008, 4) * 7 + F (x * .01, y * .05, 2) * .5;
            const double ring = std::abs (std::sin (y * .045 + warp));
            const double line = std::pow (1 - ring, 14);
            const double fig = F (x * .004, y * .03, 3), streak = F (x * .0009, y * .7, 4), fine = F (x * .003, y * 1.6, 2);
            double v = .42 * std::pow (ring, .7) + .33 * fig + .25 * fine; v = v * (.82 + .32 * streak) - line * .3;
            const double pore = hsh (x / 5, y) > .992 ? .7 : 1; v = juce::jlimit (0.0, 1.0, .15 + v * .8) * pore;
            float c[3];
            for (int i = 0; i < 3; ++i) c[i] = v < .5 ? D[i] + (M[i] - D[i]) * (float) v * 2 : M[i] + (L[i] - M[i]) * (float) (v - .5) * 2;
            bd.setPixelColour (x, y, Colour ((juce::uint8) c[0], (juce::uint8) (c[1] * .97f), (juce::uint8) (c[2] * .92f)));
        }
    return img;
}

inline void drawScrew (Graphics& g, juce::Point<float> c, float r)
{
    juce::ColourGradient gr (C (0xfffafafa), c.x - r * .4f, c.y - r * .5f, C (0xff5d5f61), c.x + r, c.y + r, true);
    gr.addColour (.45, C (0xffa9abad));
    g.setGradientFill (gr); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (C (0xa0000000)); g.drawLine (c.x - r * .65f, c.y + r * .65f, c.x + r * .65f, c.y - r * .65f, r * .32f);
}

// ---------- Look & Feel ----------
class Lnf : public juce::LookAndFeel_V4
{
public:
    Palette pal = makePalette (false);
    void setMinimal (bool m) { pal = makePalette (m); setColour (juce::PopupMenu::backgroundColourId, m ? C (0xff1e1e20) : C (0xff151515));
        setColour (juce::PopupMenu::textColourId, C (0xffe9e4d8)); setColour (juce::PopupMenu::highlightedBackgroundColourId, m ? C (0xffefe7d6) : pal.lamp);
        setColour (juce::PopupMenu::highlightedTextColourId, C (0xff141414)); setColour (juce::ComboBox::textColourId, C (0xffe9e4d8));
        setColour (juce::TooltipWindow::backgroundColourId, C (0xff1b1b1b)); setColour (juce::TooltipWindow::textColourId, C (0xffe9e4d8)); setColour (juce::TooltipWindow::outlineColourId, C (0xff000000)); }
    Lnf() { setMinimal (false); }

    static Colour propColour (const juce::Component& c, const char* key, Colour def)
    {
        auto v = c.getProperties()[key]; return v.isVoid() ? def : Colour ((juce::uint32) (juce::int64) v);
    }
    juce::Font uiFont (float h, bool bold = true) const
    {
        auto f = juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
        if (! pal.min) f.setHorizontalScale (.86f);
        return f;
    }

    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const float size = (float) juce::jmin (w, h), cx = x + w * .5f, cy = y + h * .5f;
        const float ang = a0 + pos * (a1 - a0);
        const Colour acc = propColour (s, "c", C (0xffefe7d6)), tick = propColour (s, "tick", C (0xffcfc9bd));
        if (pal.min)
        {
            const float r = size * .42f;
            juce::Path tr; tr.addCentredArc (cx, cy, r, r, 0, a0, a1, true);
            g.setColour (C (0x8c000000)); g.strokePath (tr, juce::PathStrokeType (size * .08f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            juce::Path va; va.addCentredArc (cx, cy, r, r, 0, a0, juce::jmax (a0 + .001f, ang), true);
            g.setColour (acc); g.strokePath (va, juce::PathStrokeType (size * .08f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const float dr = size * .32f;
            g.setGradientFill (juce::ColourGradient (C (0xff2c2c2e), cx - dr * .3f, cy - dr * .5f, C (0xff0b0b0c), cx + dr, cy + dr, true));
            g.fillEllipse (cx - dr, cy - dr, dr * 2, dr * 2);
            g.setColour (C (0xffefe7d6));
            g.drawLine (cx + std::sin (ang) * dr * .42f, cy - std::cos (ang) * dr * .42f, cx + std::sin (ang) * dr * .85f, cy - std::cos (ang) * dr * .85f, size * .045f);
            return;
        }
        // Vintage / Moog: Skala, Schatten, geriffelter Rand, Aluminiumkappe
        const float R = size * .5f;
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * i / 10.0f; const bool on = i / 10.0f <= pos + .001f;
            g.setColour (tick.withAlpha (on ? 1.0f : .45f));
            const float r1 = R * (i % 5 ? .86f : .82f), r2 = R * .98f;
            g.drawLine (cx + std::sin (a) * r1, cy - std::cos (a) * r1, cx + std::sin (a) * r2, cy - std::cos (a) * r2, 1.3f);
        }
        const float rs = R * .78f, rf = R * .62f, rc = R * .33f;
        g.setColour (C (0x8c000000)); g.fillEllipse (cx - rs + 1, cy - rs + 3, rs * 2, rs * 2.02f);
        g.setGradientFill (juce::ColourGradient (C (0xff2a2a2a), cx, cy - rs * .4f, C (0xff000000), cx + rs, cy + rs, true));
        g.fillEllipse (cx - rs, cy - rs, rs * 2, rs * 2);
        for (int i = 0; i < 36; ++i)
        {
            const float a = ang + i * juce::MathConstants<float>::twoPi / 36.0f;
            g.setColour (i % 2 ? C (0xff3d3d3d) : C (0xff050505));
            g.drawLine (cx + std::sin (a) * (rs - R * .14f), cy - std::cos (a) * (rs - R * .14f), cx + std::sin (a) * (rs - .5f), cy - std::cos (a) * (rs - .5f), 1.2f);
        }
        g.setGradientFill (juce::ColourGradient (C (0xff343434), cx, cy - rf, C (0xff070707), cx, cy + rf, false));
        g.fillEllipse (cx - rf, cy - rf, rf * 2, rf * 2);
        g.setGradientFill (juce::ColourGradient (C (0x60ffffff), cx, cy - rf, C (0xb0000000), cx, cy + rf, false));
        g.drawEllipse (cx - rf, cy - rf, rf * 2, rf * 2, 1.1f);
        g.setColour (C (0xfff6f1e4));
        g.drawLine (cx + std::sin (ang) * rf * .66f, cy - std::cos (ang) * rf * .66f, cx + std::sin (ang) * rf * .98f, cy - std::cos (ang) * rf * .98f, 2.3f);
        juce::ColourGradient cg (C (0xfffbfbfb), cx - rc * .35f, cy - rc * .55f, C (0xff5d6165), cx + rc, cy + rc, true);
        cg.addColour (.35, C (0xffcfd2d5)); cg.addColour (.75, C (0xff8e9296));
        g.setGradientFill (cg); g.fillEllipse (cx - rc, cy - rc, rc * 2, rc * 2);
        for (int k = 1; k <= 4; ++k) { const float rr = rc * k / 5.0f; g.setColour ((k % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (.08f)); g.drawEllipse (cx - rr, cy - rr, rr * 2, rr * 2, .7f); }
        g.setColour (C (0xff4a4c50)); g.drawEllipse (cx - rc, cy - rc, rc * 2, rc * 2, .7f);
        g.setColour (C (0xff222222));
        g.drawLine (cx + std::sin (ang) * rc * .3f, cy - std::cos (ang) * rc * .3f, cx + std::sin (ang) * rc * .85f, cy - std::cos (ang) * rc * .85f, 1.4f);
    }

    void drawButtonBackground (Graphics& g, juce::Button& b, const Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (.5f);
        const bool on = b.getToggleState();
        const juce::String kind = b.getProperties()["kind"].toString();
        const Colour acc = propColour (b, "c", pal.lamp);
        if (pal.min)
        {
            const float rad = kind == "step" ? 9.0f : r.getHeight() * .5f;
            Colour f = kind == "white" ? C (0xff232325) : kind == "black" ? C (0xff0f0f10) : C (0xff262628);
            if (kind == "seg") f = Colour();
            if (on) f = kind == "white" || kind == "black" ? acc : (kind == "go" ? C (0xffff6a4a) : C (0xffefe7d6));
            if (kind == "go" && ! on) f = C (0xffefe7d6);
            if (kind == "outline" && ! on) { g.setColour (acc); g.drawRoundedRectangle (r.reduced (1), rad, 1.5f); if (over) { g.setColour (acc.withAlpha (.1f)); g.fillRoundedRectangle (r, rad); } return; }
            if (! f.isTransparent()) { g.setColour (over && ! on ? f.brighter (.12f) : f); g.fillRoundedRectangle (r, rad); }
            return;
        }
        const float rad = 4.0f;
        if (down) r.translate (0, 1.5f);
        if (kind != "seg") { g.setColour (C (0xff000000)); g.fillRoundedRectangle (r.translated (0, 2), rad); }
        juce::ColourGradient gr;
        if (on || kind == "go") gr = juce::ColourGradient (C (0xffffa266), 0, r.getY(), pal.lamp, 0, r.getBottom(), false);
        else if (kind == "white" || kind == "light") gr = juce::ColourGradient (C (0xfff4f6f7), 0, r.getY(), C (0xffcfd6da), 0, r.getBottom(), false);
        else if (kind == "black") gr = juce::ColourGradient (C (0xff2e2e2e), 0, r.getY(), C (0xff111111), 0, r.getBottom(), false);
        else gr = juce::ColourGradient (over ? C (0xff444444) : C (0xff3a3a3a), 0, r.getY(), C (0xff262626), 0, r.getBottom(), false);
        if (on && kind == "go") gr = juce::ColourGradient (C (0xfff4f6f7), 0, r.getY(), C (0xffcfd6da), 0, r.getBottom(), false);
        if (on && kind == "rec") gr = juce::ColourGradient (C (0xffff6a55), 0, r.getY(), C (0xffd8281a), 0, r.getBottom(), false);
        g.setGradientFill (gr); g.fillRoundedRectangle (r, rad);
        if (on && kind != "go") { g.setColour (pal.lamp.withAlpha (.35f)); g.drawRoundedRectangle (r.expanded (1.5f), rad + 1, 2.0f); }
        g.setColour (juce::Colours::white.withAlpha (.12f)); g.drawLine (r.getX() + 2, r.getY() + 1, r.getRight() - 2, r.getY() + 1, 1.0f);
        g.setColour (C (0xff000000)); g.drawRoundedRectangle (r, rad, 1.0f);
    }
    void drawButtonText (Graphics& g, juce::TextButton& b, bool, bool down) override
    {
        const bool on = b.getToggleState(); const juce::String kind = b.getProperties()["kind"].toString();
        Colour c;
        if (pal.min)
        {
            c = on ? C (0xff141414) : (kind == "seg" ? C (0xffa9a59c) : C (0xffe9e4d8));
            if (kind == "go") c = on ? juce::Colours::white : C (0xff141414);
            if (kind == "outline") c = propColour (b, "c", pal.lamp);
            if ((kind == "white" || kind == "black") && on) c = C (0xff141414);
        }
        else
        {
            c = (on || kind == "go") ? C (0xff2a1206) : (kind == "white" || kind == "light") ? C (0xff1d1d1d) : C (0xffe8e2d4);
            if (on && kind == "go") c = C (0xff1d1d1d);
            if (on && kind == "rec") c = juce::Colours::white;
        }
        if (! b.isEnabled()) c = c.withAlpha (.4f);
        const float fh = (float) b.getProperties().getWithDefault ("fh", 14.0);
        g.setColour (c); g.setFont (uiFont (fh));
        auto r = b.getLocalBounds(); if (down && ! pal.min) r.translate (0, 1);
        juce::String t = b.getButtonText(); if (! pal.min && kind != "white" && kind != "black" && kind != "free") t = upper (t);
        g.drawFittedText (t, r.reduced (4, 0), juce::Justification::centred, 1, .8f);
    }

    void drawToggleButton (Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat(); const bool on = b.getToggleState();
        const Colour acc = propColour (b, "c", pal.lamp), txt = propColour (b, "txt", C (0xfff6f1e6));
        const float sw = 46, sh = 26; auto s = Rectangle<float> (r.getRight() - sw, r.getCentreY() - sh / 2, sw, sh);
        if (pal.min)
        {
            s = s.reduced (3, 2); g.setColour (on ? acc : C (0xff0f0f10)); g.fillRoundedRectangle (s, s.getHeight() / 2);
            const float d = s.getHeight() - 6; g.setColour (on ? C (0xff141414) : C (0xff6d6a64));
            g.fillEllipse (on ? s.getRight() - d - 3 : s.getX() + 3, s.getY() + 3, d, d);
        }
        else
        {
            g.setColour (C (0xff000000)); g.fillRoundedRectangle (s, 3);
            auto in = s.reduced (2);
            g.setGradientFill (on ? juce::ColourGradient (C (0xffffa266), 0, in.getY(), pal.lamp, 0, in.getBottom(), false)
                                  : juce::ColourGradient (C (0xff3a3a3a), 0, in.getY(), C (0xff1a1a1a), 0, in.getBottom(), false));
            g.fillRoundedRectangle (in, 2);
            auto knob = Rectangle<float> (on ? in.getRight() - 19 : in.getX() + 1, in.getY() + 1, 18, in.getHeight() - 2);
            g.setGradientFill (on ? juce::ColourGradient (C (0xfffff3e6), 0, knob.getY(), C (0xffffd1b0), 0, knob.getBottom(), false)
                                  : juce::ColourGradient (C (0xff8a8a8a), 0, knob.getY(), C (0xff555555), 0, knob.getBottom(), false));
            g.fillRoundedRectangle (knob, 2);
            if (on) { g.setColour (pal.lamp.withAlpha (.35f)); g.drawRoundedRectangle (s.expanded (1.5f), 4, 2); }
        }
        auto tr = r.withTrimmedRight (sw + 6);
        const juce::String sub = b.getProperties()["sub"].toString();
        g.setColour (txt); g.setFont (uiFont (15));
        juce::String t = b.getButtonText(); if (! pal.min) t = upper (t);
        if (sub.isEmpty()) g.drawFittedText (t, tr.toNearestInt(), juce::Justification::centredLeft, 1);
        else
        {
            g.drawFittedText (t, tr.withHeight (r.getHeight() * .55f).toNearestInt(), juce::Justification::bottomLeft, 1);
            g.setColour (txt.withAlpha (.75f)); g.setFont (juce::Font (juce::FontOptions (12.0f)));
            g.drawFittedText (sub, tr.withTrimmedTop (r.getHeight() * .55f).toNearestInt(), juce::Justification::topLeft, 1);
        }
    }

    void drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& cb) override
    {
        auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (.5f);
        if (pal.min) { g.setColour (propColour (cb, "bg", C (0xff1e1e20))); g.fillRoundedRectangle (r, r.getHeight() / 2); }
        else
        {
            g.setColour (C (0xff0d0d0d)); g.fillRoundedRectangle (r, 3);
            g.setColour (C (0xff000000)); g.drawRoundedRectangle (r, 3, 1);
            g.setColour (juce::Colours::white.withAlpha (.08f)); g.drawLine (r.getX() + 2, r.getBottom() + .5f, r.getRight() - 2, r.getBottom() + .5f);
        }
        juce::Path arrow; const float ax = (float) w - 18, ay = h * .5f;
        arrow.addTriangle (ax - 5, ay - 2.5f, ax + 5, ay - 2.5f, ax, ay + 3.5f);
        g.setColour (C (0xff959ca5)); g.fillPath (arrow);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (15.0f)); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override { label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2); label.setFont (getComboBoxFont (box)); }
    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (15.0f)); }
};
} // namespace hm
