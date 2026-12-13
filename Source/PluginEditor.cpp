#include "PluginEditor.h"
#include <cstring>

using namespace hm;
using juce::Colour; using juce::Graphics; using juce::Rectangle;

static Lnf* L (juce::Component* c) { return dynamic_cast<Lnf*> (&c->getLookAndFeel()); }
static juce::Font F (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
static juce::Font mono (float h) { return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain)); }

// ---------- Logo ----------
void hm::drawMark (Graphics& g, Rectangle<float> r, Colour ink, Colour cut, Colour lamp)
{
    const float s = r.getWidth() / 48.0f; auto T = juce::AffineTransform::scale (s).translated (r.getX(), r.getY());
    auto rot = juce::AffineTransform::rotation (juce::degreesToRadians (-22.0f), 24, 24).followedBy (T);
    juce::Path orbit; orbit.addEllipse (2, 15.8f, 44, 16.4f);
    g.setColour (ink.withAlpha (.55f)); g.strokePath (orbit, juce::PathStrokeType (2.2f * s), rot);
    auto bar = [&] (float x, float y, float w, Colour c) { juce::Path p; p.addRoundedRectangle (x, y, w, 5.2f, 2.6f); g.setColour (c); g.fillPath (p, T); };
    bar (14, 12.5f, 20, ink); bar (11, 21.4f, 26, lamp); bar (14, 30.3f, 20, ink);
    juce::Path front; front.startNewSubPath (2, 24); front.cubicTo (2, 30, 46, 30, 46, 24);
    g.setColour (cut); g.strokePath (front, juce::PathStrokeType (5.5f * s), rot);
    g.setColour (ink); g.strokePath (front, juce::PathStrokeType (2.2f * s), rot);
}

// ---------- Kopfzeile ----------
void Header::paint (Graphics& g)
{
    auto* l = L (this); const bool m = l->pal.min;
    g.setGradientFill (juce::ColourGradient (m ? Colour (0xff161617) : Colour (0xff262626), 0, 0, m ? Colour (0xff161617) : Colour (0xff151515), 0, (float) getHeight(), false));
    g.fillAll();
    g.setColour (juce::Colours::black); g.drawLine (0, (float) getHeight() - .5f, (float) getWidth(), (float) getHeight() - .5f);
    drawMark (g, { 16, 12, 32, 32 }, Colour (0xffefe9dc), m ? Colour (0xff161617) : Colour (0xff1f1f1f), l->pal.lamp);
    auto f = F (17, true); f.setExtraKerningFactor (.18f);
    g.setColour (Colour (0xffefe9dc)); g.setFont (f); g.drawText ("HARMONAUT", 58, 0, 220, getHeight(), juce::Justification::centredLeft);
}

// ---------- Paneele ----------
static void drawIcon (Graphics& g, int zone, Rectangle<float> r, Colour c)
{
    const float s = r.getWidth() / 64.0f; auto T = juce::AffineTransform::scale (s).translated (r.getX(), r.getY());
    juce::Path p; juce::PathStrokeType st (2.2f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (c);
    switch (zone)
    {
        case 1: { p.addEllipse (19, 19, 26, 26); g.strokePath (p, st, T);
                  for (int i = 0; i < 12; ++i) { const float a = i * juce::MathConstants<float>::pi / 6 - juce::MathConstants<float>::halfPi, rr = i == 0 ? 3.6f : 2.3f;
                      juce::Path d; d.addEllipse (32 + 22 * std::cos (a) - rr, 32 + 22 * std::sin (a) - rr, rr * 2, rr * 2); g.fillPath (d, T); } break; }
        case 2: p.addRoundedRectangle (17, 13, 30, 9, 4.5f); p.addRoundedRectangle (10, 27.5f, 44, 9, 4.5f); p.addRoundedRectangle (17, 42, 30, 9, 4.5f); g.strokePath (p, st, T); break;
        case 3: for (int k = 0; k < 3; ++k) { const float y = 22 + k * 11.0f; p.startNewSubPath (6, y); p.cubicTo (12, y - 8, 18, y - 8, 24, y); p.cubicTo (30, y + 8, 36, y + 8, 42, y); p.cubicTo (48, y - 8, 54, y - 8, 58, y - 3); } g.strokePath (p, st, T); break;
        case 4: p.addEllipse (9, 17, 30, 30); p.addEllipse (25, 17, 30, 30); g.strokePath (p, st, T); break;
        case 5: p.addRectangle (10, 18, 44, 28); for (float x : { 21.0f, 32.0f, 43.0f }) { p.startNewSubPath (x, 18); p.lineTo (x, 46); } p.startNewSubPath (10, 32); p.lineTo (54, 32); g.strokePath (p, st, T); break;
        case 6: p.startNewSubPath (6, 32); p.lineTo (14, 32); p.lineTo (19, 18); p.lineTo (26, 48); p.lineTo (33, 10); p.lineTo (40, 44); p.lineTo (46, 24); p.lineTo (50, 32); p.lineTo (58, 32); g.strokePath (p, st, T); break;
        default: break;
    }
}

void Panel::paint (Graphics& g)
{
    auto* l = L (this); const auto& P = l->pal; auto r = getLocalBounds().toFloat();
    const bool isDeck = zone == 0 || zone == 5;
    if (P.min)
    {
        if (deck) { g.setColour (P.deck); g.fillRect (r); return; }
        if (isDeck) { g.setColour (Colour (0xff19191b)); g.fillRect (r); if (zone == 5) { g.setGradientFill (juce::ColourGradient (Colour (0xff19191b), 0, 0, P.zone[5].interpolatedWith (Colour (0xff19191b), .82f), 0, r.getBottom(), false)); g.fillRect (r); } }
        if (isDeck && title.isNotEmpty())
        {
            const float ty = zone == 5 ? 14.0f : (r.getHeight() - 26) / 2; float tx = 18;
            const Colour c = zone == 5 ? P.zone[5] : Colour (0xffe9e4d8);
            if (b.isNotEmpty()) { g.setColour (c); g.drawEllipse (tx, ty + 2, 22, 22, 1.5f); g.setFont (F (12, true)); g.drawText (b, Rectangle<float> (tx, ty + 2, 22, 22), juce::Justification::centred); tx += 30; }
            auto f = F (15, true); f.setExtraKerningFactor (.14f); g.setColour (c); g.setFont (f); g.drawText (hm::upper (title), Rectangle<float> (tx, ty, 200, 26), juce::Justification::centredLeft);
            if (sub.isNotEmpty()) { g.setColour (P.dim); g.setFont (F (12)); g.drawText (sub, Rectangle<float> (tx, ty + 24, 200, 16), juce::Justification::centredLeft); }
            return;
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (Colour (0xff19191b), 0, r.getHeight() * .22f, P.zone[zone].interpolatedWith (Colour (0xff19191b), .66f), 0, r.getBottom(), false));
            g.fillRect (r);
            drawIcon (g, zone, { r.getCentreX() - 22, 14, 44, 44 }, P.zone[zone]);
        }
        g.setColour (juce::Colours::black); g.drawLine (r.getRight() - .5f, 0, r.getRight() - .5f, r.getBottom());
        if (title.isNotEmpty() && zone != 5)
        {
            auto t = r.removeFromBottom ((float) titleH).reduced (16, 6);
            g.setColour (P.zone[zone]); g.drawEllipse (t.getX(), t.getY() + 4, 20, 20, 1.5f);
            g.setFont (F (12, true)); g.drawText (b, Rectangle<float> (t.getX(), t.getY() + 4, 20, 20), juce::Justification::centred);
            auto f = F (15, true); f.setExtraKerningFactor (.14f); g.setFont (f);
            g.drawText (hm::upper (title), t.withTrimmedLeft (30).withHeight (20), juce::Justification::centredLeft);
            g.setColour (P.dim); g.setFont (F (12)); g.drawText (sub, t.withTrimmedLeft (30).withTrimmedTop (21), juce::Justification::topLeft);
        }
        return;
    }
    // Vintage
    if (isDeck)
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xff1e1e1e), 0, 0, Colour (0xff131313), 0, r.getBottom(), false)); g.fillRect (r);
        g.setColour (juce::Colours::white.withAlpha (.07f)); g.drawLine (0, .5f, r.getRight(), .5f);
        g.setColour (juce::Colours::black); g.drawRect (r, 1.5f);
        if (zone == 0 && deck) { drawScrew (g, { 9, 9 }, 4.5f); drawScrew (g, { r.getRight() - 9, 9 }, 4.5f); }
        if (title.isNotEmpty())
        {
            const float ty = zone == 5 ? 14.0f : (r.getHeight() - 26) / 2;
            float tx = 18;
            if (b.isNotEmpty()) { g.setColour (P.lamp); g.fillEllipse (tx, ty + 2, 22, 22); g.setColour (C (0xff2a1206)); g.setFont (F (12, true)); g.drawText (b, Rectangle<float> (tx, ty + 2, 22, 22), juce::Justification::centred); tx += 30; }
            g.setColour (P.deckText); g.setFont (l->uiFont (20)); g.drawText (hm::upper (title), Rectangle<float> (tx, ty, 200, 26), juce::Justification::centredLeft);
            if (sub.isNotEmpty()) { g.setColour (P.dim); g.setFont (F (12)); g.drawText (sub, Rectangle<float> (tx, ty + 24, 200, 16), juce::Justification::centredLeft); }
        }
        return;
    }
    const Colour base = P.zone[zone];
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (r, 6);
    auto in = r.reduced (2);
    g.setGradientFill (juce::ColourGradient (base.brighter (.1f), 0, in.getY(), base.darker (.12f), 0, in.getBottom(), false));
    g.fillRoundedRectangle (in, 5);
    juce::Random rnd (zone * 77);  // feines Lackkorn
    for (int i = 0; i < (int) (in.getWidth() * in.getHeight() / 40); ++i)
    { g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (.035f)); g.fillRect (in.getX() + rnd.nextFloat() * in.getWidth(), in.getY() + rnd.nextFloat() * in.getHeight(), 1.0f, 1.0f); }
    g.setColour (juce::Colours::white.withAlpha (.25f)); g.drawLine (in.getX() + 4, in.getY() + 1, in.getRight() - 4, in.getY() + 1);
    drawScrew (g, { in.getX() + 8, in.getY() + 8 }, 4.5f); drawScrew (g, { in.getRight() - 8, in.getY() + 8 }, 4.5f);
    const Colour tc = P.zoneText[zone];
    auto t = in.removeFromBottom ((float) titleH);
    const float dash[] = { 5, 4 }; g.setColour (zone == 2 ? Colour (0x38402800) : Colour (0x47000000));
    g.drawDashedLine ({ t.getX(), t.getY(), t.getRight(), t.getY() }, dash, 2, 2.0f);
    t = t.reduced (12, 6);
    g.setColour (tc); g.fillEllipse (t.getX(), t.getCentreY() - 11, 22, 22);
    g.setColour (zone == 2 ? base : Colour (0xff111111)); g.setFont (F (12, true)); g.drawText (b, Rectangle<float> (t.getX(), t.getCentreY() - 11, 22, 22), juce::Justification::centred);
    g.setColour (tc); auto f = l->uiFont (22); f.setExtraKerningFactor (.06f); g.setFont (f);
    g.drawText (hm::upper (title), t.withTrimmedLeft (32).removeFromTop (24), juce::Justification::bottomLeft);
    g.setColour (tc.withAlpha (.8f)); g.setFont (F (12)); g.drawText (sub, t.withTrimmedLeft (32).withTrimmedTop (25), juce::Justification::topLeft);
}

