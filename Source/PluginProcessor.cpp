#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace hm;
using APF = juce::AudioParameterFloat; using API = juce::AudioParameterInt; using APC = juce::AudioParameterChoice; using APB = juce::AudioParameterBool;

static juce::StringArray SA (std::initializer_list<const char*> l) { juce::StringArray a; for (auto* s : l) a.add (U (s)); return a; }

juce::AudioProcessorValueTreeState::ParameterLayout HarmonautProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout L;
    auto pid = [] (const char* id) { return juce::ParameterID { id, 1 }; };
    juce::StringArray keys; for (int i = 0; i < 12; ++i) keys.add (U (keyLabel (i)));
    juce::StringArray modeN; for (auto& m : modes()) modeN.add (U (m.name));
    juce::StringArray shapes; for (int i = 0; i < 5; ++i) shapes.add (U (shapeName (i)));
    juce::StringArray snd; for (int i = 0; i < numUserPresets(); ++i) snd.add (U (presets()[(size_t) i].name)); snd.add (U ("Nur MIDI (stumm)"));
    juce::StringArray rhy; for (auto& r : rhythms()) rhy.add (U (r.name));

    L.add (std::make_unique<APC> (pid ("key"), U ("Grundton"), keys, 9));
    L.add (std::make_unique<APC> (pid ("mode"), U ("Stimmung"), modeN, 1));
    L.add (std::make_unique<APC> (pid ("type"), U ("Modus"), SA ({ "Tonart", "Parallel" }), 0));
    L.add (std::make_unique<APC> (pid ("shape"), U ("Akkordform"), shapes, 0));
    L.add (std::make_unique<APC> (pid ("black"), U ("Schwarze Tasten"), SA ({ "Würze", "Einrasten", "Stumm" }), 0));
    L.add (std::make_unique<API> (pid ("color"), U ("Fülle"), 1, 5, 2));
    L.add (std::make_unique<API> (pid ("voices"), U ("Stimmen"), 1, 6, 4));
    L.add (std::make_unique<API> (pid ("spread"), U ("Breite"), 0, 100, 20));
    L.add (std::make_unique<API> (pid ("reg"), U ("Höhe"), 48, 76, 60));
    L.add (std::make_unique<APB> (pid ("vl"), U ("Weiche Übergänge"), true));
    L.add (std::make_unique<APB> (pid ("follow"), U ("Oktave folgt Taste"), true));
    L.add (std::make_unique<API> (pid ("strum"), U ("Anschlag"), 0, 160, 0));
    L.add (std::make_unique<APC> (pid ("sdir"), U ("Anschlag-Richtung"), SA ({ "↑ Auf", "↓ Ab", "↕ Wechsel" }), 0));
    L.add (std::make_unique<API> (pid ("human"), U ("Lebendig"), 0, 100, 12));
    L.add (std::make_unique<APC> (pid ("play"), U ("Spielmodus"), SA ({ "Mono", "Poly" }), 0));
    L.add (std::make_unique<APB> (pid ("hold"), U ("Halten"), false));
    L.add (std::make_unique<APC> (pid ("bass"), U ("Bass"), SA ({ "Aus", "An", "Extra tief" }), 1));
    L.add (std::make_unique<APB> (pid ("split"), U ("Melodie rechts"), false));
    L.add (std::make_unique<API> (pid ("splitPt"), U ("Split-Punkt"), 48, 72, 60));
    L.add (std::make_unique<APC> (pid ("snap"), U ("Melodie rastet ein auf"), SA ({ "Akkord", "Skala" }), 0));
    L.add (std::make_unique<APC> (pid ("sound"), U ("Klang"), snd, 0));
    L.add (std::make_unique<API> (pid ("bright"), U ("Helligkeit"), 0, 100, 60));
    L.add (std::make_unique<API> (pid ("rel"), U ("Ausklang"), 0, 100, 45));
    L.add (std::make_unique<API> (pid ("dly"), U ("Echo"), 0, 100, 10));
    L.add (std::make_unique<API> (pid ("rev"), U ("Raum"), 0, 100, 25));
    L.add (std::make_unique<API> (pid ("vol"), U ("Lautstärke"), 0, 100, 75));
    L.add (std::make_unique<API> (pid ("bpm"), U ("Tempo"), 60, 180, 120));
    L.add (std::make_unique<API> (pid ("swing"), U ("Swing"), 0, 60, 0));
    L.add (std::make_unique<API> (pid ("gate"), U ("Notenlänge"), 10, 100, 92));
    L.add (std::make_unique<APC> (pid ("plen"), U ("Länge"), SA ({ "1 Takt", "2 Takte" }), 0));
    L.add (std::make_unique<APC> (pid ("rhy"), U ("Rhythmus"), rhy, 0));
    L.add (std::make_unique<APC> (pid ("hstyle"), U ("Akkord-Stil"), SA ({ "Klassisch", "Würzig" }), 0));
    L.add (std::make_unique<APC> (pid ("per"), U ("Akkordwechsel"), SA ({ "¼", "½", "1 Takt", "2 Takte" }), 0));
    L.add (std::make_unique<APC> (pid ("arp"), U ("Spielart"), SA ({ "Akkord", "Arp ↑", "Arp ↓", "Arp ↕", "Arp ?" }), 0));
    L.add (std::make_unique<APB> (pid ("sync"), U ("Host-Sync"), true));
    return L;
}

