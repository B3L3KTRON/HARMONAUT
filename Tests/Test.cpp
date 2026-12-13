#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

static void setP (HarmonautProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

struct Stats { int on = 0, off = 0; float peak = 0; bool nan = false; std::array<int,3> chOn{}; };
static Stats render (HarmonautProcessor& p, double secs, juce::AudioBuffer<float>* rec, std::function<void(int)> atBlock = {})
{
    Stats s; const int bs = 512; juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; int blocks = (int) (secs * 48000 / bs);
    std::map<int,int> open;
    for (int k = 0; k < blocks; ++k)
    {
        m.clear(); if (atBlock) atBlock (k);
        p.processBlock (b, m);
        for (auto meta : m) { auto e = meta.getMessage(); if (e.isNoteOn()) { s.on++; s.chOn[(size_t) e.getChannel()-1]++; open[e.getChannel()*128+e.getNoteNumber()]++; } else if (e.isNoteOff()) { s.off++; open[e.getChannel()*128+e.getNoteNumber()] = 0; } }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < bs; ++i) { float x = b.getSample (c, i); if (! std::isfinite (x)) s.nan = true; s.peak = std::max (s.peak, std::abs (x)); }
        if (rec) { rec->setSize (2, rec->getNumSamples() + bs, true); for (int c = 0; c < 2; ++c) rec->copyFrom (c, rec->getNumSamples() - bs, b, c, 0, bs); }
    }
    int hanging = 0; for (auto& kv : open) hanging += kv.second > 0; s.off = s.off; printf("   hanging=%d ", hanging);
    return s;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    std::unique_ptr<HarmonautProcessor> p ((HarmonautProcessor*) createPluginFilter());
    p->setPlayConfigDetails (0, 2, 48000, 512); p->prepareToPlay (48000, 512);
    juce::AudioBuffer<float> wav (2, 0);
    using C = HarmonautProcessor;
    // 1) Pads live
    auto s = render (*p, 3.0, &wav, [&] (int k) { if (k == 2) p->pushCmd ({ C::cPadOn, 9, 100 }); if (k == 40) p->pushCmd ({ C::cPadOff, 9, 0 }); if (k == 50) p->pushCmd ({ C::cPadOn, 5, 100 }); if (k == 90) p->pushCmd ({ C::cPadOff, 5, 0 }); });
    printf("pads: on=%d off=%d ch=%d/%d/%d peak=%.3f nan=%d\n", s.on, s.off, s.chOn[0], s.chOn[1], s.chOn[2], s.peak, s.nan);
    // 2) Sequencer intern + Stopp
    s = render (*p, 4.0, &wav, [&] (int k) { if (k == 0) p->pushCmd ({ C::cSeqStart, 0, 0 }); if (k == 300) p->pushCmd ({ C::cSeqStop, 0, 0 }); });
    printf("seq: on=%d off=%d peak=%.3f nan=%d running=%d\n", s.on, s.off, s.peak, s.nan, (int) p->seqRunning.load());
    // 3) Arp + Trance + Split-Melodie
    setP (*p, "arp", 1); setP (*p, "split", 1);
    s = render (*p, 3.0, &wav, [&] (int k) { if (k == 0) p->pushCmd ({ C::cSeqStart, 0, 0 }); if (k == 20) p->pushCmd ({ C::cNoteOn, 72, 90 }); if (k == 60) p->pushCmd ({ C::cNoteOff, 72, 0 }); if (k == 250) p->pushCmd ({ C::cSeqStop, 0, 0 }); });
    printf("arp+mel: on=%d off=%d ch=%d/%d/%d peak=%.3f nan=%d\n", s.on, s.off, s.chOn[0], s.chOn[1], s.chOn[2], s.peak, s.nan);
    setP (*p, "arp", 0); setP (*p, "split", 0);
    // 4) Alle Presets kurz
    for (int i = 0; i < hm::numUserPresets(); ++i)
    {
        setP (*p, "sound", (float) i);
        s = render (*p, .8, &wav, [&] (int k) { if (k == 1) p->pushCmd ({ C::cPadOn, 0, 100 }); if (k == 40) p->pushCmd ({ C::cPadOff, 0, 0 }); });
        printf("%-18s peak=%.3f nan=%d\n", hm::presets()[(size_t) i].name, s.peak, s.nan);
    }
    // 5) Panik + Zustand speichern/laden
    juce::MemoryBlock mb; p->getStateInformation (mb); p->setStateInformation (mb.getData(), (int) mb.getSize()); printf("state bytes=%d\n", (int) mb.getSize());
    // WAV schreiben
    juce::WavAudioFormat fmt; auto f = juce::File ("/home/claude/hbuild/test/render.wav"); f.deleteFile();
    if (auto w = std::unique_ptr<juce::AudioFormatWriter> (fmt.createWriterFor (new juce::FileOutputStream (f), 48000, 2, 16, {}, 0))) w->writeFromAudioSampleBuffer (wav, 0, wav.getNumSamples());
    // 6) Oberfläche fotografieren
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    ed->setSize (1360, 1124);
    p->pushCmd ({ C::cPadOn, 7, 100 }); { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p->processBlock (b, m); }
    for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (60);
    auto shot = [&] (const char* name) { auto img = ed->createComponentSnapshot (ed->getLocalBounds()); juce::PNGImageFormat png; juce::File out (juce::String ("/home/claude/hbuild/test/") + name); out.deleteFile(); juce::FileOutputStream os (out); png.writeImageToStream (img, os); };
    shot ("ui_vintage.png");
    p->uiState.setProperty ("ui", "pro", nullptr); p->uiState.setProperty ("skin", "min", nullptr);
    ed.reset (p->createEditor()); ed->setSize (1360, 1124);
    for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (60);
    shot ("ui_min_pro.png");
    ed.reset();
    printf("done\n");
    return 0;
}