// ---------- Akkordname mit hochgestelltem Zusatz ----------
static void drawChordName (Graphics& g, const std::pair<std::string, std::string>& nm, Rectangle<float> r, float size, Colour c, Colour sup, bool led, juce::Justification j = juce::Justification::centredLeft)
{
    const juce::String a = U (nm.first.c_str()), b = U (nm.second.c_str());
    auto fa = led ? mono (size) : F (size, true); auto fb = led ? mono (size * .42f) : F (size * .48f, true);
    float wa = juce::GlyphArrangement::getStringWidth (fa, a), wb = b.isEmpty() ? 0 : juce::GlyphArrangement::getStringWidth (fb, b) + 2;
    const float scale = juce::jmin (1.0f, r.getWidth() / juce::jmax (1.0f, wa + wb));
    if (scale < 1) { fa = fa.withHeight (fa.getHeight() * scale); fb = fb.withHeight (fb.getHeight() * scale); wa *= scale; wb *= scale; }
    float x = j.testFlags (juce::Justification::horizontallyCentred) ? r.getCentreX() - (wa + wb) / 2 : r.getX();
    const float baseY = r.getCentreY() + fa.getAscent() * .36f;
    if (led) { g.setColour (c.withAlpha (.18f)); g.setFont (fa); for (int k = 0; k < 4; ++k) g.drawSingleLineText (a, (int) (x + (k % 2 ? 1.5f : -1.5f)), (int) (baseY + (k < 2 ? 1.5f : -1.5f))); }
    g.setColour (c); g.setFont (fa); g.drawSingleLineText (a, (int) x, (int) baseY);
    if (b.isNotEmpty()) { g.setColour (sup); g.setFont (fb); g.drawSingleLineText (b, (int) (x + wa + 2), (int) (baseY - fa.getAscent() * .45f)); }
}

// ---------- Display ----------
void Display::paint (Graphics& g)
{
    auto* l = L (this); const bool m = l->pal.min; auto r = getLocalBounds().toFloat();
    if (m)
    {
        g.setColour (Colour (0x22503c14)); g.fillRoundedRectangle (r.translated (0, 4), 20);
        g.setColour (Colour (0xfff9f5ec)); g.fillRoundedRectangle (r, 20);
    }
    else
    {
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (r, 6);
        g.setGradientFill (juce::ColourGradient (Colour (0xff2a0905), r.getCentreX(), r.getHeight() * .3f, Colour (0xff0b0202), 0, r.getBottom(), true));
        g.fillRoundedRectangle (r.reduced (4), 4);
        g.setColour (juce::Colours::black.withAlpha (.18f)); for (float y = r.getY() + 4; y < r.getBottom() - 4; y += 3) g.drawHorizontalLine ((int) y, r.getX() + 4, r.getRight() - 4);
    }
    auto in = r.reduced (20, 16);
    const Chord& ch = info.chord; const bool ok = info.valid && ch.valid;
    // Stufe rechts oben
    auto rr = in.removeFromRight (84).removeFromTop (60);
    const juce::String rom = ok ? U (roman (H, ch).c_str()) : "";
    juce::String fw = ok ? U (fnWord (H, ch).c_str()) : ""; if (ok && fw.isEmpty()) fw = H.type == 1 ? "parallel" : "Stufe";
    if (m)
    {
        if (ok) { g.setColour (Colour (0xff1b1b1b)); g.fillRoundedRectangle (rr, 14); g.setColour (Colour (0xfff4eee2)); g.setFont (F (21, true)); g.drawText (rom, rr.withTrimmedBottom (20), juce::Justification::centredBottom);
            g.setColour (fw == U ("Zuhause") ? Colour (0xff8fc2ff) : fw == "Spannung" ? Colour (0xffff8a7a) : fw == U ("Würze") ? Colour (0xfff4c05a) : Colour (0xff9b978f));
            g.setFont (F (11.5f, true)); g.drawText (fw, rr.withTrimmedTop (36), juce::Justification::centredTop); }
    }
    else if (ok)
    {
        g.setColour (Colour (0xffffb12e)); g.setFont (mono (26)); g.drawText (rom, rr.removeFromTop (34), juce::Justification::centredRight);
        g.setColour (Colour (0xffc98a2a)); g.setFont (l->uiFont (12)); g.drawText (hm::upper (fw), rr, juce::Justification::centredRight);
    }
    // Name
    auto nameR = in.removeFromTop (70);
    if (ok) drawChordName (g, chordNameParts (H, ch), nameR, m ? 62.0f : 58.0f, m ? Colour (0xff1b1b1b) : l->pal.led, m ? Colour (0xff8c8576) : Colour (0xffd04a3a), ! m);
    else { g.setColour (m ? Colour (0xffc9c0ab) : Colour (0xff4a1410)); g.setFont (m ? F (40, true) : mono (40)); g.drawText ("---", nameR, juce::Justification::centredLeft); }
    // Töne als Chips
    auto row = getLocalBounds().toFloat().reduced (20, 0).removeFromBottom (48).withTrimmedBottom (14);
    if (m) { g.setColour (Colour (0xffebe3d2)); g.drawHorizontalLine ((int) row.getY() - 8, row.getX(), row.getRight()); }
    float x = row.getX();
    auto label = [&] (const juce::String& s) { g.setColour (m ? Colour (0xff8c8576) : Colour (0xffb05248)); g.setFont (m ? F (12) : l->uiFont (12)); g.drawText (m ? s : hm::upper (s), (int) x, (int) row.getY(), 44, (int) row.getHeight(), juce::Justification::centredLeft); x += 40; };
    auto chip = [&] (const juce::String& s, bool bass) {
        const float w = juce::GlyphArrangement::getStringWidth (F (13, true), s) + 18; if (x + w > row.getRight()) return;
        auto c = Rectangle<float> (x, row.getY() + 2, w, row.getHeight() - 4);
        if (m) { g.setColour (bass ? Colour (0xfff8e2b8) : Colour (0xffefe8d8)); g.fillRoundedRectangle (c, c.getHeight() / 2); g.setColour (bass ? Colour (0xff7a4a06) : Colour (0xff2a2620)); g.setFont (F (13, true)); }
        else { const Colour cc = bass ? Colour (0xffffb12e) : Colour (0xffff6a55); g.setColour (cc.withAlpha (.45f)); g.drawRoundedRectangle (c, 3, 1); g.setColour (cc); g.setFont (mono (13)); }
        g.drawText (s, c, juce::Justification::centred); x += w + 5; };
    if (ok)
    {
        label (U ("Töne")); for (int i = 0; i < info.v.n; ++i) chip (U (noteName (H, info.v.p[(size_t) i]).c_str()), false);
        if (info.bass >= 0) { x += 6; label ("Bass"); chip (U (noteName (H, info.bass).c_str()), true); }
    }
    else { g.setColour (m ? Colour (0xff8c8576) : Colour (0xffb05248)); g.setFont (F (13)); g.drawText (U ("Bereit: Pad drücken oder Taste spielen."), row, juce::Justification::centredLeft); }
}

