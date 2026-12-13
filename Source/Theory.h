#pragma once
// Harmonaut – Harmonielehre: Tonleitern, Akkordaufbau, Namen, Stufen.
// Reine Logik ohne Allokationen auf dem Audio-Thread (feste Arrays).
#include <array>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace hm
{
inline int pmod (int a, int b) { return ((a % b) + b) % b; }

struct Mode { const char* id; const char* name; std::array<int, 7> iv; };
inline const std::array<Mode, 8>& modes()
{
    static const std::array<Mode, 8> m {{
        { "ion", "Dur · fröhlich",                 { 0, 2, 4, 5, 7, 9, 11 } },
        { "aeo", "Moll · traurig",                 { 0, 2, 3, 5, 7, 8, 10 } },
        { "dor", "Dorisch · soulig",               { 0, 2, 3, 5, 7, 9, 10 } },
        { "phr", "Phrygisch · dunkel",             { 0, 1, 3, 5, 7, 8, 10 } },
        { "lyd", "Lydisch · verträumt",            { 0, 2, 4, 6, 7, 9, 11 } },
        { "mix", "Mixolydisch · bluesig",          { 0, 2, 4, 5, 7, 9, 10 } },
        { "hm",  "Harmonisch Moll · orientalisch", { 0, 2, 3, 5, 7, 8, 11 } },
        { "mm",  "Melodisch Moll · jazzig",        { 0, 2, 3, 5, 7, 9, 11 } } }};
    return m;
}

// Akkordqualitäten als gestapelte Intervalle (max. 7 Töne)
struct Qual { int n; std::array<int, 7> iv; };
enum QualId { qMaj, qDom, qMin, qHdim, qDim, qSus, qQuart, qCount };
inline const Qual& qual (int id)
{
    static const std::array<Qual, qCount> q {{
        { 7, { 0, 4, 7, 11, 14, 18, 21 } }, // maj
        { 6, { 0, 4, 7, 10, 14, 21 } },     // dom
        { 7, { 0, 3, 7, 10, 14, 17, 21 } }, // min
        { 6, { 0, 3, 6, 10, 14, 17 } },     // halbvermindert
        { 5, { 0, 3, 6, 9, 14 } },          // vermindert
        { 6, { 0, 5, 7, 10, 14, 21 } },     // sus
        { 6, { 0, 5, 10, 15, 20, 26 } } }}; // Quarten
    return q[(size_t) id];
}
inline const char* shapeName (int i)
{
    static const char* n[] = { "Moll (Deep House)", "Dur", "Dominant", "Sus (Detroit)", "Quarten" };
    return n[i];
}
inline int shapeQual (int i) { static const int q[] = { qMin, qMaj, qDom, qSus, qQuart }; return q[i]; }
inline int borrowQual (int d) { static const int b[] = { qMaj, qMaj, qDom, qMaj, qDom, qMin, qHdim, qDom, qMaj, qDom, qDom, qDim }; return b[d]; }

struct Chord
{
    bool valid = false, custom = false, borrowed = false;
    int root = 0, n = 0;
    std::array<int, 8> iv {};
    bool has (int pcRel) const { for (int i = 0; i < n; ++i) if (pmod (iv[(size_t) i], 12) == pcRel) return true; return false; }
};

struct Harmony
{
    int key = 9, mode = 1, type = 0, shape = 0, black = 0, color = 2;
    int voices = 4, spread = 20, reg = 60; bool vl = true, follow = true;
    std::array<std::array<int, 8>, 12> custom {};
    std::array<int, 12> customN {};   // 0 = kein eigener Akkord
};

inline const std::array<int, 7>& scaleIv (const Harmony& h) { return modes()[(size_t) std::clamp (h.mode, 0, 7)].iv; }
inline bool inScale (const Harmony& h, int d) { for (int x : scaleIv (h)) if (x == d) return true; return false; }

inline Chord diatonic (const Harmony& h, int pc, int count)
{
    Chord c; const auto& sc = scaleIv (h);
    const int d = pmod (pc - h.key, 12);
    int i = -1; for (int k = 0; k < 7; ++k) if (sc[(size_t) k] == d) i = k;
    if (i < 0) return c;
    c.valid = true; c.root = pmod (pc, 12);
    for (int k = 0; k < count && k < 7; ++k)
    {
        const int x = i + 2 * k;
        const int s = sc[(size_t) (x % 7)] + 12 * (x / 7) - sc[(size_t) i];
        if (k == 4 && s == 13) continue;                           // b9 weglassen
        if (k == 5 && s == 17) { bool maj3 = false; for (int j = 0; j < c.n; ++j) if (c.iv[(size_t) j] == 4) maj3 = true; if (maj3) continue; }
        if (k == 6 && s == 20) continue;                           // b13 weglassen
        c.iv[(size_t) c.n++] = s;
    }
    return c;
}

inline Chord fromQual (int pc, int q, int count)
{
    Chord c; c.valid = true; c.root = pmod (pc, 12);
    const auto& Q = qual (q); c.n = std::min (std::max (3, count), Q.n);
    for (int i = 0; i < c.n; ++i) c.iv[(size_t) i] = Q.iv[(size_t) i];
    return c;
}

inline Chord buildChord (const Harmony& h, int pc)
{
    pc = pmod (pc, 12);
    const int count = 2 + h.color;
    if (h.customN[(size_t) pc] > 0)
    {
        Chord c; c.valid = c.custom = true; c.root = pc; c.n = h.customN[(size_t) pc];
        for (int i = 0; i < c.n; ++i) c.iv[(size_t) i] = h.custom[(size_t) pc][(size_t) i];
        return c;
    }
    if (h.type == 1) return fromQual (pc, shapeQual (std::clamp (h.shape, 0, 4)), count);
    const int d = pmod (pc - h.key, 12);
    if (inScale (h, d)) return diatonic (h, pc, count);
    if (h.black == 2) return {};
    if (h.black == 1)
    {
        for (int o : { -1, 1 }) { const int p = pmod (pc + o, 12); if (inScale (h, pmod (p - h.key, 12))) return diatonic (h, p, count); }
    }
    Chord c = fromQual (pc, borrowQual (d), count); c.borrowed = true; return c;
}

// ---------- Namen ----------
inline bool flatKey (const Harmony& h)
{
    const int k = h.key;
    if (k == 1 || k == 3 || k == 5 || k == 8 || k == 10) return true;
    return (h.mode == 1 || h.mode == 2 || h.mode == 3) && (k == 0 || k == 2 || k == 7);
}
inline std::string pcName (const Harmony& h, int pc)
{
    static const char* S[] = { "C","C♯","D","D♯","E","F","F♯","G","G♯","A","A♯","B" };
    static const char* F[] = { "C","D♭","D","E♭","E","F","G♭","G","A♭","A","B♭","B" };
    return (flatKey (h) ? F : S)[pmod (pc, 12)];
}
inline std::string rootName (const Harmony& h, int pc)
{
    static const char* F[] = { "C","D♭","D","E♭","E","F","G♭","G","A♭","A","B♭","B" };
    const int d = pmod (pc - h.key, 12);
    if (h.type == 0 && (d == 1 || d == 3 || d == 8 || d == 10)) return F[pmod (pc, 12)];
    return pcName (h, pc);
}
inline std::string noteName (const Harmony& h, int n) { return pcName (h, n) + std::to_string (n / 12 - 1); }
inline const char* keyLabel (int pc) { static const char* k[] = { "C","D♭","D","E♭","E","F","F♯","G","A♭","A","B♭","B" }; return k[pc]; }

// Gibt Grundname und Zusatz (Klammer) getrennt zurück, z.B. {"D♭maj13","(♯11)"}
inline std::pair<std::string, std::string> chordNameParts (const Harmony& h, const Chord& ch)
{
    if (! ch.valid) return { "—", "" };
    auto has = [&] (int x) { return ch.has (x); };
    const char third = has (4) ? 'M' : has (3) ? 'm' : 0;
    const char fifth = has (7) ? 'P' : has (6) ? 'd' : has (8) ? 'A' : 0;
    std::string sev = has (11) ? "M7" : has (10) ? "7" : "";
    std::string base;
    if (third == 'm' && fifth == 'd' && has (9) && sev.empty()) { base = "°7"; sev = "d7"; }
    else if (third == 'm' && fifth == 'd') base = sev == "7" ? "m7♭5" : sev == "M7" ? "m(maj7)♭5" : "°";
    else if (third == 'M' && fifth == 'A' && ! has (7)) base = sev == "M7" ? "maj7♯5" : sev == "7" ? "7♯5" : "+";
    else if (third == 'M') base = sev == "M7" ? "maj7" : sev == "7" ? "7" : "";
    else if (third == 'm') base = sev == "M7" ? "m(maj7)" : sev == "7" ? "m7" : "m";
    else base = has (5) ? (sev.empty() ? "sus4" : "7sus4") : has (2) ? "sus2" : "5";

    const bool has9 = has (2) && (third || has (5));
    const bool has11 = has (5) && third;
    const bool has13 = has (9) && ! sev.empty() && sev != "d7";
    std::string alt;
    auto add = [&] (const std::string& a) { alt += (alt.empty() ? "" : ","); alt += a; };
    if (has (1)) add ("♭9");
    if (has (3) && third == 'M') add ("♯9");
    if (has (6) && fifth == 'P') add ("♯11");
    if (has (8) && fifth == 'P') add ("♭13");

    int n = 0;
    const bool upg = ! sev.empty() && sev != "d7" && (base == "maj7" || base == "7" || base == "m7" || base == "m(maj7)" || base == "7sus4");
    if (upg)
    {
        if (has9) n = 9;
        if (n && has11 && third != 'M') n = 11;
        if (has13 && has9) n = 13;
        if (has13 && ! has9) add ("13");
    }
    if (n) { auto p = base.find ('7'); base.replace (p, 1, std::to_string (n)); if (n == 11 && has13) add ("13"); }
    else
    {
        std::string pre;
        if (has9) pre = sev.empty() ? "add9" : "9";
        if (has11 && third != 'M') { alt = alt.empty() ? "11" : alt + ",11"; }
        if (has13 && alt.find ("13") == std::string::npos) add ("13");
        if (! pre.empty())
        {
            if (base.empty() || base == "m") { if (alt.empty()) return { rootName (h, ch.root) + base + pre, "" }; alt = pre + "," + alt; }
            else alt = alt.empty() ? pre : pre + "," + alt;
        }
    }
    return { rootName (h, ch.root) + base, alt.empty() ? "" : "(" + alt + ")" };
}
inline std::string chordName (const Harmony& h, const Chord& c) { auto p = chordNameParts (h, c); return p.first + p.second; }

inline std::string roman (const Harmony& h, const Chord& ch)
{
    static const char* R[] = { "I","♭II","II","♭III","III","IV","♯IV","V","♭VI","VI","♭VII","VII" };
    std::string r = R[pmod (ch.root - h.key, 12)];
    const bool minor = ch.has (3) && ! ch.has (4), dim = minor && ch.has (6) && ! ch.has (7);
    if (minor) for (auto& c : r) if (c == 'I' || c == 'V') c = (char) (c + 32);
    if (dim) r += ch.has (10) ? "ø" : "°";
    if (ch.has (11)) r += "Δ"; else if (ch.has (10) && ! dim) r += "7"; else if (ch.has (9) && dim) r += "7";
    return r;
}

// Funktion für Anfänger: Zuhause / Spannung / Würze / eigen
inline std::string fnWord (const Harmony& h, const Chord& ch)
{
    if (! ch.valid) return "";
    if (ch.custom) return "eigen";
    if (h.type != 0) return "";
    if (ch.borrowed) return "Würze";
    const int d = pmod (ch.root - h.key, 12);
    if (d == 0) return "Zuhause";
    if (d == 7 && ch.has (4)) return "Spannung";
    if (d == 11 && ch.has (3) && ch.has (6)) return "Spannung";
    return "";
}
} // namespace hm