HarmonautProcessor::HarmonautProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pKey = P ("key"); pMode = P ("mode"); pType = P ("type"); pShape = P ("shape"); pBlack = P ("black"); pColor = P ("color");
    pVoices = P ("voices"); pSpread = P ("spread"); pReg = P ("reg"); pVl = P ("vl"); pFollow = P ("follow"); pStrum = P ("strum");
    pSdir = P ("sdir"); pHuman = P ("human"); pPlay = P ("play"); pHold = P ("hold"); pBass = P ("bass"); pSplit = P ("split");
    pSplitPt = P ("splitPt"); pSnap = P ("snap"); pSound = P ("sound"); pBright = P ("bright"); pRel = P ("rel"); pDly = P ("dly");
    pRev = P ("rev"); pVol = P ("vol"); pBpm = P ("bpm"); pSwing = P ("swing"); pGate = P ("gate"); pArp = P ("arp"); pSync = P ("sync");
    pattern = defaultPattern(); apat = pattern;
    uiState.setProperty ("skin", "vintage", nullptr); uiState.setProperty ("ui", "simple", nullptr);
    cmds.ensureStorageAllocated (512); cmdsLocal.ensureStorageAllocated (512);
}
HarmonautProcessor::~HarmonautProcessor() = default;

bool HarmonautProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void HarmonautProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate; synth.prepare (sampleRate, samplesPerBlock);
    outMidi.ensureSize (8192);
   #if JUCE_MAC || JUCE_LINUX
    if (wrapperType == wrapperType_Standalone && ! virtualOut)
        virtualOut = juce::MidiOutput::createNewDevice ("Harmonaut");
    if (virtualOut) virtualOut->startBackgroundThread();
   #endif
}

Harmony HarmonautProcessor::makeHarmony()
{
    Harmony h;
    h.key = (int) *pKey; h.mode = (int) *pMode; h.type = (int) *pType; h.shape = (int) *pShape; h.black = (int) *pBlack;
    h.color = (int) *pColor; h.voices = (int) *pVoices; h.spread = (int) *pSpread; h.reg = (int) *pReg; h.vl = *pVl > .5f; h.follow = *pFollow > .5f;
    const juce::SpinLock::ScopedLockType l (custLock);
    for (int pc = 0; pc < 12; ++pc) { const auto& c = custom[(size_t) pc]; h.customN[(size_t) pc] = (int) std::min<size_t> (8, c.size()); for (size_t i = 0; i < c.size() && i < 8; ++i) h.custom[(size_t) pc][i] = c[i]; }
    return h;
}
void HarmonautProcessor::setCustom (int pc, const std::vector<int>& iv) { { const juce::SpinLock::ScopedLockType l (custLock); custom[(size_t) pc] = iv; } custVersion++; }
void HarmonautProcessor::clearCustom (int pc)
{
    { const juce::SpinLock::ScopedLockType l (custLock); if (pc < 0) for (auto& c : custom) c.clear(); else custom[(size_t) pc].clear(); }
    custVersion++;
}