// ---------- Pads ----------
static const int WH[7] = { 0, 2, 4, 5, 7, 9, 11 };
Rectangle<float> Pads::padRect (int pc) const
{
    const float W = (float) getWidth(), H1 = getHeight() * .46f, gap = 10, cw = (W + gap) / 14.0f;
    int w = -1; for (int i = 0; i < 7; ++i) if (WH[i] == pc) w = i;
    if (w >= 0) return { w * 2 * cw, H1 + gap, cw * 2 - gap, (float) getHeight() - H1 - gap };
    int j = 0; for (int i = 0; i < 7; ++i) if (WH[i] == pc - 1) j = i;
    return { (j * 2 + 1) * cw, 0, cw * 2 - gap, H1 };
}
void Pads::paint (Graphics& g)
{
    auto* l = L (this); const bool m = l->pal.min;
    static const char* keyL[] = { "A","W","S","E","D","F","T","G","Z","H","U","J" };
    for (int pc = 0; pc < 12; ++pc)
    {
        auto r = padRect (pc); const bool black = r.getY() < 1;
        const Chord ch = buildChord (H, pc); const bool on = (mask >> pc) & 1;
        const juce::String fw = U (fnWord (H, ch).c_str());
        const bool home = fw == U ("Zuhause");
        Colour bg, fg, dim;
        if (m)
        {
            bg = black ? Colour (0xff2a2a2b) : (home ? Colour (0xffeef4fa) : Colour (0xfff8f4ea)); fg = black ? Colour (0xffefe7d6) : Colour (0xff1b1b1b); dim = black ? Colour (0xffa29b8c) : Colour (0xff8c8576);
            if (on) { bg = Colour (0xff1b1b1b); fg = Colour (0xffefe7d6); dim = Colour (0xffff9a6a); }
            g.setColour (Colour (0x1e503c14)); g.fillRoundedRectangle (r.translated (0, 5), 16);
            g.setColour (bg); g.fillRoundedRectangle (r, 16);
            if (on) { g.setColour (l->pal.lamp); g.drawRoundedRectangle (r.expanded (1), 17, 2); }
            else if (home) { g.setColour (Colour (0xff2f6fa0)); g.drawRoundedRectangle (r.reduced (1), 15, 2); }
        }
        else
        {
            auto rr = on ? r.translated (0, 4) : r;
            g.setColour (juce::Colours::black); g.fillRoundedRectangle (rr.translated (0, on ? 1.0f : 5.0f), 4);
            if (on) g.setGradientFill (juce::ColourGradient (Colour (0xffffb27c), 0, rr.getY(), l->pal.lamp, 0, rr.getBottom(), false));
            else if (black) g.setGradientFill (juce::ColourGradient (Colour (0xff383838), 0, rr.getY(), Colour (0xff151515), 0, rr.getBottom(), false));
            else g.setGradientFill (juce::ColourGradient (Colour (0xfffbfcfc), 0, rr.getY(), Colour (0xffc8d0d4), 0, rr.getBottom(), false));
            g.fillRoundedRectangle (rr, 4);
            g.setColour (juce::Colours::black); g.drawRoundedRectangle (rr, 4, 1);
            if (home && ! on) { g.setColour (Colour (0xff5888ab)); g.drawRoundedRectangle (rr.reduced (2), 3, 3); }
            if (on) { g.setColour (l->pal.lamp.withAlpha (.4f)); g.drawRoundedRectangle (rr.expanded (2), 6, 3); }
            fg = on ? Colour (0xff2a1206) : black ? Colour (0xffefe9dc) : Colour (0xff1d1d1d); dim = on ? Colour (0xff5a2408) : black ? Colour (0xff9a948a) : Colour (0xff6b6b6b);
            r = rr;
        }
        if (learn && learnSel == pc) { const float dash[] = { 5, 4 }; g.setColour (l->pal.zone[4].withAlpha (1.0f).interpolatedWith (Colour (0xffffb547), .7f));
            juce::Path p; p.addRoundedRectangle (r.expanded (4), 8); juce::PathStrokeType (2).createDashedStroke (p, p, dash, 2); g.fillPath (p); }
        auto in = r.reduced (10, 8);
        g.setColour (dim); g.setFont (F (12, true)); g.drawText (U (pcName (H, pc).c_str()), in.removeFromTop (16), juce::Justification::topLeft);
        g.drawText (keyL[pc], Rectangle<float> (r.getRight() - 30, r.getY() + 7, 20, 16), juce::Justification::centred);
        auto bottom = in.removeFromBottom (18);
        if (ch.valid) drawChordName (g, chordNameParts (H, ch), in, black ? 19.0f : 21.0f, fg, dim, false);
        else { g.setColour (dim); g.setFont (F (20, true)); g.drawText (U ("—"), in, juce::Justification::centredLeft); }
        g.setFont (F (12)); g.setColour (dim);
        const juce::String rom = ch.valid ? U (roman (H, ch).c_str()) : U ("stumm");
        g.drawText (rom, bottom, juce::Justification::centredLeft);
        if (fw.isNotEmpty() && r.getWidth() > 70)
        {
            const float rw = juce::GlyphArrangement::getStringWidth (F (12), rom) + 6, pw = juce::GlyphArrangement::getStringWidth (F (11, true), fw) + 14;
            auto pill = Rectangle<float> (bottom.getX() + rw, bottom.getY() + 1, pw, bottom.getHeight() - 2);
            Colour pc2 = fw == U ("Zuhause") ? Colour (0xff2f6fa0) : fw == "Spannung" ? Colour (0xffc0392b) : fw == U ("Würze") ? Colour (0xffa86f0c) : Colour (0xffd08a1a);
            if (black && ! on) pc2 = fw == U ("Würze") ? Colour (0xfff4c05a) : fw == "Spannung" ? Colour (0xffff8a7a) : Colour (0xff8fc2e6);
            if (on) pc2 = Colour (0xff5a2408);
            if (home && ! on) { g.setColour (pc2); g.fillRoundedRectangle (pill, pill.getHeight() / 2); g.setColour (juce::Colours::white); }
            else { g.setColour (pc2.withAlpha (.15f)); g.fillRoundedRectangle (pill, pill.getHeight() / 2); g.setColour (pc2); }
            g.setFont (F (11, true)); g.drawText (fw, pill, juce::Justification::centred);
        }
        if (ch.custom) { auto e = Rectangle<float> (r.getCentreX() - 18, r.getY() + 6, 36, 14); g.setColour (l->pal.lamp); g.fillRoundedRectangle (e, 4); g.setColour (Colour (0xff111111)); g.setFont (F (10, true)); g.drawText ("eigen", e, juce::Justification::centred); }
    }
}
void Pads::mouseDown (const juce::MouseEvent& e)
{
    const int pc = hit (e.position); if (pc < 0) return;
    if (e.mods.isAltDown()) { if (onClearCustom) onClearCustom (pc); return; }
    if (learn) { if (onLearnPick) onLearnPick (pc); return; }
    pressed = pc; proc.pushCmd ({ HarmonautProcessor::cPadOn, pc, 92 });
}
void Pads::mouseUp (const juce::MouseEvent&)
{
    if (pressed >= 0) proc.pushCmd ({ HarmonautProcessor::cPadOff, pressed, 0 });
    pressed = -1;
}

// ---------- Sequencer-Schritte ----------
Rectangle<float> Steps::cell (int i) const
{
    const int perRow = 16, rows = pat.len > 16 ? 2 : 1; const float gap = 5;
    const float cw = (getWidth() + gap) / perRow, ch = (getHeight() + gap) / rows;
    return { (i % perRow) * cw, (i / perRow) * ch, cw - gap, ch - gap };
}
int Steps::hit (juce::Point<int> p) const { for (int i = 0; i < pat.len; ++i) if (cell (i).contains (p.toFloat())) return i; return -1; }
void Steps::paint (Graphics& g)
{
    auto* l = L (this); const bool m = l->pal.min;
    for (int i = 0; i < pat.len; ++i)
    {
        auto r = cell (i); const auto& st = pat.s[(size_t) i];
        const bool chord = st.type == stChord, tie = st.type == stTie;
        if (m)
        {
            g.setColour (chord ? Colour (0xffefe7d6) : (i % 4 == 0 ? Colour (0xff2c2c2f) : Colour (0xff232325))); g.fillRoundedRectangle (r, 9);
        }
        else
        {
            g.setColour (juce::Colours::black); g.fillRoundedRectangle (r.translated (0, 3), 3);
            if (chord) g.setGradientFill (juce::ColourGradient (Colour (0xfff4f6f7), 0, r.getY(), Colour (0xffcfd6da), 0, r.getBottom(), false));
            else g.setGradientFill (juce::ColourGradient (i % 4 == 0 ? Colour (0xff3a3a3a) : Colour (0xff2e2e2e), 0, r.getY(), Colour (0xff1c1c1c), 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, 3); g.setColour (juce::Colours::black); g.drawRoundedRectangle (r, 3, 1);
        }
        // Lauflicht-LED
        const bool ph = i == cur; auto led = Rectangle<float> (r.getRight() - 11, r.getY() + 4, 7, 7);
        g.setColour (ph ? (m ? l->pal.zone[5] : l->pal.led) : (m ? Colour (0xff3a3a3d) : Colour (0xff3a0c08))); g.fillEllipse (led);
        if (ph) { g.setColour ((m ? l->pal.zone[5] : l->pal.led).withAlpha (.35f)); g.fillEllipse (led.expanded (3)); }
        g.setColour (chord ? Colour (0xff6b6b6b) : Colour (0xff8d877b)); g.setFont (F (10));
        g.drawText (i % 4 == 0 ? juce::String (i / 4 + 1) : juce::String (U ("·")), r.reduced (5, 3).removeFromTop (12), juce::Justification::topLeft);
        if (chord)
        {
            const Chord c = buildChord (H, st.r + H.key);
            const auto nm = chordNameParts (H, c);
            drawChordName (g, { nm.first, "" }, r.reduced (5, 0).withTrimmedTop (r.getHeight() * .4f), juce::jmin (15.0f, r.getHeight() * .42f), st.v >= 110 ? Colour (0xffc0392b) : Colour (0xff1d1d1d), Colour (0xff666666), false);
        }
        if (tie) { g.setColour (m ? l->pal.zone[5] : Colour (0xffe8eef0).withAlpha (.7f)); g.fillRoundedRectangle (r.getX() + 5, r.getCentreY() + 4, r.getWidth() - 10, 5, 2.5f); }
        if (i == sel) { const float dash[] = { 5, 3 }; juce::Path p; p.addRoundedRectangle (r.expanded (2.5f), 5); juce::PathStrokeType (2).createDashedStroke (p, p, dash, 2); g.setColour (m ? l->pal.zone[5] : l->pal.lamp); g.fillPath (p); }
    }
}
void Steps::mouseDown (const juce::MouseEvent& e) { const int i = hit (e.getPosition()); if (i >= 0 && onClick) onClick (i, e.mods.isAltDown()); }
void Steps::mouseDoubleClick (const juce::MouseEvent& e) { const int i = hit (e.getPosition()); if (i >= 0 && onClear) onClear (i); }

// ---------- Klaviatur ----------
static bool isWhite (int n) { const int p = n % 12; return p == 0 || p == 2 || p == 4 || p == 5 || p == 7 || p == 9 || p == 11; }
int Keys::noteAt (juce::Point<float> p) const
{
    int whites = 0; for (int n = lo; n <= hi; ++n) whites += isWhite (n);
    const float w = getWidth() / (float) whites; int wi = 0;
    if (p.y < getHeight() * .62f)
        for (int n = lo; n <= hi; ++n) { if (isWhite (n)) { ++wi; continue; } const float x = wi * w - w * .32f; if (p.x >= x && p.x < x + w * .64f) return n; }
    wi = 0; for (int n = lo; n <= hi; ++n) if (isWhite (n)) { if (p.x >= wi * w && p.x < (wi + 1) * w) return n; ++wi; }
    return -1;
}
void Keys::paint (Graphics& g)
{
    auto* l = L (this); const bool m = l->pal.min;
    auto has = [&] (int c, int n) { return (bits[(size_t) (c * 2 + (n >> 6))] >> (n & 63)) & 1ull; };
    int whites = 0; for (int n = lo; n <= hi; ++n) whites += isWhite (n);
    const float w = getWidth() / (float) whites, H = (float) getHeight();
    if (! m) { g.setColour (Colour (0xff7d1d14)); g.fillRect (0.0f, 0.0f, (float) getWidth(), 5.0f); }
    const float top = m ? 0.0f : 5.0f;
    auto litCol = [&] (int n, Colour def) { if (has (0, n)) return m ? Colour (0xffff7a45) : l->pal.lamp; if (has (1, n)) return Colour (0xffffb547); if (has (2, n)) return Colour (0xff5ab8ff); return def; };
    int wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (! isWhite (n)) continue;
        auto r = Rectangle<float> (wi * w, top, w, H - top); ++wi;
        const Colour c = litCol (n, m ? Colour (0xfff2eee5) : Colour (0xffeef2f4));
        g.setGradientFill (juce::ColourGradient (c.darker (.06f), 0, r.getY(), c, 0, r.getY() + 14, false)); g.fillRect (r);
        if (! m) { g.setColour (c.darker (.18f)); g.fillRect (r.removeFromBottom (7)); }
        g.setColour (m ? Colour (0xff141415) : Colour (0xff2b2b2b)); g.drawRect (Rectangle<float> (wi * w - w, top, w, H - top), 1.0f);
        if (split && n >= splitPt) { g.setColour (Colour (0xff5ab8ff)); g.fillRect ((wi - 1) * w + 1, H - 5, w - 2, 5.0f); }
        if (n % 12 == 0) { g.setColour (Colour (0xff6b7378)); g.setFont (F (10)); g.drawText ("C" + juce::String (n / 12 - 1), (int) ((wi - 1) * w), (int) H - 22, (int) w, 14, juce::Justification::centred); }
        if ((bits[6 + (n >> 6)] >> (n & 63)) & 1ull) { g.setColour (l->pal.led); g.fillRoundedRectangle ((wi - 1) * w + w * .2f, H - 34, w * .6f, 8, 4); }
    }
    wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (isWhite (n)) { ++wi; continue; }
        auto r = Rectangle<float> (wi * w - w * .32f, top, w * .64f, (H - top) * .62f);
        const Colour c = litCol (n, m ? Colour (0xff262628) : Colour (0xff1c1c1c));
        g.setColour (juce::Colours::black.withAlpha (.5f)); g.fillRect (r.translated (2, 3));
        g.setGradientFill (juce::ColourGradient (c.darker (.4f), r.getX(), 0, c.brighter (.15f), r.getCentreX(), 0, false)); g.fillRect (r);
        if (! m) { g.setColour (c.brighter (.25f)); g.fillRect (r.removeFromBottom (8)); }
        if ((bits[6 + (n >> 6)] >> (n & 63)) & 1ull) { g.setColour (l->pal.led); g.fillRoundedRectangle (wi * w - w * .2f, (H - top) * .62f - 16, w * .4f, 7, 3); }
    }
}
void Keys::mouseDown (const juce::MouseEvent& e) { held = noteAt (e.position); if (held >= 0) proc.pushCmd ({ HarmonautProcessor::cNoteOn, held, 96 }); }
void Keys::mouseDrag (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position); if (n == held) return;
    if (held >= 0) proc.pushCmd ({ HarmonautProcessor::cNoteOff, held, 0 });
    held = n; if (held >= 0) proc.pushCmd ({ HarmonautProcessor::cNoteOn, held, 96 });
}
void Keys::mouseUp (const juce::MouseEvent&) { if (held >= 0) proc.pushCmd ({ HarmonautProcessor::cNoteOff, held, 0 }); held = -1; }

