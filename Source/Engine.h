#pragma once
// Harmonaut – Voicing (Stimmführung), Sequencer-Muster, Rhythmen, Zufall.
#include "Theory.h"
#include <random>
#include <vector>

namespace hm
{
struct Voicing { int n = 0; std::array<int, 8> p {}; };

inline int toneRank (int iv)
{
    const int m = pmod (iv, 12);
    if (iv == 0) return 0;
    if (iv < 12 && (m == 3 || m == 4)) return 10;
    if (iv < 12 && (m == 2 || m == 5)) return 15;
    if (iv < 12 && (m == 10 || m == 11)) return 20;
    if (iv < 12 && m == 9) return 22;
    if (iv < 12 && (m == 6 || m == 8)) return 25;
    if (iv >= 12 && iv <= 15) return 30;
    if (iv >= 20) return 40;
    if (iv >= 16) return 50;
    if (m == 7) return 60;
    return 70;
}

// Wählt die wichtigsten Töne (Quinte fällt zuerst weg), dupliziert bei Bedarf
inline Voicing selectTones (const Chord& ch, int voices)
{
    Voicing t;
    if (ch.custom) { t.n = ch.n; for (int i = 0; i < ch.n; ++i) t.p[(size_t) i] = ch.iv[(size_t) i]; std::sort (t.p.begin(), t.p.begin() + t.n); return t; }
    std::array<int, 8> pr {}; for (int i = 0; i < ch.n; ++i) pr[(size_t) i] = ch.iv[(size_t) i];
    std::stable_sort (pr.begin(), pr.begin() + ch.n, [] (int a, int b) { return toneRank (a) < toneRank (b); });
    for (int i = 0; i < ch.n && t.n < voices; ++i) t.p[(size_t) t.n++] = pr[(size_t) i];
    for (int o = 12; t.n < voices && o <= 36; o += 12)
        for (int i = 0; i < ch.n && t.n < voices; ++i) t.p[(size_t) t.n++] = pr[(size_t) i] + o;
    return t;
}

inline void spreadT (Voicing& a, int spread)
{
    const int n = a.n; const float sp = spread / 100.0f;
    std::sort (a.p.begin(), a.p.begin() + n);
    if (n >= 3 && sp >= .25f && sp < .75f) { a.p[(size_t) (n - 2)] -= 12; if (n >= 4 && sp >= .5f) a.p[(size_t) (n - 4)] -= 12; std::sort (a.p.begin(), a.p.begin() + n); }
    if (sp >= .75f)
    {
        for (int i = 1; i < n; i += 2) a.p[(size_t) i] += 12;
        std::sort (a.p.begin(), a.p.begin() + n);
        if (sp >= .9f && n >= 3) a.p[0] -= 12;
        std::sort (a.p.begin(), a.p.begin() + n);
    }
}

// Sucht die Umkehrung/Lage mit minimaler Stimmbewegung (bzw. nahe der Mitte)
inline Voicing voiceChord (const Chord& ch, const Harmony& h, int center, const Voicing* prev)
{
    const Voicing tones = selectTones (ch, h.voices);
    Voicing best; float bc = 1e9f;
    auto consider = [&] (Voicing base, int k)
    {
        float m0 = 0; for (int i = 0; i < base.n; ++i) m0 += (float) base.p[(size_t) i]; m0 /= (float) std::max (1, base.n);
        const int o0 = (int) std::lround ((center - m0) / 12.0f);
        for (int o = o0 - 1; o <= o0 + 1; ++o)
        {
            Voicing a = base; float mean = 0;
            for (int i = 0; i < a.n; ++i) { a.p[(size_t) i] += 12 * o; mean += (float) a.p[(size_t) i]; }
            mean /= (float) std::max (1, a.n);
            float cost;
            if (h.vl && prev && prev->n > 0 && ! ch.custom)
            {
                float mv = 0;
                for (int i = 0; i < a.n; ++i) { int d = 999; for (int j = 0; j < prev->n; ++j) d = std::min (d, std::abs (prev->p[(size_t) j] - a.p[(size_t) i])); mv += (float) d; }
                for (int j = 0; j < prev->n; ++j) { int d = 999; for (int i = 0; i < a.n; ++i) d = std::min (d, std::abs (prev->p[(size_t) j] - a.p[(size_t) i])); mv += (float) d; }
                cost = mv / 2 + std::abs (mean - (float) center) * .45f;
            }
            else cost = std::abs (mean - (float) center) + (float) k * 2.5f;
            for (int i = 0; i + 1 < a.n; ++i) { const int g = a.p[(size_t) i + 1] - a.p[(size_t) i]; if (a.p[(size_t) i] < 52 && g < (a.p[(size_t) i] < 45 ? 7 : 4)) cost += 6; }
            if (a.n && (a.p[0] < 24 || a.p[(size_t) a.n - 1] > 108)) cost += 100;
            if (cost < bc) { bc = cost; best = a; }
        }
    };
    if (ch.custom) { Voicing c = tones; for (int i = 0; i < c.n; ++i) c.p[(size_t) i] += ch.root; consider (c, 0); return best; }
    std::array<int, 8> pcs {}; for (int i = 0; i < tones.n; ++i) pcs[(size_t) i] = pmod (tones.p[(size_t) i], 12);
    std::sort (pcs.begin(), pcs.begin() + tones.n);
    for (int k = 0; k < tones.n; ++k)
    {
        Voicing seq; seq.n = tones.n;
        for (int j = 0; j < tones.n; ++j)
        {
            const int pc = pcs[(size_t) ((k + j) % tones.n)];
            int p = j ? seq.p[(size_t) j - 1] + 1 : pc;
            while (pmod (p, 12) != pc) ++p;
            seq.p[(size_t) j] = p;
        }
        spreadT (seq, h.spread);
        for (int i = 0; i < seq.n; ++i) seq.p[(size_t) i] += ch.root;
        consider (seq, k);
    }
    return best;
}

// ---------- Sequencer ----------
enum StepType : uint8_t { stRest = 0, stChord = 1, stTie = 2 };
struct Step { uint8_t type = stRest; int8_t r = 0; uint8_t v = 100; };
struct Pattern { int len = 16; std::array<Step, 32> s {}; };

struct Rhythm { const char* id; const char* name; int gate; std::array<int8_t, 16> hits; int n; };
inline const std::vector<Rhythm>& rhythms()
{
    auto eu = [] (int k, int n, int r) { Rhythm x {}; for (int i = 0; i < n; ++i) if (((i + r) * k) % n < k) x.hits[(size_t) x.n++] = (int8_t) i; return x; };
    static std::vector<Rhythm> R = [&] {
        std::vector<Rhythm> v;
        auto mk = [] (const char* id, const char* nm, int gate, std::initializer_list<int> h) { Rhythm x {}; x.id = id; x.name = nm; x.gate = gate; x.n = 0; for (int i : h) x.hits[(size_t) x.n++] = (int8_t) i; return x; };
        v.push_back (mk ("hold", "Liegend", 95, {}));        v.back().n = -1;
        v.push_back (mk ("quarter", "Viertel", 70, { 0, 4, 8, 12 }));
        v.push_back (mk ("eighth", "Achtel", 55, { 0, 2, 4, 6, 8, 10, 12, 14 }));
        v.push_back (mk ("offbeat", "Offbeat-House", 40, { 2, 6, 10, 14 }));
        v.push_back (mk ("stab", "House-Stab", 36, { 0, 3, 6, 10, 12 }));
        v.push_back (mk ("deep", "Deep-House-Shuffle", 42, { 0, 3, 7, 10, 14 }));
        v.push_back (mk ("garage", "2-Step Garage", 34, { 0, 3, 6, 8, 11, 14 }));
        v.push_back (mk ("dub", "Dub-Techno", 26, { 3, 10, 14 }));
        v.push_back (mk ("charleston", "Charleston", 45, { 0, 3, 8, 11 }));
        v.push_back (mk ("tresillo", "Tresillo", 40, { 0, 3, 6, 8, 11, 14 }));
        v.push_back (mk ("trance", "Trance-Gate 1/16", 45, { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 }));
        Rhythm e5 = eu (5, 16, 0); e5.id = "eu5"; e5.name = "Euklid 5/16"; e5.gate = 40; v.push_back (e5);
        Rhythm e7 = eu (7, 16, 2); e7.id = "eu7"; e7.name = "Euklid 7/16"; e7.gate = 38; v.push_back (e7);
        return v; }();
    return R;
}
inline bool rhythmHit (const Rhythm& r, int i) { for (int k = 0; k < r.n; ++k) if (r.hits[(size_t) k] == i) return true; return false; }

inline void fixTies (Pattern& P) { for (int i = 0; i < P.len; ++i) if (P.s[(size_t) i].type == stTie && (i == 0 || P.s[(size_t) i - 1].type == stRest)) P.s[(size_t) i].type = stRest; }

inline Pattern defaultPattern()
{
    Pattern P; P.len = 16; const int rr[] = { 0, 8, 3, 10 };
    for (int k = 0; k < 4; ++k) { P.s[(size_t) k * 4] = { stChord, (int8_t) rr[k], (uint8_t) (k == 0 ? 108 : 100) }; for (int j = 1; j < 4; ++j) P.s[(size_t) k * 4 + (size_t) j].type = stTie; }
    return P;
}

inline std::vector<int> extractProg (const Pattern& P, int per, int L)
{
    std::vector<int> out; int last = -100;
    for (int k = 0; k * per < P.len; ++k)
    {
        int r = -100;
        for (int i = k * per; i < std::min (P.len, (k + 1) * per); ++i) if (P.s[(size_t) i].type == stChord) { r = P.s[(size_t) i].r; break; }
        if (r == -100) r = last;
        out.push_back (r); last = r;
    }
    bool any = false; for (int x : out) if (x != -100) any = true;
    if (! any) return {};
    std::vector<int> res; const int n = (L + per - 1) / per;
    for (int k = 0; k < n; ++k) { int x = out[(size_t) k % out.size()]; res.push_back (x == -100 ? 0 : x); }
    return res;
}

inline std::vector<int> genProg (const Harmony& h, int n, bool spicy, std::mt19937& rng)
{
    static const int TR[7][7] = { {0,2,1,3,3,3,1},{1,0,0,1,4,1,1},{1,1,0,2,1,3,1},{3,2,1,0,3,1,1},{5,0,1,1,0,3,0},{1,3,1,3,2,0,1},{4,0,1,0,1,1,0} };
    std::uniform_real_distribution<float> U (0, 1);
    std::vector<int> degs { 0 }; int deg = 0;
    for (int k = 1; k < n; ++k)
    {
        float tot = 0; for (int j = 0; j < 7; ++j) if (j != deg) tot += (float) TR[deg][j];
        float t = U (rng) * tot; int pick = 0;
        for (int j = 0; j < 7; ++j) { if (j == deg) continue; t -= (float) TR[deg][j]; if (t <= 0) { pick = j; break; } }
        deg = pick; degs.push_back (deg);
    }
    if (n > 2 && degs.back() == 0) degs.back() = U (rng) < .6f ? 4 : 3;
    const auto& iv = scaleIv (h); std::vector<int> rel;
    for (size_t k = 0; k < degs.size(); ++k)
    {
        if (spicy && k > 0 && h.type == 0 && h.black == 0 && U (rng) < .3f)
        {
            std::vector<int> out; for (int x : { 1, 3, 8, 10 }) if (! inScale (h, x)) out.push_back (x);
            if (! out.empty()) { rel.push_back (out[(size_t) (U (rng) * (float) out.size()) % out.size()]); continue; }
        }
        rel.push_back (iv[(size_t) degs[k]]);
    }
    return rel;
}

inline void layoutPattern (Pattern& P, const std::vector<int>& prog, int L, int per, const Rhythm& R)
{
    Pattern Q; Q.len = L;
    for (int i = 0; i < L; ++i)
    {
        const int k = i / per; const int r = prog[(size_t) k % prog.size()];
        if (R.n < 0) { if (i % per == 0) Q.s[(size_t) i] = { stChord, (int8_t) r, (uint8_t) (i % 16 == 0 ? 112 : 100) }; else Q.s[(size_t) i].type = stTie; }
        else if (rhythmHit (R, i % 16)) Q.s[(size_t) i] = { stChord, (int8_t) r, (uint8_t) (i % 4 == 0 ? 114 : i % 2 == 0 ? 98 : 88) };
    }
    P = Q;
}
} // namespace hm
