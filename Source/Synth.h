#pragma once
// Harmonaut – interner Synthesizer: Preset-gesteuerte Stimmen (Subtraktiv, FM, Additiv),
// TPT-Tiefpass, Hüllkurven, Vibrato; dazu Ping-Pong-Echo, Hall und Limiter.
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>
#include <cstdlib>

namespace hm
{
enum OscType : uint8_t { oSine, oSaw, oSquare, oTri };
struct OscDef { OscType t; float detune; float gain; };
struct Preset
{
    const char* id; const char* cat; const char* name; const char* desc;
    int nOsc; std::array<OscDef, 7> osc;
    // Filter (q, base, env, decay, attack>0 = langsames Öffnen)
    bool flt; float q, fb, fe, fdec, fatt;
    // FM (ratio, index, decay, tine, ratio2, gain2)
    bool fm; float fr, fi, fdecay, tine, fr2, fg2;
    // Additiv: Teiltöne (Verhältnis, Pegel)
    int nAdd; std::array<std::pair<float, float>, 5> add; float click;
    float vib;
    float a, d, s, r, lvl;
    float fxBright, fxRel, fxDly, fxRev;
};

inline const std::vector<Preset>& presets()
{
    using O = OscDef;
    static const std::vector<Preset> P = {
        // id      cat      name                  desc
        { "keys",   "Keys",   "E-Piano",            "Weiches Tine-Piano, Neo-Soul und Deep House", 0, {}, false,0,0,0,0,0, true,1,2.2f,.35f,.05f,0,0, 0,{},0, 0, .004f,1.6f,.25f,.35f,.17f, 60,45,10,25 },
        { "hpiano", "Keys",   "House-Piano 90s",    "Heller FM-Flügel, klassische Piano-House-Akkorde", 0, {}, false,0,0,0,0,0, true,1,5,.16f,.1f,2,.25f, 0,{},0, 0, .002f,.9f,.1f,.3f,.15f, 75,35,15,30 },
        { "organ",  "Keys",   "House-Orgel",        "Perkussive Orgel mit Klick, 90er-Orgel-Stabs", 0, {}, false,0,0,0,0,0, false,0,0,0,0,0,0, 5,{{{1,1},{2,.6f},{3,.35f},{4,.25f},{6,.12f}}},.07f, 0, .002f,.45f,.2f,.12f,.075f, 55,25,8,20 },
        { "stab",   "House",  "House-Stab",         "Kurzer Sägezahn-Stab mit Filter-Zack", 3, {{ O{oSaw,-10,.5f},O{oSaw,10,.5f},O{oSquare,-1200,.18f} }}, true,5,380,5200,.09f,0, false,0,0,0,0,0,0, 0,{},0, 0, .002f,.18f,.35f,.22f,.11f, 65,30,18,25 },
        { "deep",   "House",  "Deep-House-Chord",   "Runder, warmer Akkord mit Sub-Oktave", 3, {{ O{oSaw,-7,.45f},O{oSquare,7,.3f},O{oSine,-1200,.35f} }}, true,2.5f,420,2200,.22f,0, false,0,0,0,0,0,0, 0,{},0, 0, .004f,.6f,.45f,.35f,.1f, 50,45,22,35 },
        { "garage", "House",  "Garage-Stab",        "Orgel trifft Säge, knackig für 2-Step", 1, {{ O{oSaw,0,.35f} }}, true,3,900,3000,.08f,0, false,0,0,0,0,0,0, 3,{{{1,1},{2,.5f},{3,.3f}}},.05f, 0, .001f,.22f,.15f,.15f,.08f, 70,25,15,20 },
        { "dub",    "Techno", "Dub-Techno-Chord",   "Gefilterter Stab, lebt vom Echo und Raum", 2, {{ O{oSaw,-12,.5f},O{oSaw,12,.5f} }}, true,7,240,1400,.12f,0, false,0,0,0,0,0,0, 0,{},0, 0, .002f,.25f,.12f,.3f,.12f, 35,40,65,55 },
        { "detroit","Techno", "Detroit-Strings",    "Streicher-Fläche, schwebend und nostalgisch", 3, {{ O{oSaw,-14,.35f},O{oSaw,0,.35f},O{oSaw,14,.35f} }}, true,.8f,700,1800,0,.5f, false,0,0,0,0,0,0, 0,{},0, 5, .35f,1,.85f,1.2f,.065f, 55,60,15,45 },
        { "minimal","Techno", "Minimal-Blip",       "Trockener, kurzer Sinus-Blip", 2, {{ O{oSine,0,.8f},O{oTri,1200,.15f} }}, false,0,0,0,0,0, false,0,0,0,0,0,0, 0,{},0, 0, .001f,.12f,0,.08f,.16f, 60,15,35,20 },
        { "pad",    "Pads",   "Warmes Pad",         "Breites Analog-Pad, sanfter Einsatz", 3, {{ O{oSaw,-8,.5f},O{oSaw,8,.5f},O{oSine,-1200,.35f} }}, true,.8f,300,2400,0,.6f, false,0,0,0,0,0,0, 0,{},0, 0, .35f,.8f,.8f,1.4f,.075f, 55,55,10,35 },
        { "apad",   "Pads",   "Analog-Pad langsam", "Filter öffnet sich langsam, sehr weich", 3, {{ O{oSaw,-9,.45f},O{oSaw,9,.45f},O{oSaw,-1200,.25f} }}, true,1.2f,250,1600,0,1.4f, false,0,0,0,0,0,0, 0,{},0, 0, .9f,1.5f,.9f,2.2f,.06f, 50,70,12,50 },
        { "gpad",   "Pads",   "Glas-Pad",           "Glockiger FM-Schimmer über weicher Fläche", 1, {{ O{oSine,0,.4f} }}, false,0,0,0,0,0, true,3.01f,1.2f,1.2f,0,0,0, 0,{},0, 0, .45f,2,.7f,2,.085f, 65,65,20,55 },
        { "dpad",   "Pads",   "Dunkles Pad",        "Tief gefiltert, für Ambient und Deep Techno", 3, {{ O{oTri,0,.5f},O{oSaw,-6,.35f},O{oSaw,6,.35f} }}, true,1.5f,160,600,0,1.6f, false,0,0,0,0,0,0, 0,{},0, 0, 1.1f,2,.9f,2.5f,.08f, 35,75,15,60 },
        { "strings","Pads",   "Streicher",          "Ensemble-Streicher mit Vibrato", 3, {{ O{oSaw,-8,.35f},O{oSaw,0,.35f},O{oSaw,8,.35f} }}, true,.7f,1400,800,0,.3f, false,0,0,0,0,0,0, 0,{},0, 5.5f, .25f,.8f,.85f,.9f,.065f, 55,50,8,40 },
        { "ssaw",   "Pads",   "Supersaw",           "Sieben verstimmte Sägezähne, Trance-Fläche", 7, {{ O{oSaw,-24,.16f},O{oSaw,-14,.16f},O{oSaw,-6,.16f},O{oSaw,0,.16f},O{oSaw,6,.16f},O{oSaw,14,.16f},O{oSaw,24,.16f} }}, true,.9f,1800,3000,.5f,0, false,0,0,0,0,0,0, 0,{},0, 0, .02f,.5f,.8f,.6f,.065f, 60,50,25,40 },
        { "pluck",  "Plucks", "Pluck",              "Gezupfter Synth, kurz und perkussiv", 2, {{ O{oSaw,-5,.5f},O{oSquare,5,.3f} }}, true,3,300,4200,.1f,0, false,0,0,0,0,0,0, 0,{},0, 0, .001f,.3f,0,.2f,.12f, 60,30,30,30 },
        { "bell",   "Plucks", "Glocke",             "FM-Glocke, klar und lang", 0, {}, false,0,0,0,0,0, true,3.5f,3,.8f,0,0,0, 0,{},0, 0, .001f,2.4f,0,.8f,.1f, 60,60,20,40 },
        { "marimba","Plucks", "Marimba",            "Holzig, kurz, sanft", 1, {{ O{oSine,0,.3f} }}, false,0,0,0,0,0, true,4,1.6f,.07f,0,0,0, 0,{},0, 0, .001f,.5f,0,.2f,.14f, 55,25,15,25 },
        // interne Stimmen für Bass (Kanal 2) und Melodie (Kanal 3)
        { "bass",   "",       "Bass",               "", 2, {{ O{oSine,0,.9f},O{oTri,0,.4f} }}, true,.7f,700,0,1,0, false,0,0,0,0,0,0, 0,{},0, 0, .006f,1.2f,.85f,.15f,.26f, 60,50,0,0 },
        { "lead",   "",       "Melodie",            "", 2, {{ O{oTri,0,.8f},O{oSaw,5,.22f} }}, true,.7f,1800,2500,9,0, false,0,0,0,0,0,0, 0,{},0, 0, .008f,1.5f,.6f,.3f,.13f, 60,50,0,0 },
    };
    return P;
}
inline int numUserPresets() { return (int) presets().size() - 2; }
inline int presetIndex (const char* id) { const auto& P = presets(); for (size_t i = 0; i < P.size(); ++i) if (std::strcmp (P[i].id, id) == 0) return (int) i; return 0; }

// Einfacher PolyBLEP-Oszillator
struct Osc
{
    double ph = 0;
    static inline float blep (double t, double dt)
    {
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }
    float tri = 0;
    inline float next (OscType ty, double inc)
    {
        float y = 0;
        switch (ty)
        {
            case oSine: y = (float) std::sin (ph * juce::MathConstants<double>::twoPi); break;
            case oSaw: y = (float) (2.0 * ph - 1.0) - blep (ph, inc); break;
            case oSquare:
            case oTri:
            {
                float sq = ph < .5 ? 1.0f : -1.0f;
                sq += blep (ph, inc); double t2 = ph + .5; if (t2 >= 1) t2 -= 1; sq -= blep (t2, inc);
                if (ty == oSquare) { y = sq; break; }
                tri = (float) (inc * 4.0) * sq + (1.0f - (float) inc * .5f) * tri; // leaky integrator
                y = tri; break;
            }
        }
        ph += inc; if (ph >= 1.0) ph -= 1.0;
        return y;
    }
};

struct Voice
{
    bool active = false, releasing = false;
    int id = -1, ch = 0, note = 60; float vel = 0;
    const Preset* p = nullptr;
    double sr = 44100, t = 0; uint64_t age = 0;
    float freq = 440, env = 0, peak = 0, relTc = .1f, panL = .7f, panR = .7f;
    std::array<Osc, 7> osc; std::array<Osc, 5> add; Osc car, mod, car2, tineO, clickO; double lfo = 0;
    float fi = 0, tineG = 0, clickG = 0; float fcut = 1000, fcutTarget = 1000;
    float ic1 = 0, ic2 = 0; float bm = 1;  // SVF-Zustand