// ---------- Holzleiste mit Plakette ----------
void WoodBar::paint (Graphics& g)
{
    auto* l = L (this); auto r = getLocalBounds().toFloat();
    if (l->pal.min)
    {
        g.setColour (Colour (0xff141415)); g.fillRect (r);
        drawMark (g, { r.getCentreX() - 92, r.getCentreY() - 13, 26, 26 }, Colour (0xff6d6a64), Colour (0xff141415), Colour (0xff8a5a3a));
        auto f = F (14, true); f.setExtraKerningFactor (.2f); g.setFont (f); g.setColour (Colour (0xff6d6a64));
        g.drawText ("HARMONAUT  H-1", r.withTrimmedLeft (r.getCentreX() - 58).withWidth (200), juce::Justification::centredLeft); return;
    }
    auto img = woodImage();
    g.drawImage (img, r, juce::RectanglePlacement::fillDestination);
    g.setGradientFill (juce::ColourGradient (Colour (0x24ffe6c8), 0, 0, Colour (0x73000000), 0, r.getBottom(), false)); g.fillRect (r);
    g.setColour (juce::Colours::black); g.drawRect (r, 2.0f);
    auto plate = Rectangle<float> (r.getCentreX() - 230, r.getY() + 9, 460, r.getHeight() - 18);
    g.setColour (Colour (0xff2a1208)); g.fillRoundedRectangle (plate.translated (0, 2), 4);
    juce::ColourGradient pg (Colour (0xfff1f2f3), 0, plate.getY(), Colour (0xffa7abaf), 0, plate.getBottom(), false); pg.addColour (.55, Colour (0xffc2c5c8));
    g.setGradientFill (pg); g.fillRoundedRectangle (plate, 4);
    g.setColour (juce::Colours::black.withAlpha (.04f)); for (float x = plate.getX(); x < plate.getRight(); x += 2) g.drawVerticalLine ((int) x, plate.getY() + 1, plate.getBottom() - 1);
    for (auto p : { plate.getTopLeft() + juce::Point<float> (9, 9), plate.getTopRight() + juce::Point<float> (-9, 9), plate.getBottomLeft() + juce::Point<float> (9, -9), plate.getBottomRight() + juce::Point<float> (-9, -9) }) drawScrew (g, p, 4);
    drawMark (g, { plate.getX() + 34, plate.getCentreY() - 21, 42, 42 }, Colour (0xff1d1d1d), Colour (0xffc9ccce), l->pal.lamp);
    auto f = F (28, true); f.setExtraKerningFactor (.22f);
    g.setFont (f); g.setColour (juce::Colours::white.withAlpha (.75f)); g.drawText ("HARMONAUT", plate.withTrimmedLeft (92).withTrimmedBottom (18).translated (0, 1), juce::Justification::centredLeft);
    g.setColour (Colour (0xff1b1b1b)); g.drawText ("HARMONAUT", plate.withTrimmedLeft (92).withTrimmedBottom (18), juce::Justification::centredLeft);
    auto f2 = F (11, true); f2.setExtraKerningFactor (.22f); g.setFont (f2); g.setColour (Colour (0xff3c3f42));
    g.drawText (U ("H-1 · POLYPHONER AKKORD-SYNTHESIZER"), plate.withTrimmedLeft (93).withTrimmedTop (plate.getHeight() - 22), juce::Justification::topLeft);
}

void Hint::paint (Graphics& g)
{
    auto* l = L (this); const bool m = l->pal.min; auto r = getLocalBounds().toFloat();
    g.setColour (m ? Colour (0x9effffff) : Colour (0xffefe6cf)); g.fillRoundedRectangle (r, m ? r.getHeight() / 2 : 3.0f);
    struct It { Colour c; const char* n; const char* t; };
    const It it[] = { { l->pal.min ? l->pal.zone[1] : Colour (0xffa98bff), "1", "Tonart wählen" }, { Colour (0xffeeeeee), "▶", "Pad drücken oder Taste spielen" },
                      { l->pal.min ? l->pal.zone[2] : Colour (0xff3ddc97), "2", "Klang formen" }, { Colour (0xffffb547), "4", "Bass & Melodie dazu" }, { Colour (0xffc8f169), "5", "Sequencer: Alles würfeln" } };
    float x = 10;
    for (auto& i : it)
    {
        g.setColour (i.c); g.fillEllipse (x, r.getCentreY() - 10, 20, 20);
        g.setColour (Colour (0xff111111)); g.setFont (F (12, true)); g.drawText (U (i.n), Rectangle<float> (x, r.getCentreY() - 10, 20, 20), juce::Justification::centred);
        g.setColour (Colour (0xff2a2418)); g.setFont (F (13.5f, true)); const juce::String t = U (i.t);
        g.drawText (t, Rectangle<float> (x + 26, 0, 300, r.getHeight()), juce::Justification::centredLeft);
        x += 26 + juce::GlyphArrangement::getStringWidth (F (13.5f, true), t) + 22;
    }
    g.setColour (Colour (0xff5a5040)); g.setFont (F (13)); g.drawText (U ("Ausblenden ✕"), r.withTrimmedRight (14), juce::Justification::centredRight);
}