// ---------- Event-Planer ----------
HarmonautProcessor::Handle HarmonautProcessor::schedOn (int ch, int p, float vel, int64_t t, bool seq)
{
    Handle h; h.id = nextId++; if (nextId > 0x3fffffff) nextId = 1;
    h.ch = (uint8_t) ch; h.p = (uint8_t) juce::jlimit (0, 127, p);
    if (qn < (int) q.size()) q[(size_t) qn++] = { t, h.id, 1, h.ch, h.p, (uint8_t) juce::jlimit (1, 127, (int) std::lround (vel)), seq };
    return h;
}
void HarmonautProcessor::schedOff (const Handle& h, int64_t t, bool seq)
{
    if (! h.id) return;
    for (int i = 0; i < qn; ++i) if (q[(size_t) i].id == h.id && q[(size_t) i].on && q[(size_t) i].t >= t) t = q[(size_t) i].t + 1;
    if (qn < (int) q.size()) q[(size_t) qn++] = { t, h.id, 0, h.ch, h.p, 0, seq };
}
void HarmonautProcessor::emitMidi (const juce::MidiMessage& m, int offset)
{
    outMidi.addEvent (m, offset);
    if (recOn.load (std::memory_order_relaxed) && m.getRawDataSize() <= 3)
    {
        int s1, n1, s2, n2; recFifo.prepareToWrite (1, s1, n1, s2, n2);
        if (n1 > 0) { auto& e = recBuf[(size_t) s1]; e.t = (double) (now + offset) / sr; const auto* d = m.getRawData(); for (int k = 0; k < 3; ++k) e.b[k] = k < m.getRawDataSize() ? d[k] : 0; recFifo.finishedWrite (1); }
    }
}

void HarmonautProcessor::flushUntil (int64_t end, juce::AudioBuffer<float>& buf, int64_t blockStart, int& cursor, bool render)
{
    std::array<int, 1024> due; int nd = 0;
    for (int i = 0; i < qn && nd < (int) due.size(); ++i) if (q[(size_t) i].t < end) due[(size_t) nd++] = i;
    std::sort (due.begin(), due.begin() + nd, [&] (int a, int b) { const auto& A = q[(size_t) a]; const auto& B = q[(size_t) b]; return A.t != B.t ? A.t < B.t : A.on < B.on; });
    const int n = buf.getNumSamples();
    const int sIdx = (int) *pSound; const bool sOn = sIdx < numUserPresets();
    const float bm = .3f * std::pow (7.3f, *pBright / 100.0f), rm = std::pow (16.0f, *pRel / 100.0f);
    static const int bassIdx = presetIndex ("bass"), leadIdx = presetIndex ("lead");
    for (int k = 0; k < nd; ++k)
    {
        const Ev e = q[(size_t) due[(size_t) k]];
        const int off = (int) juce::jlimit<int64_t> (0, n - 1, e.t - blockStart);
        if (render && sOn && off > cursor) { synth.render (buf, cursor, off - cursor); cursor = off; }
        auto& r = rc[e.ch][e.p]; auto& s = started[(size_t) (e.id & 0xffff)];
        if (e.on)
        {
            if (r > 0) emitMidi (juce::MidiMessage::noteOff (e.ch + 1, e.p), off);
            emitMidi (juce::MidiMessage::noteOn (e.ch + 1, e.p, (juce::uint8) e.vel), off);
            ++r; ++litN[e.ch][e.p]; s = 1;
            if (sOn)
            {
                const auto& Pp = presets()[(size_t) (e.ch == 0 ? sIdx : e.ch == 1 ? bassIdx : leadIdx)];
                synth.noteOn (e.id, e.ch, e.p, e.vel / 127.0f, Pp, e.ch == 0 ? bm : 1.0f, e.ch == 0 ? rm : 4.0f);
            }
        }
        else
        {
            if (! s) continue;
            s = 0;
            if (--r <= 0) { r = 0; emitMidi (juce::MidiMessage::noteOff (e.ch + 1, e.p), off); }
            if (litN[e.ch][e.p] > 0) --litN[e.ch][e.p];
            synth.noteOff (e.id);
        }
    }
    // erledigte Events entfernen
    if (nd)
    {
        int w = 0;
        for (int i = 0; i < qn; ++i) if (q[(size_t) i].t >= end) q[(size_t) w++] = q[(size_t) i];
        qn = w;
    }
}