    void start (const Preset& P, int vid, int chn, int n, float v, double sampleRate, float brightMul, float relMul, uint64_t a)
    {
        p = &P; id = vid; ch = chn; note = n; vel = v; sr = sampleRate; age = a;
        active = true; releasing = false; t = 0; env = 0; ic1 = ic2 = 0; bm = brightMul;
        freq = 440.0f * std::pow (2.0f, (n - 69) / 12.0f);
        for (auto& o : osc) o.ph = (double) (std::rand() % 1000) / 1000.0;
        for (auto& o : add) o.ph = 0;
        car.ph = mod.ph = car2.ph = tineO.ph = clickO.ph = 0; lfo = 0;
        peak = P.lvl * (.35f + .65f * std::pow (v, 1.1f));
        relTc = std::max (.005f, P.r * .25f * relMul / 4.0f);
        const float pan = juce::jlimit (-.55f, .55f, (n - 62) / 42.0f);
        panL = std::cos ((pan + 1) * juce::MathConstants<float>::pi / 4); panR = std::sin ((pan + 1) * juce::MathConstants<float>::pi / 4);
        fi = P.fi * (.4f + .6f * v); tineG = P.tine * v; clickG = P.click * v;
        if (P.flt) fcut = P.fatt > 0 ? P.fb : P.fb + P.fe * (.35f + .65f * v);
    }
    void release() { releasing = true; }
    void kill (float tc) { releasing = true; relTc = std::min (relTc, tc); }