// =====================================================================
HarmonautEditor::HarmonautEditor (HarmonautProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (main);
    auto& S = proc.apvts;
    for (auto* c : std::initializer_list<juce::Component*> { &header, &p1, &p2, &p3, &p4, &p6, &stage, &seqP, &scenesP, &wood, &keys }) main.addAndMakeVisible (c);
    stage.deck = true; scenesP.deck = false;

    auto pct = [] (int v) { return juce::String (v) + " %"; };
    // --- 1 Tonart
    sType = std::make_unique<Seg> (S, "type", juce::StringArray { "Tonart", "Parallel" });
    sType->setTip (U ("Tonart: jede Taste spielt den passenden Akkord der Tonleiter. Parallel: jede Taste spielt dieselbe Akkordform (House-Chords)."));
    sBlack = std::make_unique<Seg> (S, "black", juce::StringArray { U ("Würze"), "Einrasten", "Stumm" });
    sBlack->setTip (U ("Schwarze Tasten außerhalb der Tonleiter: Würze = Akkorde aus verwandten Tonarten, Einrasten = nächster passender Akkord, Stumm."));
    for (int i = 0; i < 12; ++i)
    {
        auto* b = keyBtns.add (new juce::TextButton (U (keyLabel (i))));
        const bool blk = i == 1 || i == 3 || i == 6 || i == 8 || i == 10;
        b->getProperties().set ("kind", blk ? "black" : "white"); b->getProperties().set ("fh", 15.0);
        b->setTooltip (U ("Grundton: verschiebt alles in eine andere Tonhöhe."));
        b->onClick = [this, i] { keyAtt->setValueAsCompleteGesture ((float) i); };
        main.addAndMakeVisible (b);
    }
    keyAtt = std::make_unique<juce::ParameterAttachment> (*S.getParameter ("key"), [this] (float v) { for (int k = 0; k < 12; ++k) keyBtns[k]->setToggleState (k == (int) std::lround (v), juce::dontSendNotification); }, nullptr);
    keyAtt->sendInitialUpdate();
    { int id = 1; for (auto& m : modes()) cMode.addItem (U (m.name), id++); }
    { for (int i = 0; i < 5; ++i) cShape.addItem (U (shapeName (i)), i + 1); }
    cMode.setTooltip (U ("Stimmung der Tonleiter: Dur fröhlich, Moll traurig, Dorisch soulig …"));
    cShape.setTooltip (U ("Akkordform für den Parallel-Modus."));
    aMode = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (S, "mode", cMode);
    aShape = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (S, "shape", cShape);
    // --- 2 Akkord-Klang
    kColor = std::make_unique<Knob> (S, "color", "Fülle", [] (int v) { static const char* t[] = { "Pur (3)", "Warm (7)", "Voll (9)", "Reich (11)", "Üppig (13)" }; return U (t[juce::jlimit (1, 5, v) - 1]); });
    kSpread = std::make_unique<Knob> (S, "spread", "Breite", [] (int v) { return juce::String (v < 25 ? "Eng" : v < 50 ? "Drop 2" : v < 75 ? "Drop 2+4" : "Weit"); });
    kReg = std::make_unique<Knob> (S, "reg", "Höhe", [this] (int v) { return "um " + U (noteName (proc.makeHarmony(), v).c_str()); });
    kVoices = std::make_unique<Knob> (S, "voices", "Stimmen", [] (int v) { return juce::String (v) + U (" Töne"); });
    kColor->setTip (U ("Fülle: von Dreiklängen bis zu reichen Jazz-Akkorden (7, 9, 11, 13)."));
    kSpread->setTip (U ("Breite: eng zusammen oder weit über die Tastatur verteilt."));
    kReg->setTip (U ("Höhe: um welchen Ton herum der Akkord liegt."));
    kVoices->setTip (U ("Stimmen: wie viele Töne gleichzeitig klingen. Unwichtige Töne fallen zuerst weg."));
    swVl = std::make_unique<Switch> (S, "vl", "Weiche Übergänge"); swVl->setTooltip (U ("Stimmführung: jeder Akkord wählt die Lage mit der kleinsten Bewegung."));
    swFollow = std::make_unique<Switch> (S, "follow", "Oktave folgt Taste");
    // --- 3 Spielweise
    kStrum = std::make_unique<Knob> (S, "strum", "Anschlag", [] (int v) { return v ? juce::String (v) + " ms" : U ("Gleichzeitig"); });
    kHuman = std::make_unique<Knob> (S, "human", "Lebendig", [pct] (int v) { return v ? pct (v) : juce::String ("Exakt"); });
    kStrum->setTip (U ("Anschlag (Strum): Töne setzen nacheinander ein wie bei einer Gitarre."));
    kHuman->setTip (U ("Lebendig (Humanize): kleine Abweichungen in Lautstärke und Timing."));
    sSdir = std::make_unique<Seg> (S, "sdir", juce::StringArray { U ("↑ Auf"), U ("↓ Ab"), U ("↕ Wechsel") });
    sPlay = std::make_unique<Seg> (S, "play", juce::StringArray { "Mono", "Poly" });
    sPlay->setTip (U ("Mono: ein neuer Akkord beendet den alten. Poly: Akkorde dürfen sich überlagern."));
    swHold = std::make_unique<Switch> (S, "hold", "Halten", "Klingt weiter bis zum nächsten Akkord");
    // --- 4 Bass & Melodie
    sBass = std::make_unique<Seg> (S, "bass", juce::StringArray { "Aus", "An", "Extra tief" }); sBass->setTip (U ("Bass spielt den Grundton mit (MIDI-Kanal 2)."));
    swSplit = std::make_unique<Switch> (S, "split", "Melodie rechts", "Rechte Hand kann nichts falsch spielen");
    swSplit->setTooltip (U ("Split: links Akkorde, rechts Melodie, die automatisch nur passende Töne trifft (MIDI-Kanal 3)."));
    for (int n = 48; n <= 72; ++n) cSplit.addItem ("Split ab " + U (noteName (proc.makeHarmony(), n).c_str()), n - 47);
    splitAtt = std::make_unique<juce::ParameterAttachment> (*S.getParameter ("splitPt"), [this] (float v) { cSplit.setSelectedId ((int) std::lround (v) - 47, juce::dontSendNotification); }, nullptr);
    splitAtt->sendInitialUpdate(); cSplit.onChange = [this] { splitAtt->setValueAsCompleteGesture ((float) (cSplit.getSelectedId() + 47)); };
    sSnap = std::make_unique<Seg> (S, "snap", juce::StringArray { "Akkord", "Skala" });
    // --- Klang
    for (int i = 0; i < numUserPresets(); ++i) cSound.addItem (U (presets()[(size_t) i].cat) + U (" · ") + U (presets()[(size_t) i].name), i + 1);
    cSound.addItem (U ("Nur MIDI (stumm)"), numUserPresets() + 1);
    lDesc.setFont (F (12.5f)); lDesc.setJustificationType (juce::Justification::topLeft); lDesc.setMinimumHorizontalScale (1.0f);
    auto applySound = [this] (int idx, bool userFx)
    {
        aSound->setValueAsCompleteGesture ((float) idx);
        if (userFx && idx < numUserPresets())
        {
            const auto& pr = presets()[(size_t) idx];
            setParam ("bright", pr.fxBright); setParam ("rel", pr.fxRel); setParam ("dly", pr.fxDly); setParam ("rev", pr.fxRev);
            proc.pushCmd ({ HarmonautProcessor::cAudition, 0, 96 });
        }
    };
    aSound = std::make_unique<juce::ParameterAttachment> (*S.getParameter ("sound"), [this] (float v) {
        const int i = (int) std::lround (v); cSound.setSelectedItemIndex (i, juce::dontSendNotification);
        lDesc.setText (i < numUserPresets() ? U (presets()[(size_t) i].desc) : U ("Interner Klang stumm, nur MIDI-Ausgang."), juce::dontSendNotification); }, nullptr);
    aSound->sendInitialUpdate();
    cSound.onChange = [this, applySound] { applySound (cSound.getSelectedItemIndex(), true); };
    bPrev.onClick = [this, applySound] { const int i = paramIndex ("sound"); applySound ((i <= 0 ? numUserPresets() : i) - 1, true); };
    bNext.onClick = [this, applySound] { const int i = paramIndex ("sound"); applySound ((i + 1) % numUserPresets(), true); };
    cSound.setTooltip (U ("Klang-Preset: Keys, House, Techno, Pads, Plucks. „Nur MIDI“ schaltet den internen Klang stumm."));
    kBright = std::make_unique<Knob> (S, "bright", "Helligkeit", pct);
    kRel = std::make_unique<Knob> (S, "rel", "Ausklang", [] (int v) { return juce::String (v < 25 ? "Kurz" : v < 70 ? "Mittel" : "Lang"); });
    kDly = std::make_unique<Knob> (S, "dly", "Echo", [pct] (int v) { return v ? pct (v) : juce::String ("Aus"); });
    kRev = std::make_unique<Knob> (S, "rev", "Raum", pct);
    kDly->setTip (U ("Echo: Ping-Pong-Delay im Tempo (punktierte Achtel)."));
    kVol = std::make_unique<Knob> (S, "vol", "Lautstärke", [] (int v) { return juce::String (v); });
    // --- Sequencer
    kBpm = std::make_unique<Knob> (S, "bpm", "Tempo", [] (int v) { return juce::String (v) + " BPM"; });
    kSwing = std::make_unique<Knob> (S, "swing", "Swing", [pct] (int v) { return v ? pct (v) : juce::String ("Gerade"); });
    kGate = std::make_unique<Knob> (S, "gate", "Notenlänge", [] (int v) { return juce::String (v < 35 ? "Kurz" : v < 75 ? "Mittel" : "Gebunden"); });
    kBpm->setTip (U ("Tempo. In der DAW folgt der Sequencer automatisch dem Host-Tempo und -Transport."));
    { int id = 1; for (auto& r : rhythms()) cRhy.addItem (U (r.name), id++); }
    aRhy = std::make_unique<juce::ParameterAttachment> (*S.getParameter ("rhy"), [this] (float v) { cRhy.setSelectedItemIndex ((int) std::lround (v), juce::dontSendNotification); }, nullptr);
    aRhy->sendInitialUpdate();
    cRhy.onChange = [this] { aRhy->setValueAsCompleteGesture ((float) cRhy.getSelectedItemIndex()); reroll (3); };
    cRhy.setTooltip (U ("Rhythmus: wie die Akkorde angeschlagen werden."));
    sHstyle = std::make_unique<Seg> (S, "hstyle", juce::StringArray { "Klassisch", U ("Würzig") });
    sHstyle->setTip (U ("Akkorde würfeln: Klassisch = nur Akkorde der Tonart, Würzig = auch besondere Farben."));
    sPer = std::make_unique<Seg> (S, "per", juce::StringArray { U ("¼"), U ("½"), "1 Takt", "2 Takte" });
    sPer->setTip (U ("Wie oft der Akkord wechselt.")); sPer->onUser = [this] (int) { reroll (3); };
    sArp = std::make_unique<Seg> (S, "arp", juce::StringArray { "Akkord", U ("Arp ↑"), U ("Arp ↓"), U ("Arp ↕"), "Arp ?" });
    sArp->setTip (U ("Spielart: ganzer Akkord oder Arpeggio im 16tel-Raster."));
    sPlen = std::make_unique<Seg> (S, "plen", juce::StringArray { "1 Takt", "2 Takte" });
    sPlen->onUser = [this] (int i) { pushUndo(); auto p = pat; p.len = i ? 32 : 16; setPat (p); };
    for (auto* b : { &bPlay, &bDice, &bDiceR, &bDiceC }) b->getProperties().set ("fh", 17.0);
    bPlay.getProperties().set ("kind", "go"); bDice.getProperties().set ("kind", "light");
    bDiceR.getProperties().set ("fh", 13.0); bDiceC.getProperties().set ("fh", 13.0);
    bPlay.setTooltip (U ("Start/Stopp des Sequencers.")); bDice.setTooltip (U ("Neue Akkordfolge und neuer Rhythmus, passend zur Tonart."));
    bPlay.onClick = [this] { proc.pushCmd ({ proc.seqRunning.load() ? HarmonautProcessor::cSeqStop : HarmonautProcessor::cSeqStart, 0, 0 }); };
    bDice.onClick = [this] { reroll (0); }; bDiceR.onClick = [this] { reroll (2); }; bDiceC.onClick = [this] { reroll (1); };
    bTie.onClick = [this] { if (steps.sel >= 0) setStep (steps.sel, { stTie, 0, 100 }); };
    bRest.onClick = [this] { if (steps.sel >= 0) setStep (steps.sel, { stRest, 0, 100 }); };
    bAcc.onClick = [this] { if (steps.sel < 0) return; auto s = pat.s[(size_t) steps.sel]; if (s.type != stChord) return; pushUndo(); auto p = pat; p.s[(size_t) steps.sel].v = s.v >= 110 ? 96 : 118; setPat (p); };
    bUndo.onClick = [this] { if (undo.empty()) return; auto p = undo.back(); undo.pop_back(); setPat (p); setParam ("plen", p.len > 16 ? 1.0f : 0.0f); };
    bClear.onClick = [this] { pushUndo(); Pattern p; p.len = pat.len; setPat (p); steps.sel = 0; };
    steps.onClick = [this] (int i, bool alt)
    {
        if (alt) { setStep (i, { stRest, 0, 100 }); return; }
        steps.sel = steps.sel == i ? -1 : i; steps.repaint();
        const auto& s = pat.s[(size_t) i]; if (steps.sel >= 0 && s.type == stChord) proc.pushCmd ({ HarmonautProcessor::cAudition, s.r, s.v });
    };
    steps.onClear = [this] (int i) { setStep (i, { stRest, 0, 100 }); };
    lHint.setFont (F (13)); lHint.setText (U ("Selbst bauen: Schritt antippen, dann Pad oder Taste drücken."), juce::dontSendNotification);
    // --- Szenen, Lernen, Kopf
    for (int i = 0; i < 4; ++i)
    {
        auto* b = sceneBtns.add (new juce::TextButton (juce::String::charToString ((juce::juce_wchar) ('A' + i))));
        b->getProperties().set ("fh", 17.0); b->getProperties().set ("kind", "free");
        b->setTooltip (U ("Szene: Klick lädt. Leere Szene oder Shift-Klick speichert die aktuellen Einstellungen."));
        b->onClick = [this, i] { auto c = proc.scenes.getChildWithProperty ("i", i); if (! c.isValid() || juce::ModifierKeys::currentModifiers.isShiftDown()) storeScene (i); else loadScene (i); };
        main.addAndMakeVisible (b);
    }
    bLearn.setTooltip (U ("Eigenen Akkord auf ein Pad legen: Pad wählen, Akkord spielen, loslassen."));
    bLearn.onClick = [this] { learn = ! learn; proc.learnPad = learn ? -2 : -1; pads.learn = learn; pads.learnSel = -1; bLearn.setToggleState (learn, juce::dontSendNotification);
                              lHint.setText (learn ? U ("Lernen: Pad antippen oder Taste drücken, dann den Akkord spielen und loslassen.") : U ("Selbst bauen: Schritt antippen, dann Pad oder Taste drücken."), juce::dontSendNotification); pads.repaint(); };
    pads.onLearnPick = [this] (int pc) { proc.learnPad = pc; pads.learnSel = pc; pads.repaint(); };
    pads.onClearCustom = [this] (int pc) { proc.clearCustom (pc); };
    bClearCustom.onClick = [this] { proc.clearCustom (-1); };
    bExport.onClick = [this] { exportSet(); }; bImport.onClick = [this] { importSet(); };
    bRec.getProperties().set ("kind", "rec");
    bRec.setTooltip (U ("Nimmt alles auf, was rausgeht, und speichert es als MIDI-Datei."));
    bRec.onClick = [this]
    {
        if (! proc.recOn.load()) { recSeq.clear(); int s1, n1, s2, n2; proc.recFifo.prepareToRead (proc.recFifo.getNumReady(), s1, n1, s2, n2); proc.recFifo.finishedRead (n1 + n2); proc.recOn = true; bRec.setToggleState (true, juce::dontSendNotification); }
        else { proc.recOn = false; bRec.setToggleState (false, juce::dontSendNotification); timerCallback(); finishRecording(); }
    };
    bPanic.onClick = [this] { proc.pushCmd ({ HarmonautProcessor::cPanic, 0, 0 }); };
    for (auto* b : { &bVint, &bMin, &bSimple, &bPro }) { b->getProperties().set ("kind", "seg"); b->getProperties().set ("fh", 13.0); }
    bVint.onClick = [this] { proc.uiState.setProperty ("skin", "vintage", nullptr); applySkin(); };
    bMin.onClick = [this] { proc.uiState.setProperty ("skin", "min", nullptr); applySkin(); };
    bSimple.onClick = [this] { proc.uiState.setProperty ("ui", "simple", nullptr); applyLevel(); };
    bPro.onClick = [this] { proc.uiState.setProperty ("ui", "pro", nullptr); applyLevel(); };
    hint.onClose = [this] { proc.uiState.setProperty ("intro", false, nullptr); layout(); };

    for (auto* c : std::initializer_list<juce::Component*> { sType.get(), sBlack.get(), &cMode, &cShape, kColor.get(), kSpread.get(), kReg.get(), kVoices.get(), swVl.get(), swFollow.get(),
            kStrum.get(), kHuman.get(), sSdir.get(), sPlay.get(), swHold.get(), sBass.get(), swSplit.get(), &cSplit, sSnap.get(), &cSound, &bPrev, &bNext, &lDesc,
            kBright.get(), kRel.get(), kDly.get(), kRev.get(), kVol.get(), &display, &pads, &hint, &bPlay, &bDice, kBpm.get(), kSwing.get(), kGate.get(), sPlen.get(), &cRhy, &bDiceR,
            sHstyle.get(), &bDiceC, sPer.get(), sArp.get(), &steps, &lHint, &bTie, &bRest, &bAcc, &bUndo, &bClear, &bLearn, &bClearCustom, &bExport, &bImport,
            &bRec, &bPanic, &bVint, &bMin, &bSimple, &bPro })
        main.addAndMakeVisible (c);

    pat = proc.getPattern(); steps.pat = pat;
    ensureScenes();
    applySkin(); applyLevel();
    setResizable (true, true);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) BW / BH);
    setResizeLimits (BW / 2, BH / 2, (int) (BW * 1.4), (int) (BH * 1.4));
    setSize ((int) (BW * .78), (int) (BH * .78));
    startTimerHz (30);
}