// ---------- Live-Spiel ----------
void HarmonautProcessor::publish (const Chord& ch, const Voicing& v, int note)
{
    DisplayInfo d; d.chord = ch; d.v = v; d.note = note; d.valid = true;
    const int bass = (int) *pBass; d.bass = bass ? 36 + pmod (ch.root, 12) - (bass == 2 ? 12 : 0) : -1;
    display.write (d); curChord = ch; hasCur = true;
}

void HarmonautProcessor::playChord (const Chord& ch, int note, int vel, int64_t t, Handle* out, int& nOut)
{
    const int center = H.reg + (H.follow ? (note / 12 - 5) * 12 : 0);
    const Voicing v = voiceChord (ch, H, center, hasPrev ? &prevV : nullptr);
    prevV = v; hasPrev = true; lastChordT = t;
    std::array<int, 8> ord {}; for (int i = 0; i < v.n; ++i) ord[(size_t) i] = v.p[(size_t) i];
    const int sdir = (int) *pSdir; bool rev = sdir == 1; if (sdir == 2) { strumFlip = ! strumFlip; rev = strumFlip; }
    if (rev) std::reverse (ord.begin(), ord.begin() + v.n);
    const float hv = *pHuman / 100.0f, strum = *pStrum; std::uniform_real_distribution<float> U01 (0, 1);
    nOut = 0;
    for (int i = 0; i < v.n; ++i)
    {
        const float ms = (v.n > 1 ? i * strum / (float) (v.n - 1) : 0.0f) + U01 (rng) * hv * 22.0f;
        out[nOut++] = schedOn (0, ord[(size_t) i], (float) vel + (U01 (rng) * 2 - 1) * hv * 28.0f, t + (int64_t) (ms * sr / 1000.0), false);
    }
    const int bass = (int) *pBass;
    if (bass) out[nOut++] = schedOn (1, 36 + pmod (ch.root, 12) - (bass == 2 ? 12 : 0), vel * .95f, t, false);
    publish (ch, v, note);
}

void HarmonautProcessor::releaseKey (int key, int64_t t)
{
    for (auto& a : act) if (a.used && a.key == key) { for (int i = 0; i < a.n; ++i) schedOff (a.h[(size_t) i], t, false); a.used = false; }
    if (key < (int) sustained.size()) sustained[(size_t) key] = false;
}
void HarmonautProcessor::releaseAll (int64_t t) { for (auto& a : act) if (a.used) releaseKey (a.key, t); }

void HarmonautProcessor::chordOn (int key, int note, int vel, int64_t t, bool pad)
{
    const Chord ch = buildChord (H, pmod (note, 12));
    if (! ch.valid) return;
    const bool mono = (int) *pPlay == 0, hold = *pHold > .5f;
    if (mono || hold) releaseAll (t); else releaseKey (key, t);
    bool any = false; for (auto& a : act) any |= a.used;
    if (t - lastChordT > (int64_t) (6.0 * sr) && ! any) hasPrev = false;
    Active* slot = nullptr; for (auto& a : act) if (! a.used) { slot = &a; break; }
    if (! slot) return;
    slot->used = true; slot->key = key; slot->note = note; slot->pad = pad;
    playChord (ch, note, vel, t, slot->h.data(), slot->n);
}

void HarmonautProcessor::noteOnIn (int note, int vel, int64_t t, bool pad, bool)
{
    const int pc = pmod (note, 12);
    if (pad) padDown[(size_t) pc] = true; else down[(size_t) note] = true;
    const int lp = learnPad.load();
    if (lp == -2) { learnPad = pc; std::fill (learnAll.begin(), learnAll.end(), false); return; }
    if (lp >= 0)
    {
        const int n = pad ? 60 + pc : note;
        learnHeld[(size_t) n] = learnAll[(size_t) n] = true; rawH[(size_t) n] = schedOn (0, n, (float) vel, t, false); return;
    }
    if (! pad && *pSplit > .5f && note >= (int) *pSplitPt)
    {
        std::array<int, 8> tg {}; int nt = 0;
        if ((int) *pSnap == 0 && hasCur) { for (int i = 0; i < curChord.n && nt < 8; ++i) tg[(size_t) nt++] = pmod (curChord.iv[(size_t) i] + curChord.root, 12); }
        else for (int x : scaleIv (H)) tg[(size_t) nt++] = pmod (x + H.key, 12);
        auto ok = [&] (int p) { for (int i = 0; i < nt; ++i) if (tg[(size_t) i] == pmod (p, 12)) return true; return false; };
        int p = note; for (int d = 0; d < 7; ++d) { if (ok (note - d)) { p = note - d; break; } if (ok (note + d)) { p = note + d; break; } }
        if (melOn[(size_t) note]) schedOff (melody[(size_t) note], t, false);
        melody[(size_t) note] = schedOn (2, p, (float) vel, t, false); melOn[(size_t) note] = true; return;
    }
    chordOn (pad ? 200 + pc : note, pad ? 60 + pc : note, vel, t, pad);
    lastTrigPc = pc; lastTrigVel = vel; trigCounter++;
}

