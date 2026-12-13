# Harmonaut

**Eine Taste, ein Akkord.** Harmonaut ist ein Akkord-Synthesizer als **AU-/VST3-Plugin** und **Standalone-App** für macOS (Apple Silicon und Intel). Jede Taste spielt einen passenden Akkord in der gewählten Tonart, mit Stimmführung, Bass, Melodie-Snap, Sequencer mit Rhythmen und Arpeggiator sowie eingebautem Klang.

## Funktionen
- **Tonart oder Parallel:** 8 Tonleitern mit Stimmung (Dur · fröhlich, Moll · traurig, Dorisch · soulig …) oder feste Akkordformen für House-Chords. Tasten außerhalb der Tonleiter: Würze (entlehnte Akkorde), Einrasten oder Stumm.
- **Akkord-Klang:** Fülle (Dreiklang bis 13), Breite (Eng, Drop 2, Drop 2+4, Weit), Höhe, Stimmen, weiche Übergänge (Stimmführung).
- **Spielweise:** Anschlag (Strum), Lebendig (Humanize), Mono/Poly, Halten, Sustain-Pedal.
- **Bass & Melodie:** Grundton auf MIDI-Kanal 2, Melodie rechts vom Split rastet auf Akkord- oder Skalentöne ein (Kanal 3).
- **Sequencer:** 13 Rhythmen, Würfel für Alles, Akkorde oder Rhythmus, Akkordwechsel alle ¼/½/1/2 Takte, Arpeggiator (↑ ↓ ↕ ?), Akzente, Swing, Rückgängig. In der DAW synchron zu Tempo und Transport.
- **Klang:** 18 Presets (Keys, House, Techno, Pads, Plucks), Helligkeit, Ausklang, Ping-Pong-Echo, Hall.
- **Szenen A–D**, eigene Akkorde lernen, Sets exportieren/laden, Aufnahme als MIDI-Datei.
- **Zwei Looks:** Vintage und Minimal; Einfach/Profi blendet Expertenregler ein.

## Herunterladen
Jeder Push baut automatisch auf einem Mac-Build-Server (GitHub Actions):
**Actions → macOS-Build → letzter Lauf → Artifacts → `Harmonaut-macOS`**. Darin:
- `Harmonaut-App-macOS.zip` – Standalone-App
- `Harmonaut-AU-macOS.zip` – Audio Unit (Logic, Live, GarageBand …)
- `Harmonaut-VST3-macOS.zip` – VST3 (Live, Bitwig, Cubase, Reaper …)

## Installieren
1. ZIPs entpacken.
2. `Harmonaut.component` nach `~/Library/Audio/Plug-Ins/Components/` kopieren, `Harmonaut.vst3` nach `~/Library/Audio/Plug-Ins/VST3/`, die App nach `Programme`.
3. Die Dateien sind nicht von Apple notarisiert. Beim ersten Start der App: **Rechtsklick → Öffnen**. Für die Plugins einmal im Terminal:
   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Harmonaut.component ~/Library/Audio/Plug-Ins/VST3/Harmonaut.vst3
   ```
4. DAW neu starten bzw. Plugins neu scannen.

## Benutzen
- **In der DAW** als **Instrument** laden. Es klingt selbst und gibt die Akkorde zusätzlich als MIDI aus (Kanal 1 Akkorde, 2 Bass, 3 Melodie). In Ableton Live kannst du eine zweite MIDI-Spur auf „Harmonaut“ als Eingang stellen und so jeden anderen Synth mit den Akkorden spielen. Den internen Klang schaltest du mit „Nur MIDI“ stumm.
- **Standalone:** Über „Options“ oben links Audio-Ausgang und MIDI-Keyboard wählen. Die App erzeugt außerdem einen virtuellen MIDI-Port **„Harmonaut“**, den jede DAW als Eingang sieht.

## Selbst bauen
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Harmonaut_All
```
JUCE 8 wird automatisch geladen. Benötigt Xcode-Command-Line-Tools und CMake ≥ 3.22.

## Lizenz
Eigener Code © B3L3KTRON. Gebaut mit [JUCE](https://juce.com) 8 (kostenlos unter der JUCE-Starter-Lizenz bzw. AGPLv3; für kommerziellen Vertrieb die JUCE-Lizenzbedingungen beachten).
