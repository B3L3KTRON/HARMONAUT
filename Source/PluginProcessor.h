#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "Engine.h"
#include "Synth.h"

inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

// Daten, die der Audio-Thread für die Oberfläche veröffentlicht (Seqlock)
struct DisplayInfo
{
    hm::Chord chord; hm::Voicing v; int note = 60, bass = -1; bool valid = false;
};

template <typename T>
class SeqSlot
{
public:
    void write (const T& v) { auto s = seq.load (std::memory_order_relaxed); seq.store (s + 1, std::memory_order_release); data = v; seq.store (s + 2, std::memory_order_release); }
    bool read (T& out, uint32_t& last) const
    {
        for (int tries = 0; tries < 4; ++tries)
        {
            auto s1 = seq.load (std::memory_order_acquire); if (s1 & 1) continue; if (s1 == last) return false;
            T tmp = data; auto s2 = seq.load (std::memory_order_acquire);
            if (s1 == s2) { out = tmp; last = s1; return true; }
        }
        return false;
    }
private:
    std::atomic<uint32_t> seq { 0 }; T data {};
};

class HarmonautProcessor : public juce::AudioProcessor
{
public:
    HarmonautProcessor();
    ~HarmonautProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Harmonaut"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---------- Schnittstelle für die Oberfläche (Message-Thread) ----------
    enum CmdType { cNoteOn, cNoteOff, cPadOn, cPadOff, cSeqStart, cSeqStop, cPanic, cLearn, cAudition };
    struct Cmd { int type = 0, a = 0, b = 0, c = 0; };
    void pushCmd (Cmd c) { const juce::ScopedLock sl (cmdLock); if (cmds.size() < 512) cmds.add (c); }

    hm::Harmony makeHarmony();                 // aus Parametern + eigenen Akkorden
    hm::Pattern getPattern() { const juce::SpinLock::ScopedLockType l (patLock); return pattern; }
    void setPattern (const hm::Pattern& p) { { const juce::SpinLock::ScopedLockType l (patLock); pattern = p; } patVersion++; }
    void setCustom (int pc, const std::vector<int>& iv);
    void clearCustom (int pc);                  // pc<0: alle
    std::array<std::vector<int>, 12> getCustom() { const juce::SpinLock::ScopedLockType l (custLock); return custom; }

    // veröffentlichte Zustände
    SeqSlot<DisplayInfo> display;
    std::array<std::atomic<uint64_t>, 6> lit {};   // [Kanal 0..2] x 2 Wörter (Noten 0..127)
    std::array<std::atomic<uint64_t>, 2> inputBits {};
    std::atomic<int> padMask { 0 }, seqCur { -1 }, learnPad { -1 };
    std::atomic<bool> seqRunning { false }, recOn { false };
    std::atomic<int> lastTrigPc { -1 }, lastTrigVel { 100 }, trigCounter { 0 };
    struct LearnResult { int pc = -1; int n = 0; std::array<int, 8> notes {}; };
    SeqSlot<LearnResult> learnResult;

    struct RecEv { double t; uint8_t b[3]; };
    juce::AbstractFifo recFifo { 8192 }; std::vector<RecEv> recBuf = std::vector<RecEv> (8192);
    double getSampleRateSafe() const { return sr; }

    // GUI-Zustand (nicht automatisierbar)
    juce::ValueTree uiState { "UI" };
    juce::ValueTree scenes { "SCENES" };

private:
    // Parameter-Zeiger
    std::atomic<float>* P (const char* id) { return apvts.getRawParameterValue (id); }
    std::atomic<float> *pKey, *pMode, *pType, *pShape, *pBlack, *pColor, *pVoices, *pSpread, *pReg, *pVl, *pFollow,
        *pStrum, *pSdir, *pHuman, *pPlay, *pHold, *pBass, *pSplit, *pSplitPt, *pSnap, *pSound, *pBright, *pRel, *pDly, *pRev, *pVol,
        *pBpm, *pSwing, *pGate, *pArp, *pSync;

    double sr = 44100; int64_t now = 0; std::mt19937 rng { 1234 };
    hm::SynthEngine synth;
    hm::Harmony H;

    // Event-Planer
    struct Ev { int64_t t; int id; uint8_t on, ch, p, vel; bool seq; };
    std::array<Ev, 4096> q {}; int qn = 0; int nextId = 1;
    std::array<std::array<int16_t, 128>, 3> rc {}, litN {};
    struct Handle { int id = 0; uint8_t ch = 0, p = 0; };
    Handle schedOn (int ch, int p, float vel, int64_t t, bool seq);
    void schedOff (const Handle& h, int64_t t, bool seq);
    juce::MidiBuffer outMidi;
    void flushUntil (int64_t end, juce::AudioBuffer<float>& buf, int64_t blockStart, int& cursor, bool render);
    void emitMidi (const juce::MidiMessage& m, int offset);

    // Live-Spiel
    struct Active { bool used = false; int key = 0, note = 0, n = 0; bool pad = false; std::array<Handle, 10> h {}; };
    std::array<Active, 64> act {};
    std::array<bool, 128> down {}; std::array<bool, 13> padDown {};
    std::array<bool, 140> sustained {}; bool pedal = false;
    std::array<Handle, 128> melody {}; std::array<bool, 128> melOn {};
    hm::Voicing prevV; bool hasPrev = false; int64_t lastChordT = 0; bool strumFlip = false;
    hm::Chord curChord; bool hasCur = false;
    std::array<bool, 128> learnHeld {}, learnAll {}; std::array<Handle, 128> rawH {};

    void noteOnIn (int note, int vel, int64_t t, bool pad, bool fromPc);
    void noteOffIn (int note, int64_t t, bool pad);
    void chordOn (int key, int note, int vel, int64_t t, bool pad);
    void releaseKey (int key, int64_t t);
    void releaseAll (int64_t t);
    void playChord (const hm::Chord& ch, int note, int vel, int64_t t, Handle* out, int& nOut);
    void publish (const hm::Chord& ch, const hm::Voicing& v, int note);
    void panicNow (int64_t t);
    void seqHalt (int64_t t);

    // Sequencer
    hm::Pattern pattern, apat; std::atomic<int> patVersion { 0 }; int apatVersion = -1;
    juce::SpinLock patLock, custLock;
    std::array<std::vector<int>, 12> custom; std::atomic<int> custVersion { 0 }; int aCustVersion = -1;
    bool seqInternal = false; double nextStep = 0; int seqPos = 0; int64_t lastHostStep = -1; bool wasHost = false;
    struct ArpState { bool on = false; hm::Chord ch; std::array<int, 16> ord {}; int n = 0, k = 0, vel = 100; } arp;
    void seqStep (int i, int64_t t, double stepLen);

    juce::CriticalSection cmdLock; juce::Array<Cmd> cmds, cmdsLocal;
    std::unique_ptr<juce::MidiOutput> virtualOut;
    uint64_t recStart = 0;
    bool lastHold = false; double lastPpq = -1;
    std::array<uint8_t, 65536> started {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonautProcessor)
};