void HarmonautProcessor::noteOffIn (int note, int64_t t, bool pad)
{
    const int pc = pmod (note, 12);
    const int n = pad ? 60 + pc : note;
    if (pad) padDown[(size_t) pc] = false; else down[(size_t) note] = false;
    if (learnHeld[(size_t) n])
    {
        schedOff (rawH[(size_t) n], t, false); learnHeld[(size_t) n] = false;
        bool anyHeld = false; for (bool b : learnHeld) anyHeld |= b;
        if (! anyHeld && learnPad.load() >= 0)
        {
            LearnResult r; r.pc = learnPad.load();
            for (int k = 0; k < 128 && r.n < 8; ++k) if (learnAll[(size_t) k]) r.notes[(size_t) r.n++] = k;
            if (r.n) learnResult.write (r);
            std::fill (learnAll.begin(), learnAll.end(), false); learnPad = -1;
        }
        return;
    }
    if (! pad && melOn[(size_t) note])
    {
        if (pedal) { sustained[(size_t) note] = true; return; }
        schedOff (melody[(size_t) note], t, false); melOn[(size_t) note] = false; return;
    }
    const int key = pad ? 200 + pc : note;
    bool isAct = false; for (auto& a : act) isAct |= (a.used && a.key == key);
    if (! isAct || *pHold > .5f) return;
    if (pedal && ! pad) { sustained[(size_t) key] = true; return; }
    releaseKey (key, t);
}

void HarmonautProcessor::panicNow (int64_t t)
{
    seqHalt (t); seqInternal = false;
    for (int i = 0; i < qn; ++i) { auto& e = q[(size_t) i]; if (e.on) e.t = -1; else e.t = t; }
    { int w = 0; for (int i = 0; i < qn; ++i) if (q[(size_t) i].t >= 0) q[(size_t) w++] = q[(size_t) i]; qn = w; }
    releaseAll (t);
    for (int k = 0; k < 128; ++k) if (melOn[(size_t) k]) { schedOff (melody[(size_t) k], t, false); melOn[(size_t) k] = false; }
    hasPrev = false;
}

void HarmonautProcessor::seqHalt (int64_t t)
{
    int w = 0;
    for (int i = 0; i < qn; ++i) { auto e = q[(size_t) i]; if (e.seq && e.on) continue; if (e.seq && ! e.on) e.t = t; q[(size_t) w++] = e; }
    qn = w; arp.on = false; seqCur = -1;
}

