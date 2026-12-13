#pragma once
#include "PluginProcessor.h"
#include "Look.h"

juce::String patternToString (const hm::Pattern&);
hm::Pattern patternFromString (const juce::String&);

namespace hm
{
// Drehregler mit Name und Wertanzeige
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const char* id, const char* name, std::function<juce::String (int)> f)
        : fmt (std::move (f)), title (U (name))
    {
        slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setMouseDragSensitivity (180); slider.setVelocityBasedMode (false);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (slider);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
        slider.setDoubleClickReturnValue (true, s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
    }
    void setColours (juce::Colour acc, juce::Colour text, bool compact = false)
    {
        slider.getProperties().set ("c", (juce::int64) acc.getARGB()); slider.getProperties().set ("tick", (juce::int64) text.getARGB());
        txt = text; small = compact; repaint(); slider.repaint();
    }
    void setTip (const juce::String& t) { slider.setTooltip (t); }
    void resized() override
    {
        auto r = getLocalBounds();
        if (small) { slider.setBounds (r.removeFromLeft (r.getHeight())); return; }
        const int ks = juce::jmin (r.getWidth(), r.getHeight() - 34);
        slider.setBounds (r.removeFromTop (ks).withSizeKeepingCentre (ks, ks));
    }
    void paint (juce::Graphics& g) override
    {
        auto* lnf = dynamic_cast<Lnf*> (&getLookAndFeel());
        auto r = getLocalBounds();
        const juce::String val = fmt ((int) std::lround (slider.getValue()));
        if (small)
        {
            r.removeFromLeft (r.getHeight() + 6);
            g.setColour (txt.withAlpha (.75f)); g.setFont (juce::Font (juce::FontOptions (12.0f)));
            g.drawText (lnf && ! lnf->pal.min ? hm::upper (title) : title, r.removeFromTop (r.getHeight() / 2), juce::Justification::bottomLeft);
            g.setColour (lnf && ! lnf->pal.min ? lnf->pal.lamp : txt); g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
            g.drawText (val, r, juce::Justification::topLeft); return;
        }
        r.removeFromTop (juce::jmin (r.getWidth(), r.getHeight() - 34));
        g.setColour (txt);
        g.setFont (lnf ? lnf->uiFont (14) : juce::Font (juce::FontOptions (14.0f)));
        g.drawFittedText (lnf && ! lnf->pal.min ? hm::upper (title) : title, r.removeFromTop (18), juce::Justification::centred, 1, .45f);
        g.setColour (txt.withAlpha (.72f)); g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.drawText (val, r.removeFromTop (16), juce::Justification::centred);
    }
    juce::Slider slider;
private:
    std::function<juce::String (int)> fmt; juce::String title; juce::Colour txt { 0xffe9e4d8 }; bool small = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Segment-Schalter für Auswahl-Parameter
class Seg : public juce::Component
{
public:
    Seg (juce::AudioProcessorValueTreeState& s, const char* id, juce::StringArray labels)
    {
        auto* p = s.getParameter (id);
        for (int i = 0; i < labels.size(); ++i)
        {
            auto* b = btns.add (new juce::TextButton (labels[i]));
            b->getProperties().set ("kind", "seg"); b->getProperties().set ("fh", 13.5);
            b->setClickingTogglesState (false);
            b->onClick = [this, i] { att->setValueAsCompleteGesture ((float) i); if (onUser) onUser (i); };
            addAndMakeVisible (b);
        }
        att = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) { setSel ((int) std::lround (v)); }, nullptr);
        att->sendInitialUpdate();
    }
    void setSel (int i) { sel = i; for (int k = 0; k < btns.size(); ++k) btns[k]->setToggleState (k == i, juce::dontSendNotification); }
    void setTip (const juce::String& t) { for (auto* b : btns) b->setTooltip (t); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (3); const int n = btns.size();
        for (int k = 0; k < n; ++k) btns[k]->setBounds (r.getX() + r.getWidth() * k / n, r.getY(), r.getWidth() / n - 2, r.getHeight());
    }
    void paint (juce::Graphics& g) override
    {
        auto* lnf = dynamic_cast<Lnf*> (&getLookAndFeel()); auto r = getLocalBounds().toFloat();
        if (lnf && lnf->pal.min) { g.setColour (juce::Colour (0xff0f0f10)); g.fillRoundedRectangle (r, r.getHeight() / 2); return; }
        g.setColour (juce::Colour (0xff0e0e0e)); g.fillRoundedRectangle (r, 4);
        g.setColour (juce::Colours::black); g.drawRoundedRectangle (r, 4, 1);
    }
    std::function<void (int)> onUser; int sel = 0;
    juce::OwnedArray<juce::TextButton> btns;