HarmonautEditor::~HarmonautEditor() { stopTimer(); setLookAndFeel (nullptr); }

void HarmonautEditor::paint (Graphics& g) { g.fillAll (lnf.pal.bg); }

void HarmonautEditor::resized()
{
    main.setBounds (0, 0, BW, BH);
    main.setTransform (juce::AffineTransform::scale ((float) getWidth() / BW));
}

void HarmonautEditor::applySkin()
{
    const bool m = proc.uiState["skin"].toString() == "min";
    lnf.setMinimal (m); const auto& P = lnf.pal;
    bVint.setToggleState (! m, juce::dontSendNotification); bMin.setToggleState (m, juce::dontSendNotification);
    auto col = [&] (Knob* k, int z) { k->setColours (P.min ? P.zone[z] : P.lamp, P.zoneText[z]); };
    col (kColor.get(), 2); col (kSpread.get(), 2); col (kReg.get(), 2); col (kVoices.get(), 2);
    col (kStrum.get(), 3); col (kHuman.get(), 3);
    col (kBright.get(), 6); col (kRel.get(), 6); col (kDly.get(), 6); col (kRev.get(), 6);
    for (auto* k : { kBpm.get(), kSwing.get(), kGate.get() }) k->setColours (P.min ? P.zone[5] : P.lamp, Colour (0xffe9e3d6));
    kVol->setColours (Colour (0xffefe7d6), Colour (0xffcfc9bd), true);
    auto sw = [&] (Switch* s, int z) { s->setColours (P.min ? P.zone[z] : P.lamp, P.zoneText[z]); };
    sw (swVl.get(), 2); sw (swFollow.get(), 2); sw (swHold.get(), 3); sw (swSplit.get(), 4);
    if (P.min) swSplit->setColours (Colour (0xff5ab8ff), Colour (0xff8fd0ff));
    for (auto* b : keyBtns) b->getProperties().set ("c", (juce::int64) (P.min ? P.zone[1] : P.lamp).getARGB());
    bDice.getProperties().set ("kind", P.min ? "outline" : "light"); bDice.getProperties().set ("c", (juce::int64) P.zone[5].getARGB());
    lDesc.setColour (juce::Label::textColourId, P.min ? P.dim : P.zoneText[6].withAlpha (.8f));
    lHint.setColour (juce::Label::textColourId, P.dim);
    for (auto* c : { &cMode, &cShape, &cSplit, &cSound, &cRhy }) c->getProperties().set ("bg", (juce::int64) (P.min ? Colour (0xff0f0f10) : Colour (0xff1e1e20)).getARGB());
    layout();
    sendLookAndFeelChange(); repaint(); main.repaint();
}

void HarmonautEditor::applyLevel()
{
    const bool pro = proc.uiState["ui"].toString() == "pro";
    bSimple.setToggleState (! pro, juce::dontSendNotification); bPro.setToggleState (pro, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { sBlack.get(), kVoices.get(), swFollow.get(), sSdir.get(), sPlay.get(), sSnap.get(), kSwing.get(), kGate.get(), sPlen.get(), &bClearCustom, &bExport, &bImport })
        c->setVisible (pro);
    layout();
}