// ---------- Sequencer-Schritt ----------
void HarmonautProcessor::seqStep (int i, int64_t t, double stepLen)
{
    seqCur.store (i);
    const auto& st = apat.s[(size_t) i];
    const float hv = *pHuman / 100.0f; std::uniform_real_distribution<float> U01 (0, 1);
    int ties = 1; while (i + ties < apat.len && apat.s[(size_t) (i + ties)].type == stTie) ++ties;
    const int arpMode = (int) *pArp;
    if (arpMode > 0)
    {
        if (st.type == stChord)
        {
            const Chord ch = buildChord (H, st.r + H.key);
            if (! ch.valid) { arp.on = false; return; }
            const Voicing v = voiceChord (ch, H, H.reg, hasPrev ? &prevV : nullptr); prevV = v; hasPrev = true;
            arp.on = true; arp.ch = ch; arp.k = 0; arp.vel = st.v; arp.n = 0;
            for (int k = 0; k < v.n; ++k) arp.ord[(size_t) arp.n++] = v.p[(size_t) k];
            if (arpMode == 2) std::reverse (arp.ord.begin(), arp.ord.begin() + arp.n);
            if (arpMode == 3) for (int k = v.n - 2; k >= 1 && arp.n < 16; --k) arp.ord[(size_t) arp.n++] = v.p[(size_t) k];
            const int bass = (int) *pBass;
            if (bass) { auto h = schedOn (1, 36 + pmod (ch.root, 12) - (bass == 2 ? 12 : 0), st.v * .95f, t, true); schedOff (h, t + (int64_t) (stepLen * (ties - .1)), true); }
            publish (ch, v, 60 + ch.root);
        }
        else if (st.type != stTie || ! arp.on) { arp.on = false; return; }
        if (arp.n <= 0) return;
        const int p = arpMode == 4 ? arp.ord[(size_t) ((int) (U01 (rng) * arp.n) % arp.n)] : arp.ord[(size_t) (arp.k % arp.n)]; arp.k++;
        const float vel = (i % 4 == 0 ? arp.vel : arp.vel * .85f) + (U01 (rng) * 2 - 1) * hv * 20.0f;
        const int64_t t0 = t + (int64_t) (U01 (rng) * hv * 12.0f * sr / 1000.0);
        auto h = schedOn (0, p, vel, t0, true); schedOff (h, t0 + (int64_t) (stepLen * *pGate / 100.0 * .97), true);
        return;
    }
    if (st.type != stChord) return;
    const Chord ch = buildChord (H, st.r + H.key); if (! ch.valid) return;
    const double dur = stepLen * (ties - 1) + stepLen * *pGate / 100.0 * .97;
    std::array<Handle, 10> hs; int nh = 0;
    playChord (ch, 60 + ch.root, st.v, t, hs.data(), nh);
    for (int k = 0; k < nh; ++k)
    {
        // als Sequencer-Event markieren, damit Stopp sie sauber beendet
        for (int j = qn - 1; j >= 0; --j) if (q[(size_t) j].id == hs[(size_t) k].id) { q[(size_t) j].seq = true; break; }
        schedOff (hs[(size_t) k], t + (int64_t) dur, true);
    }
}