    inline void render (float* L, float* R, int n)
    {
        const Preset& P = *p; const float dt = (float) (1.0 / sr);
        const float aTc = P.d / 3.0f; const float sus = peak * P.s;
        const float kEnvD = 1.0f - std::exp (-dt / std::max (.001f, aTc));
        const float kRel = 1.0f - std::exp (-dt / relTc);
        const float kFdec = P.fdec > 0 ? 1.0f - std::exp (-dt / P.fdec) : 0.0f;
        const float kFi = 1.0f - std::exp (-dt / std::max (.01f, P.fdecay));
        const float kTine = 1.0f - std::exp (-dt / .04f), kClick = 1.0f - std::exp (-dt / .008f);
        for (int i = 0; i < n; ++i)
        {
            // Hüllkurve
            if (releasing) { env -= env * kRel; if (env < 1e-5f) { active = false; return; } }
            else if (t < P.a) env = peak * (float) (t / P.a);
            else env += (sus - env) * kEnvD;
            // Tonhöhe + Vibrato
            float fmul = 1;
            if (P.vib > 0) { lfo += P.vib * dt; if (lfo >= 1) lfo -= 1; fmul = std::pow (2.0f, (float) std::sin (lfo * juce::MathConstants<double>::twoPi) * 7.0f / 1200.0f); }
            const double base = freq * fmul / sr;
            float y = 0;
            for (int k = 0; k < P.nOsc; ++k) { const auto& d = P.osc[(size_t) k]; y += d.gain * osc[(size_t) k].next (d.t, base * std::pow (2.0, d.detune / 1200.0)); }
            for (int k = 0; k < P.nAdd; ++k) y += P.add[(size_t) k].second * add[(size_t) k].next (oSine, base * P.add[(size_t) k].first);
            if (clickG > 1e-5f) { y += clickG * clickO.next (oSine, base * 8); clickG -= clickG * kClick; }
            if (P.fm)
            {
                const float m = mod.next (oSine, base * P.fr);
                const float beta = fi / std::max (.5f, P.fr);
                y += (float) std::sin ((car.ph + beta * m / juce::MathConstants<float>::twoPi) * juce::MathConstants<double>::twoPi);
                car.ph += base; if (car.ph >= 1) car.ph -= 1;
                fi += (P.fi * .12f - fi) * kFi;
                if (P.fr2 > 0) y += P.fg2 * car2.next (oSine, base * P.fr2);
                if (tineG > 1e-5f) { y += tineG * tineO.next (oSine, base * 7.01); tineG -= tineG * kTine; }
            }
            // Filter
            if (P.flt)
            {
                if (P.fatt > 0) { const float tgt = P.fb + P.fe * (.5f + .5f * vel); if (t < P.fatt) fcut = P.fb + (tgt - P.fb) * (float) (t / P.fatt); else fcut = tgt; }
                else fcut += (P.fb - fcut) * kFdec;
            }
            const float fc = P.flt ? juce::jlimit (40.0f, 18000.0f, fcut * bm) : juce::jlimit (300.0f, 18000.0f, 5000.0f * bm);
            if (P.flt || bm < 2.1f)
            {
                const float g = std::tan (juce::MathConstants<float>::pi * std::min (fc, (float) sr * .45f) / (float) sr);
                const float kq = 1.0f / (P.flt ? std::max (.5f, P.q) : .707f);
                const float a1 = 1.0f / (1.0f + g * (g + kq)), a2 = g * a1, a3 = g * a2;
                const float v3 = y - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; y = v2;
            }
            y *= env;
            L[i] += y * panL; R[i] += y * panR;
            t += dt;
        }
    }
};

class SynthEngine
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
        reverb.prepare (spec); reverb.reset();
        juce::dsp::Reverb::Parameters rp; rp.roomSize = .78f; rp.damping = .45f; rp.width = 1; rp.wetLevel = 1; rp.dryLevel = 0; reverb.setParameters (rp);
        comp.prepare (spec); comp.setThreshold (-12); comp.setRatio (8); comp.setAttack (3); comp.setRelease (180);
        dlyBuf.setSize (2, (int) (sampleRate * 2.2) + 8); dlyBuf.clear(); dw = 0;
        revBuf.setSize (2, maxBlock); dlyIn.setSize (1, maxBlock); tmp.setSize (2, maxBlock);
        hpRevL = hpRevR = hpD = lpD1 = lpD2 = 0;
        for (auto& v : voices) v.active = false;
    }
    void noteOn (int id, int ch, int note, float vel, const Preset& P, float brightMul, float relMul)
    {
        Voice* v = nullptr;
        for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (! v) { v = &voices[0]; for (auto& x : voices) if (x.age < v->age) v = &x; }
        v->start (P, id, ch, note, vel, sr, brightMul, relMul, ++ageCounter);
    }
    void noteOff (int id) { for (auto& v : voices) if (v.active && v.id == id && ! v.releasing) v.release(); }
    void allOff (float tc = .01f) { for (auto& v : voices) if (v.active) v.kill (tc); }
    void hardStopChannel (int ch) { for (auto& v : voices) if (v.active && v.ch == ch) v.kill (.012f); }

    void render (juce::AudioBuffer<float>& out, int start, int n)
    {
        float* L = out.getWritePointer (0, start); float* R = out.getNumChannels() > 1 ? out.getWritePointer (1, start) : L;
        for (auto& v : voices) if (v.active) v.render (L, R, n);
    }
    // FX + Pegel auf den ganzen Block
    void fx (juce::AudioBuffer<float>& out, int n, float rev, float dly, float bpm, float vol)
    {
        float* L = out.getWritePointer (0); float* R = out.getWritePointer (1);
        // Hall-Send (Hochpass 280 Hz)
        revBuf.setSize (2, n, false, false, true);
        const float aHp = std::exp (-2.0f * juce::MathConstants<float>::pi * 280.0f / (float) sr);
        float* rl = revBuf.getWritePointer (0); float* rr = revBuf.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            hpRevL = aHp * (hpRevL + L[i] - lastL); lastL = L[i]; rl[i] = hpRevL * rev * .9f;
            hpRevR = aHp * (hpRevR + R[i] - lastR); lastR = R[i]; rr[i] = hpRevR * rev * .9f;
        }
        // Ping-Pong-Echo (punktierte Achtel)
        const int dlen = dlyBuf.getNumSamples();
        const int dtime = juce::jlimit (1, dlen - 2, (int) (sr * 60.0 / std::max (40.0f, bpm) * .75));
        float* dL = dlyBuf.getWritePointer (0); float* dR = dlyBuf.getWritePointer (1);
        const float aHpD = std::exp (-2.0f * juce::MathConstants<float>::pi * 320.0f / (float) sr);
        const float aLp = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 3200.0f / (float) sr);
        juce::dsp::AudioBlock<float> rb (revBuf); juce::dsp::ProcessContextReplacing<float> rc (rb);
        reverb.process (rc);
        for (int i = 0; i < n; ++i)
        {
            const float in = (L[i] + R[i]) * .5f * dly * .7f;
            hpD = aHpD * (hpD + in - lastD); lastD = in;
            int rp = dw - dtime; if (rp < 0) rp += dlen;
            const float yl = dL[rp], yr = dR[rp];
            lpD1 += aLp * (yl - lpD1); lpD2 += aLp * (yr - lpD2);
            dL[dw] = hpD + lpD2 * .42f;       // links bekommt Eingang + Rückkopplung von rechts
            dR[dw] = lpD1 * .42f;             // rechts bekommt links
            if (++dw >= dlen) dw = 0;
            L[i] += rl[i] + yl * .9f + yr * .1f;
            R[i] += rr[i] + yr * .9f + yl * .1f;
        }
        juce::dsp::AudioBlock<float> ob (out); auto sub = ob.getSubBlock (0, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> oc (sub); comp.process (oc);
        const float g = vol * vol * 1.6f;
        for (int i = 0; i < n; ++i) { L[i] = std::tanh (L[i] * g); R[i] = std::tanh (R[i] * g); }
    }
    int activeCount() const { int c = 0; for (auto& v : voices) c += v.active; return c; }

private:
    double sr = 44100; uint64_t ageCounter = 0;
    std::array<Voice, 48> voices;
    juce::dsp::Reverb reverb; juce::dsp::Compressor<float> comp;
    juce::AudioBuffer<float> dlyBuf, revBuf, dlyIn, tmp; int dw = 0;
    float hpRevL = 0, hpRevR = 0, lastL = 0, lastR = 0, hpD = 0, lastD = 0, lpD1 = 0, lpD2 = 0;
};
} // namespace hm