void HarmonautEditor::layout()
{
    const bool m = lnf.pal.min, pro = proc.uiState["ui"].toString() == "pro";
    header.setBounds (0, 0, BW, 56);
    // Kopf rechts
    int x = BW - 16;
    auto right = [&] (juce::Component& c, int w, int h = 34) { x -= w; c.setBounds (x, 28 - h / 2, w, h); x -= 8; };
    right (bPro, 70); right (bSimple, 80); x -= 8; right (bMin, 84); right (bVint, 84); x -= 10;
    right (bPanic, 84); right (bRec, 120); right (*kVol, 120, 40);

    const int top = 66, ph = 330, gap = m ? 0 : 10, mx = m ? 0 : 14;
    const int pw = (BW - 2 * mx - 4 * gap) / 5;
    Panel* ps[5] = { &p1, &p2, &p3, &p4, &p6 };
    for (int i = 0; i < 5; ++i) ps[i]->setBounds (mx + i * (pw + gap), top, pw, ph);
    const int cTop = m ? 70 : 16, pad = 16;
    auto inner = [&] (Panel& p) { return Rectangle<int> (p.getX() + pad, p.getY() + cTop, p.getWidth() - 2 * pad, ph - cTop - Panel::titleH - 8); };
    // 1 Tonart
    { auto r = inner (p1); sType->setBounds (r.removeFromTop (34)); r.removeFromTop (12);
      const int kw = r.getWidth() / 6; for (int i = 0; i < 12; ++i) keyBtns[i]->setBounds (r.getX() + (i % 6) * kw, r.getY() + (i / 6) * 36, kw - 4, 32);
      r.removeFromTop (78); auto cb = r.removeFromTop (36); cMode.setBounds (cb); cShape.setBounds (cb);
      r.removeFromTop (10); if (pro) sBlack->setBounds (r.removeFromTop (34)); }
    // 2 Akkord-Klang
    { auto r = inner (p2); auto kr = r.removeFromTop (104); const int n = pro ? 4 : 3; const int kw = kr.getWidth() / n;
      Knob* ks[4] = { kColor.get(), kSpread.get(), kReg.get(), kVoices.get() };
      for (int i = 0; i < n; ++i) ks[i]->setBounds (kr.getX() + i * kw, kr.getY(), kw, kr.getHeight());
      r.removeFromTop (14); swVl->setBounds (r.removeFromTop (36)); r.removeFromTop (6); if (pro) swFollow->setBounds (r.removeFromTop (36)); }
    // 3 Spielweise
    { auto r = inner (p3); auto kr = r.removeFromTop (pro ? juce::jmin (104, r.getHeight() - 124) : 104); const int kw = kr.getWidth() / 2;
      kStrum->setBounds (kr.getX(), kr.getY(), kw, kr.getHeight()); kHuman->setBounds (kr.getX() + kw, kr.getY(), kw, kr.getHeight());
      r.removeFromTop (4); if (pro) { sSdir->setBounds (r.removeFromTop (30)); r.removeFromTop (4); sPlay->setBounds (r.removeFromTop (30)); r.removeFromTop (4); }
      swHold->setBounds (r.removeFromTop (42)); }
    // 4 Bass & Melodie
    { auto r = inner (p4); r.removeFromTop (20); sBass->setBounds (r.removeFromTop (34)); r.removeFromTop (16);
      swSplit->setBounds (r.removeFromTop (44)); r.removeFromTop (8); auto row = r.removeFromTop (34);
      if (pro) { cSplit.setBounds (row.removeFromLeft (row.getWidth() / 2 - 4)); row.removeFromLeft (8); sSnap->setBounds (row); } else cSplit.setBounds (row); }
    // Klang
    { auto r = inner (p6); r.removeFromTop (20); auto row = r.removeFromTop (36);
      bPrev.setBounds (row.removeFromLeft (32)); bNext.setBounds (row.removeFromRight (32)); cSound.setBounds (row.reduced (6, 0));
      lDesc.setBounds (r.removeFromTop (36)); r.removeFromTop (4);
      auto kr = r.removeFromTop (juce::jmin (r.getHeight(), 96)); const int kw = kr.getWidth() / 4; Knob* ks[4] = { kBright.get(), kRel.get(), kDly.get(), kRev.get() };
      for (int i = 0; i < 4; ++i) ks[i]->setBounds (kr.getX() + i * kw, kr.getY(), kw, kr.getHeight()); }

    // Spielfläche
    const int sy = top + ph + (m ? 0 : 10), sh = 236;
    stage.setBounds (mx, sy, BW - 2 * mx, sh);
    const bool intro = (bool) proc.uiState.getProperty ("intro", true);
    hint.setVisible (intro);
    int iy = sy + 14;
    if (intro) { hint.setBounds (mx + 16, iy, BW - 2 * mx - 32, 30); iy += 40; }
    const int dh = sy + sh - 16 - iy;
    display.setBounds (mx + 16, iy, 320, dh);
    pads.setBounds (mx + 352, iy, BW - 2 * mx - 368, dh);

    // Sequencer
    const int qy = sy + sh, qh = 220;
    seqP.setBounds (mx, qy, BW - 2 * mx, qh);
    { int xx = mx + 230; const int ry = qy + 12;
      bPlay.setBounds (xx, ry, 140, 46); xx += 152; bDice.setBounds (xx, ry, 190, 46); xx += 206;
      kBpm->setBounds (xx, ry - 6, 84, 66); xx += 90;
      if (pro) { kSwing->setBounds (xx, ry - 6, 84, 66); xx += 90; kGate->setBounds (xx, ry - 6, 84, 66); xx += 96; sPlen->setBounds (xx, ry + 7, 190, 34); }
      auto row = Rectangle<int> (mx + 18, qy + 82, BW - 2 * mx - 36, 34);
      const int w1 = row.getWidth() * 22 / 100, w2 = row.getWidth() * 24 / 100, w3 = row.getWidth() * 22 / 100;
      auto g1 = row.removeFromLeft (w1); bDiceR.setBounds (g1.removeFromRight (78)); g1.removeFromRight (6); cRhy.setBounds (g1); row.removeFromLeft (16);
      auto g2 = row.removeFromLeft (w2); bDiceC.setBounds (g2.removeFromRight (78)); g2.removeFromRight (6); sHstyle->setBounds (g2); row.removeFromLeft (16);
      sPer->setBounds (row.removeFromLeft (w3)); row.removeFromLeft (16); sArp->setBounds (row);
      steps.setBounds (mx + 18, qy + 126, BW - 2 * mx - 36, 50);
      auto er = Rectangle<int> (mx + 18, qy + 184, BW - 2 * mx - 36, 28);
      bClear.setBounds (er.removeFromRight (90)); er.removeFromRight (8); bUndo.setBounds (er.removeFromRight (96)); er.removeFromRight (20);
      bAcc.setBounds (er.removeFromRight (90)); er.removeFromRight (8); bRest.setBounds (er.removeFromRight (90)); er.removeFromRight (8); bTie.setBounds (er.removeFromRight (130)); er.removeFromRight (12);
      lHint.setBounds (er); }

    // Szenen
    const int fy = qy + qh, fh = 58;
    scenesP.setBounds (mx, fy, BW - 2 * mx, fh);
    { int xx = mx + 110; for (int i = 0; i < 4; ++i) { sceneBtns[i]->setBounds (xx, fy + 10, 48, 38); xx += 54; }
      int rx = BW - mx - 16;
      auto rb = [&] (juce::Component& c, int w) { rx -= w; c.setBounds (rx, fy + 12, w, 34); rx -= 8; };
      if (pro) { rb (bImport, 120); rb (bExport, 140); rb (bClearCustom, 130); }
      rb (bLearn, 210); }

    const int wy = fy + fh + (m ? 0 : 10);
    wood.setBounds (mx, wy, BW - 2 * mx, m ? 50 : 68);
    const int ky = wood.getBottom() + (m ? 0 : 10);
    keys.setBounds (mx + (m ? 16 : 0), ky, BW - 2 * mx - (m ? 32 : 0), BH - ky - 14);
    main.repaint();
}

// Zahlenhilfen für Szenen und Export
static const char* SCENE_IDS[] = { "key","mode","type","shape","black","color","voices","spread","reg","bpm","swing","gate","plen","rhy","per","arp","sound","bright","rel","dly","rev" };

void HarmonautEditor::storeScene (int i)
{
    auto old = proc.scenes.getChildWithProperty ("i", i); if (old.isValid()) proc.scenes.removeChild (old, nullptr);
    juce::ValueTree s ("S"); s.setProperty ("i", i, nullptr);
    for (auto* id : SCENE_IDS) s.setProperty (id, proc.apvts.getRawParameterValue (id)->load(), nullptr);
    s.setProperty ("pattern", patternToString (pat), nullptr);
    auto cu = proc.getCustom(); juce::String cs; for (int pc = 0; pc < 12; ++pc) { for (size_t k = 0; k < cu[(size_t) pc].size(); ++k) cs << (k ? "," : "") << cu[(size_t) pc][k]; cs << ";"; }
    s.setProperty ("custom", cs, nullptr);
    proc.scenes.appendChild (s, nullptr); curScene = i; refreshScenes();
}
void HarmonautEditor::loadScene (int i)
{
    auto s = proc.scenes.getChildWithProperty ("i", i); if (! s.isValid()) return;
    for (auto* id : SCENE_IDS) if (s.hasProperty (id)) setParam (id, (float) s[id]);
    if (s.hasProperty ("pattern")) setPat (patternFromString (s["pattern"].toString()));
    auto parts = juce::StringArray::fromTokens (s["custom"].toString(), ";", "");
    for (int pc = 0; pc < 12; ++pc) { std::vector<int> v; if (pc < parts.size()) for (auto& t : juce::StringArray::fromTokens (parts[pc], ",", "")) if (t.isNotEmpty()) v.push_back (t.getIntValue()); proc.setCustom (pc, v); }
    curScene = i; refreshScenes();
}
void HarmonautEditor::ensureScenes()
{
    if (proc.scenes.getNumChildren() > 0) { refreshScenes(); return; }
    storeScene (0);
    auto mk = [&] (int i, std::initializer_list<std::pair<const char*, float>> ov)
    {
        auto s = proc.scenes.getChildWithProperty ("i", 0).createCopy(); s.setProperty ("i", i, nullptr);
        for (auto& o : ov) s.setProperty (o.first, o.second, nullptr);
        proc.scenes.appendChild (s, nullptr);
    };
    mk (1, { { "key", 5 }, { "type", 1 }, { "shape", 0 }, { "color", 3 }, { "voices", 5 }, { "spread", 35 }, { "reg", 57 }, { "sound", 4 } });
    mk (2, { { "key", 2 }, { "mode", 2 }, { "color", 3 }, { "voices", 5 }, { "spread", 55 }, { "sound", 9 } });
    curScene = 0; refreshScenes();
}
void HarmonautEditor::refreshScenes()
{
    for (int i = 0; i < 4; ++i)
    {
        const bool full = proc.scenes.getChildWithProperty ("i", i).isValid();
        sceneBtns[i]->getProperties().set ("kind", full ? "white" : "free");
        sceneBtns[i]->setToggleState (i == curScene, juce::dontSendNotification);
        sceneBtns[i]->repaint();
    }
}