private:
    std::unique_ptr<juce::ParameterAttachment> att;
};

class Switch : public juce::ToggleButton
{
public:
    Switch (juce::AudioProcessorValueTreeState& s, const char* id, const char* name, const char* sub = "")
    {
        setButtonText (U (name)); if (*sub) getProperties().set ("sub", U (sub));
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, *this);
    }
    void setColours (juce::Colour acc, juce::Colour text) { getProperties().set ("c", (juce::int64) acc.getARGB()); getProperties().set ("txt", (juce::int64) text.getARGB()); repaint(); }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

// Paneel mit Lackfarbe/Spalte, Titel unten, Icon oben (Minimal)
class Panel : public juce::Component
{
public:
    Panel (int z, const char* badge, const char* t, const char* s) : zone (z), b (U (badge)), title (U (t)), sub (U (s)) { setInterceptsMouseClicks (false, true); }
    void paint (juce::Graphics& g) override;
    int zone; juce::String b, title, sub; bool deck = false;
    static constexpr int titleH = 52;
};

class Display : public juce::Component
{
public:
    void paint (juce::Graphics& g) override;
    DisplayInfo info; Harmony H; bool idle = true;
};

class Pads : public juce::Component
{
public:
    explicit Pads (HarmonautProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    juce::Rectangle<float> padRect (int pc) const;
    int hit (juce::Point<float> p) const { for (int pc = 0; pc < 12; ++pc) if (padRect (pc).contains (p)) return pc; return -1; }
    HarmonautProcessor& proc; Harmony H; int mask = 0, learnSel = -1; bool learn = false; int pressed = -1;
    std::function<void (int)> onLearnPick, onClearCustom;
};

class Steps : public juce::Component
{
public:
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    int hit (juce::Point<int> p) const;
    juce::Rectangle<float> cell (int i) const;
    Pattern pat; Harmony H; int cur = -1, sel = -1;
    std::function<void (int, bool alt)> onClick; std::function<void (int)> onClear;
};

class Keys : public juce::Component
{
public:
    explicit Keys (HarmonautProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    int noteAt (juce::Point<float> p) const;
    HarmonautProcessor& proc; std::array<uint64_t, 8> bits {}; int held = -1; int splitPt = 60; bool split = false;
    static constexpr int lo = 36, hi = 96;
};

class Header : public juce::Component { public: void paint (juce::Graphics& g) override; };
class WoodBar : public juce::Component { public: void paint (juce::Graphics& g) override; };
class Hint : public juce::Component { public: void paint (juce::Graphics& g) override; std::function<void()> onClose; void mouseUp (const juce::MouseEvent& e) override { if (e.x > getWidth() - 110 && onClose) onClose(); } };

void drawMark (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour ink, juce::Colour cut, juce::Colour lamp);
} // namespace hm

class HarmonautEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HarmonautEditor (HarmonautProcessor&);
    ~HarmonautEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override;

private:
    void timerCallback() override;
    void layout();
    void applySkin();
    void applyLevel();
    void reroll (int kind);   // 0 alles, 1 Akkorde, 2 Rhythmus, 3 behalten (neu verteilen)
    void pushUndo() { undo.push_back (pat); if (undo.size() > 30) undo.erase (undo.begin()); }
    void setPat (const hm::Pattern& p) { pat = p; proc.setPattern (pat); steps.pat = pat; steps.repaint(); }
    void setStep (int i, hm::Step s);
    void storeScene (int i); void loadScene (int i); void ensureScenes(); void refreshScenes();
    void exportSet(); void importSet(); void finishRecording();
    int paramIndex (const char* id) { return (int) std::lround (proc.apvts.getRawParameterValue (id)->load()); }
    void setParam (const char* id, float denorm) { if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (denorm)); }

    HarmonautProcessor& proc;
    hm::Lnf lnf;
    juce::TooltipWindow tips { this, 600 };
    juce::Component main;
    static constexpr int BW = 1360, BH = 1124;

    hm::Header header; hm::WoodBar wood; hm::Hint hint;
    hm::Panel p1 { 1, "1", "Tonart", "Welche Akkorde liegen auf den Tasten?" }, p2 { 2, "2", "Akkord-Klang", "Wie voll und wie breit klingt der Akkord?" },
              p3 { 3, "3", "Spielweise", "Wie wird der Akkord angeschlagen?" }, p4 { 4, "4", "Bass & Melodie", "Automatisch passende Begleitung" },
              p6 { 6, "♪", "Klang", "Welcher Sound spielt die Akkorde?" }, stage { 0, "", "", "" }, seqP { 5, "5", "Sequencer", "Spielt Akkordfolgen von selbst" }, scenesP { 0, "", "Szenen", "" };
    // 1 Tonart
    std::unique_ptr<hm::Seg> sType, sBlack; juce::OwnedArray<juce::TextButton> keyBtns; std::unique_ptr<juce::ParameterAttachment> keyAtt;
    juce::ComboBox cMode, cShape; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aMode, aShape;
    // 2–4
    std::unique_ptr<hm::Knob> kColor, kSpread, kReg, kVoices, kStrum, kHuman, kBpm, kSwing, kGate, kBright, kRel, kDly, kRev, kVol;
    std::unique_ptr<hm::Switch> swVl, swFollow, swHold, swSplit;
    std::unique_ptr<hm::Seg> sSdir, sPlay, sBass, sSnap; juce::TextButton bVint { "Vintage" }, bMin { "Minimal" }, bSimple { "Einfach" }, bPro { "Profi" };
    juce::ComboBox cSplit; std::unique_ptr<juce::ParameterAttachment> splitAtt;
    // Klang
    juce::ComboBox cSound; std::unique_ptr<juce::ParameterAttachment> aSound; juce::TextButton bPrev { "<" }, bNext { ">" }; juce::Label lDesc;
    // Spielfläche
    hm::Display display; hm::Pads pads { proc };
    // Sequencer
    juce::TextButton bPlay { "Start" }, bDice { U ("Alles würfeln") }, bDiceR { U ("Würfeln") }, bDiceC { U ("Würfeln") }, bTie { U ("— Verlängern") }, bRest { "Pause" }, bAcc { "Akzent" }, bUndo { U ("Zurück") }, bClear { "Leeren" };
    juce::ComboBox cRhy; std::unique_ptr<juce::ParameterAttachment> aRhy;
    std::unique_ptr<hm::Seg> sHstyle, sPer, sArp, sPlen;
    hm::Steps steps; juce::Label lHint;
    // Szenen + Kopf
    juce::OwnedArray<juce::TextButton> sceneBtns; juce::TextButton bLearn { "Eigenen Akkord lernen" }, bClearCustom { U ("Eigene löschen") }, bExport { "Set exportieren" }, bImport { "Set laden" };
    juce::TextButton bRec { "Aufnahme" }, bPanic { "Stopp" };
    hm::Keys keys { proc };

    hm::Pattern pat; std::vector<hm::Pattern> undo; int curScene = -1; int lastTrig = 0; int layPer = 4;
    uint32_t dispSeq = 0, learnSeq = 0; bool learn = false;
    juce::MidiMessageSequence recSeq; std::unique_ptr<juce::FileChooser> chooser;
    std::mt19937 rng { (unsigned) juce::Time::currentTimeMillis() };
    juce::uint32 scenePressT = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonautEditor)
};