// ---------- Audio-Block ----------
void HarmonautProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear(); outMidi.clear();

    // Parameter + eigene Akkorde + Muster übernehmen
    {
        const auto custN = H.customN; const auto cust = H.custom;
        H.key = (int) *pKey; H.mode = (int) *pMode; H.type = (int) *pType; H.shape = (int) *pShape; H.black = (int) *pBlack;
        H.color = (int) *pColor; H.voices = (int) *pVoices; H.spread = (int) *pSpread; H.reg = (int) *pReg; H.vl = *pVl > .5f; H.follow = *pFollow > .5f;
        H.customN = custN; H.custom = cust;
        if (custVersion.load() != aCustVersion)
        {
            const juce::SpinLock::ScopedTryLockType l (custLock);
            if (l.isLocked())
            {
                for (int pc = 0; pc < 12; ++pc) { const auto& c = custom[(size_t) pc]; H.customN[(size_t) pc] = (int) std::min<size_t> (8, c.size()); for (size_t k = 0; k < c.size() && k < 8; ++k) H.custom[(size_t) pc][k] = c[k]; }
                aCustVersion = custVersion.load();
            }
        }
        if (patVersion.load() != apatVersion)
        {
            const juce::SpinLock::ScopedTryLockType l (patLock);
            if (l.isLocked()) { apat = pattern; apatVersion = patVersion.load(); }
        }
    }
    const bool hold = *pHold > .5f;
    if (lastHold && ! hold) for (auto& a : act) if (a.used && ! (a.pad ? padDown[(size_t) pmod (a.note, 12)] : down[(size_t) a.note])) releaseKey (a.key, now);
    lastHold = hold;

    // Host-Position
    const bool standalone = wrapperType == wrapperType_Standalone;
    bool hostPlaying = false; double ppq = 0, hostBpm = 0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = *b;
            hostPlaying = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) ppq = *p; else hostPlaying = false;
        }
    const float bpm = (hostBpm > 0 && ! standalone) ? (float) hostBpm : (float) *pBpm;

    // Befehle der Oberfläche
    { const juce::ScopedTryLock tl (cmdLock); if (tl.isLocked()) cmdsLocal.swapWith (cmds); }
    for (const auto& c : cmdsLocal)
    {
        switch (c.type)
        {
            case cNoteOn: noteOnIn (c.a, c.b, now, false, false); break;
            case cNoteOff: noteOffIn (c.a, now, false); break;
            case cPadOn: noteOnIn (60 + c.a, c.b, now, true, false); break;
            case cPadOff: noteOffIn (60 + c.a, now, true); break;
            case cSeqStart: seqInternal = true; seqPos = 0; nextStep = (double) now; hasPrev = false; break;
            case cSeqStop: seqHalt (now); seqInternal = false; break;
            case cPanic: panicNow (now); break;
            case cAudition:
            {
                const Chord ch = buildChord (H, c.a + H.key);
                if (ch.valid) { std::array<Handle, 10> hs; int nh = 0; playChord (ch, 60 + ch.root, c.b, now, hs.data(), nh); for (int k = 0; k < nh; ++k) schedOff (hs[(size_t) k], now + (int64_t) (.35 * sr), false); }
                break;
            }
            default: break;
        }
    }
    cmdsLocal.clearQuick();

    // MIDI vom Host / Keyboard
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage(); const int64_t t = now + meta.samplePosition;
        if (m.isNoteOn()) noteOnIn (m.getNoteNumber(), m.getVelocity(), t, false, false);
        else if (m.isNoteOff()) noteOffIn (m.getNoteNumber(), t, false);
        else if (m.isSustainPedalOn()) pedal = true;
        else if (m.isSustainPedalOff())
        {
            pedal = false;
            for (int k = 0; k < (int) sustained.size(); ++k)
                if (sustained[(size_t) k])
                {
                    sustained[(size_t) k] = false;
                    if (k < 128 && melOn[(size_t) k] && ! down[(size_t) k]) { schedOff (melody[(size_t) k], t, false); melOn[(size_t) k] = false; }
                    else if (k < 128 && ! down[(size_t) k] && *pHold < .5f) releaseKey (k, t);
                }
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) panicNow (t);
        else if (m.isController() || m.isPitchWheel()) { auto mm = m; mm.setChannel (1); emitMidi (mm, meta.samplePosition); }
    }

    // Sequencer
    const bool hostMode = hostPlaying && *pSync > .5f && ! standalone;
    if (wasHost && ! hostMode) seqHalt (now);
    const double stepLen = sr * 60.0 / std::max (40.0f, bpm) / 4.0;
    if (hostMode)
    {
        const double pps = bpm / 60.0 / sr, ppqEnd = ppq + n * pps, sl = .25, swp = *pSwing / 100.0 * .5 * sl;
        if (! wasHost || ppq < lastPpq - .01) lastHostStep = (int64_t) std::floor (ppq / sl) - 1;
        lastPpq = ppq;
        for (int64_t g = (int64_t) std::floor (ppq / sl) - 1; ; ++g)
        {
            const double b = g * sl + ((g & 1) ? swp : 0.0);
            if (b >= ppqEnd) break;
            if (b < ppq - 1e-9 || g <= lastHostStep) continue;
            lastHostStep = g;
            const int off = juce::jlimit (0, n - 1, (int) ((b - ppq) / pps));
            seqStep ((int) (((g % apat.len) + apat.len) % apat.len), now + off, stepLen);
        }
    }
    else if (seqInternal)
    {
        const double sw = *pSwing / 100.0 * stepLen * .5;
        while (nextStep < (double) (now + n))
        {
            if (seqPos >= apat.len) seqPos = 0;
            seqStep (seqPos, std::max<int64_t> ((int64_t) nextStep, now), stepLen);
            nextStep += stepLen + (seqPos % 2 == 0 ? sw : -sw);
            seqPos = (seqPos + 1) % std::max (1, apat.len);
        }
    }
    wasHost = hostMode;
    seqRunning = hostMode || seqInternal;

    // Events ausgeben + Synth rendern
    int cursor = 0; const bool sOn = (int) *pSound < numUserPresets();
    flushUntil (now + n, buffer, now, cursor, true);
    if (sOn && cursor < n) synth.render (buffer, cursor, n - cursor);
    if (! sOn) synth.allOff (.005f);
    synth.fx (buffer, n, *pRev / 100.0f, *pDly / 100.0f, bpm, *pVol / 100.0f);

    // Zustände veröffentlichen
    for (int c = 0; c < 3; ++c)
    {
        uint64_t w0 = 0, w1 = 0;
        for (int k = 0; k < 64; ++k) { if (litN[(size_t) c][(size_t) k] > 0) w0 |= (1ull << k); if (litN[(size_t) c][(size_t) k + 64] > 0) w1 |= (1ull << k); }
        lit[(size_t) c * 2] = w0; lit[(size_t) c * 2 + 1] = w1;
    }
    uint64_t i0 = 0, i1 = 0; int pm = 0;
    for (int k = 0; k < 128; ++k) if (down[(size_t) k]) { (k < 64 ? i0 : i1) |= (1ull << (k & 63)); }
    for (auto& a : act) if (a.used) { pm |= 1 << pmod (a.note, 12); const int k = a.note; (k < 64 ? i0 : i1) |= (1ull << (k & 63)); }
    if (seqRunning && arp.on) pm |= 1 << arp.ch.root;
    else if (seqRunning && hasCur && seqCur.load() >= 0) { const auto& st = apat.s[(size_t) juce::jlimit (0, 31, seqCur.load())]; if (st.type != stRest) pm |= 1 << curChord.root; }
    inputBits[0] = i0; inputBits[1] = i1; padMask = pm;

    midi.swapWith (outMidi);
    if (virtualOut && ! midi.isEmpty()) virtualOut->sendBlockOfMessages (midi, juce::Time::getMillisecondCounterHiRes() + 1.0, sr);
    now += n;
}