void HarmonautEditor::setStep (int i, Step s)
{
    pushUndo(); auto p = pat; p.s[(size_t) i] = s; fixTies (p); setPat (p);
    steps.sel = (i + 1) % p.len; curScene = -1; refreshScenes();
}

void HarmonautEditor::reroll (int kind)
{
    pushUndo();
    const Harmony H = proc.makeHarmony();
    const int L = paramIndex ("plen") ? 32 : 16; static const int PERS[] = { 4, 8, 16, 32 };
    const int per = PERS[juce::jlimit (0, 3, paramIndex ("per"))];
    const auto& R = rhythms();
    int rIdx = juce::jlimit (0, (int) R.size() - 1, paramIndex ("rhy"));
    if (kind == 0 || kind == 2) { int nr; do nr = (int) (rng() % R.size()); while (nr == rIdx && R.size() > 1); rIdx = nr; setParam ("rhy", (float) rIdx); }
    std::vector<int> prog;
    if (kind == 2 || kind == 3) prog = extractProg (pat, layPer, L);
    if (prog.empty()) prog = genProg (H, (L + per - 1) / per, paramIndex ("hstyle") == 1, rng);
    Pattern p; layoutPattern (p, prog, L, per, R[(size_t) rIdx]); layPer = per;
    setParam ("gate", (float) R[(size_t) rIdx].gate);
    setPat (p); steps.sel = -1; curScene = -1; refreshScenes();
    juce::String names; for (size_t k = 0; k < prog.size() && k < 8; ++k) names << (k ? U (" → ") : "") << U (chordName (H, buildChord (H, prog[k] + H.key)).c_str());
    lHint.setText (U (R[(size_t) rIdx].name) + U (" · ") + names, juce::dontSendNotification);
    if (kind != 3 && ! proc.seqRunning.load()) proc.pushCmd ({ HarmonautProcessor::cSeqStart, 0, 0 });
}

void HarmonautEditor::exportSet()
{
    chooser = std::make_unique<juce::FileChooser> (U ("Set exportieren"), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Harmonaut-Set.json"), "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult(); if (f == juce::File()) return;
        auto* o = new juce::DynamicObject(); o->setProperty ("harmonaut", 1);
        for (auto* id : SCENE_IDS) o->setProperty (id, proc.apvts.getRawParameterValue (id)->load());
        o->setProperty ("pattern", patternToString (pat));
        auto cu = proc.getCustom(); juce::Array<juce::var> ca; for (auto& c : cu) { juce::Array<juce::var> a; for (int x : c) a.add (x); ca.add (a); }
        o->setProperty ("custom", ca);
        f.replaceWithText (juce::JSON::toString (juce::var (o)));
    });
}
void HarmonautEditor::importSet()
{
    chooser = std::make_unique<juce::FileChooser> (U ("Set laden"), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult(); if (! f.existsAsFile()) return;
        auto v = juce::JSON::parse (f.loadFileAsString()); if (! v.isObject()) return;
        for (auto* id : SCENE_IDS) if (v.hasProperty (id)) setParam (id, (float) v[id]);
        if (v.hasProperty ("pattern")) setPat (patternFromString (v["pattern"].toString()));
        if (auto* ca = v["custom"].getArray()) for (int pc = 0; pc < 12 && pc < ca->size(); ++pc) { std::vector<int> iv; if (auto* a = (*ca)[pc].getArray()) for (auto& x : *a) iv.push_back ((int) x); proc.setCustom (pc, iv); }
    });
}
void HarmonautEditor::finishRecording()
{
    if (recSeq.getNumEvents() == 0) { lHint.setText (U ("Nichts aufgenommen."), juce::dontSendNotification); return; }
    const double t0 = recSeq.getStartTime(), bpm = proc.apvts.getRawParameterValue ("bpm")->load();
    juce::MidiMessageSequence out; out.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpm)), 0);
    for (auto* e : recSeq) { auto m = e->message; m.setTimeStamp ((m.getTimeStamp() - t0) * bpm / 60.0 * 960.0); out.addEvent (m); }
    out.updateMatchedPairs();
    auto mf = std::make_shared<juce::MidiFile>(); mf->setTicksPerQuarterNote (960); mf->addTrack (out);
    const auto name = "Harmonaut-" + juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M") + ".mid";
    chooser = std::make_unique<juce::FileChooser> (U ("MIDI speichern"), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (name), "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, mf] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult(); if (f == juce::File()) return;
        f.deleteFile(); juce::FileOutputStream os (f); if (os.openedOk()) { mf->writeTo (os); lHint.setText (U ("MIDI gespeichert: ") + f.getFileName(), juce::dontSendNotification); }
    });
}

void HarmonautEditor::timerCallback()
{
    const Harmony H = proc.makeHarmony();
    // Display
    DisplayInfo d;
    if (proc.display.read (d, dispSeq)) { display.info = d; display.repaint(); }
    if (display.H.key != H.key || display.H.mode != H.mode || display.H.type != H.type) { display.H = H; display.repaint(); } else display.H = H;
    // Pads
    const int pm = proc.padMask.load();
    bool hChanged = std::memcmp (&pads.H, &H, sizeof (Harmony)) != 0;
    if (pm != pads.mask || hChanged) { pads.mask = pm; pads.H = H; pads.repaint(); }
    // Schritte
    const int cur = proc.seqCur.load();
    if (cur != steps.cur || hChanged) { steps.cur = cur; steps.H = H; steps.repaint(); }
    // Klaviatur
    std::array<uint64_t, 8> b {}; for (int i = 0; i < 6; ++i) b[(size_t) i] = proc.lit[(size_t) i].load(); b[6] = proc.inputBits[0].load(); b[7] = proc.inputBits[1].load();
    const bool sp = proc.apvts.getRawParameterValue ("split")->load() > .5f; const int spt = (int) proc.apvts.getRawParameterValue ("splitPt")->load();
    if (b != keys.bits || sp != keys.split || spt != keys.splitPt) { keys.bits = b; keys.split = sp; keys.splitPt = spt; keys.repaint(); }
    { const bool par = H.type == 1, pro = proc.uiState["ui"].toString() == "pro";
      if (cMode.isVisible() == par || cShape.isVisible() != par) { cMode.setVisible (! par); cShape.setVisible (par); }
      if (sBlack->isVisible() != (pro && ! par)) sBlack->setVisible (pro && ! par); }
    // Start-Knopf
    const bool run = proc.seqRunning.load();
    if (bPlay.getToggleState() != run) { bPlay.setToggleState (run, juce::dontSendNotification); bPlay.setButtonText (run ? "Stopp" : "Start"); }
    const bool en = steps.sel >= 0; bTie.setEnabled (en); bRest.setEnabled (en); bAcc.setEnabled (en);
    // Akkord in gewählten Schritt eintragen
    const int tc = proc.trigCounter.load();
    if (tc != lastTrig) { lastTrig = tc; if (steps.sel >= 0 && ! learn) setStep (steps.sel, { stChord, (int8_t) pmod (proc.lastTrigPc.load() - H.key, 12), (uint8_t) juce::jlimit (60, 120, proc.lastTrigVel.load()) }); }
    // Lernen
    HarmonautProcessor::LearnResult lr;
    if (proc.learnResult.read (lr, learnSeq) && lr.pc >= 0 && lr.n > 0)
    {
        const int base = lr.notes[0], ro = pmod (base - lr.pc, 12); std::vector<int> iv;
        for (int i = 0; i < lr.n; ++i) iv.push_back (lr.notes[(size_t) i] - base + ro);
        proc.setCustom (lr.pc, iv); learn = false; proc.learnPad = -1; pads.learn = false; bLearn.setToggleState (false, juce::dontSendNotification);
        lHint.setText (U ("Gespeichert: Pad ") + U (pcName (H, lr.pc).c_str()) + U (" spielt jetzt ") + U (chordName (proc.makeHarmony(), buildChord (proc.makeHarmony(), lr.pc)).c_str()) + U (". Alt-Klick auf das Pad setzt es zurück."), juce::dontSendNotification);
        pads.repaint();
    }
    if (learn && proc.learnPad.load() >= 0 && pads.learnSel != proc.learnPad.load()) { pads.learnSel = proc.learnPad.load(); pads.repaint(); }
    // Aufnahme einsammeln
    if (proc.recOn.load() || proc.recFifo.getNumReady() > 0)
    {
        int s1, n1, s2, n2; proc.recFifo.prepareToRead (proc.recFifo.getNumReady(), s1, n1, s2, n2);
        auto take = [&] (int s, int n) { for (int i = 0; i < n; ++i) { const auto& e = proc.recBuf[(size_t) (s + i)]; juce::MidiMessage m (e.b[0], e.b[1], e.b[2], e.t); if (proc.recOn.load() || true) recSeq.addEvent (m); } };
        take (s1, n1); take (s2, n2); proc.recFifo.finishedRead (n1 + n2);
        if (proc.recOn.load()) bRec.setButtonText ("Aufnahme " + juce::String (recSeq.getNumEvents()));
        else bRec.setButtonText ("Aufnahme");
    }
    // Muster aus der DAW (Zustand geladen)
    if (! proc.recOn.load() && bRec.getButtonText() != "Aufnahme") bRec.setButtonText ("Aufnahme");
}