// ---------- Zustand speichern/laden ----------
static juce::String patToString (const Pattern& p)
{
    juce::String s (p.len); for (int i = 0; i < 32; ++i) s << ";" << (int) p.s[(size_t) i].type << "," << (int) p.s[(size_t) i].r << "," << (int) p.s[(size_t) i].v;
    return s;
}
static Pattern patFromString (const juce::String& str)
{
    Pattern p = defaultPattern(); auto parts = juce::StringArray::fromTokens (str, ";", "");
    if (parts.size() < 2) return p;
    p.len = juce::jlimit (1, 32, parts[0].getIntValue());
    for (int i = 1; i < parts.size() && i <= 32; ++i)
    {
        auto f = juce::StringArray::fromTokens (parts[i], ",", "");
        if (f.size() == 3) p.s[(size_t) i - 1] = { (uint8_t) juce::jlimit (0, 2, f[0].getIntValue()), (int8_t) juce::jlimit (0, 11, f[1].getIntValue()), (uint8_t) juce::jlimit (1, 127, f[2].getIntValue()) };
    }
    return p;
}
juce::String patternToString (const Pattern& p) { return patToString (p); }
Pattern patternFromString (const juce::String& s) { return patFromString (s); }

void HarmonautProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    juce::ValueTree extra ("EXTRA");
    extra.setProperty ("pattern", patToString (getPattern()), nullptr);
    auto cu = getCustom(); juce::String cs;
    for (int pc = 0; pc < 12; ++pc) { for (size_t i = 0; i < cu[(size_t) pc].size(); ++i) cs << (i ? "," : "") << cu[(size_t) pc][i]; cs << ";"; }
    extra.setProperty ("custom", cs, nullptr);
    extra.appendChild (uiState.createCopy(), nullptr);
    extra.appendChild (scenes.createCopy(), nullptr);
    st.appendChild (extra, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void HarmonautProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (! xml) return;
    auto st = juce::ValueTree::fromXml (*xml); if (! st.isValid()) return;
    auto extra = st.getChildWithName ("EXTRA");
    if (extra.isValid())
    {
        st.removeChild (extra, nullptr);
        setPattern (patFromString (extra["pattern"].toString()));
        auto parts = juce::StringArray::fromTokens (extra["custom"].toString(), ";", "");
        for (int pc = 0; pc < 12; ++pc)
        {
            std::vector<int> v; if (pc < parts.size()) for (auto& x : juce::StringArray::fromTokens (parts[pc], ",", "")) if (x.isNotEmpty()) v.push_back (x.getIntValue());
            setCustom (pc, v);
        }
        auto ui = extra.getChildWithName ("UI"); if (ui.isValid()) uiState.copyPropertiesFrom (ui, nullptr);
        auto sc = extra.getChildWithName ("SCENES"); if (sc.isValid()) { scenes.removeAllChildren (nullptr); for (auto c : sc) scenes.appendChild (c.createCopy(), nullptr); }
    }
    if (st.hasType (apvts.state.getType())) apvts.replaceState (st);
}

juce::AudioProcessorEditor* HarmonautProcessor::createEditor() { return new HarmonautEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HarmonautProcessor(); }
