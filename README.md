# Tonfang – Stimme → MIDI in Echtzeit

Tonfang ist ein Audio-Plugin (VST3 / AU / Standalone), das dein Mikrofon-Signal – z. B. deine Stimme,
Pfeifen oder Summen – in Echtzeit in MIDI umwandelt. Singst du ein C, spielt die MIDI-Spur ein C,
und zwar genau so lange, wie du singst. Liegst du daneben, springt Tonfang auf den nächsten Ton
(optional nur Töne einer Tonart/Skala). Im **Legato-Glide-Modus** folgt die Tonhöhe stufenlos per
Pitchbend – das klingt wie ein Theremin.

**Bedienung in Ableton und Logic: siehe [docs/Anleitung.md](docs/Anleitung.md).**

## Funktionen

- **Tonhöhenerkennung**: YIN-Algorithmus auf ~16 kHz heruntergerechnetem Signal, Median-Filter gegen Oktavsprünge,
  Latenz ca. 25–45 ms (abhängig von „Tiefster Ton“ und „Ansprechzeit“)
- **Notenlänge folgt dem Gesang**: Gate mit Hysterese, Ausklingzeit, Fade-out-Erkennung, „Gate kalibrieren“-Knopf
- **Neuanschlag bei Akzent**: „da-da-da“ auf gleicher Tonhöhe erzeugt einzelne Noten
- **Quantisierung**: nächster Halbton oder nächster Ton aus 20 Skalen (Dur, Moll, Modi, Pentatonik, Blues, …) in jeder Tonart,
  mit Hysterese und Mindest-Notenwechselzeit gegen Flattern
- **Legato-Glide (Theremin)**: stufenloser Pitchbend mit einstellbarer Glättung, „Zur Skala ziehen“ (0–100 %),
  überlappende Notenübergaben, wenn der Bend-Bereich überschritten wird
- **MPE-Ausgabe** (Lower Zone, 15 Kanäle, Pitchbend pro Note)
- **Akkord-Modus**: Oktave, Quinte, Dur/Moll, diatonische Drei-/Vierklänge, Sus4 …
- **Ausdruck**: Velocity aus Lautstärke (mit Kurve), Lautstärke → CC (Standard CC11), Klangfarbe/Helligkeit → CC (CC74),
  Aftertouch, CC-Glättung
- **Transponieren, Stimmung (A4 = 415–466 Hz), Notenbereich, MIDI-Kanal**
- **Virtueller MIDI-Port „Tonfang MIDI“** (macOS/Linux) – damit funktioniert es auch in Logic Pro
- **Eingebauter Synth zum Abhören**: 2 Oszillatoren (Sinus, Dreieck, Säge, Rechteck, Puls, SuperSaw, Rauschen), FM, Sub,
  Multimode-Filter (LP12/LP24/BP/HP) mit Drive, 2 Hüllkurven, LFO mit Einblendung, Portamento, Lautstärke folgt der Stimme,
  Chorus, Ping-Pong-Delay, Hall – **40 Presets** (Theremin, Acid 303, Reese, Supersaw, Flöte, Cello, Dub-Sirene, …)
- Speichern/Laden kompletter Einstellungen als `.tonfang`-Datei

Es gibt zwei Plugins:

| Plugin | Typ | Wofür |
|---|---|---|
| **Tonfang** | Audio-Effekt | Standard: auf eine Audiospur mit Mikrofon legen |
| **Tonfang Instrument** | Instrument mit Sidechain-Eingang | Für Hosts, die MIDI nur von Instrumenten weiterleiten (Ableton-Weg B) |

## Bauen

Voraussetzungen: CMake ≥ 3.22, ein C++17-Compiler. JUCE 8.0.9 wird automatisch heruntergeladen
(oder `-DTONFANG_JUCE_DIR=/pfad/zu/JUCE`).

### macOS (Xcode bzw. Command Line Tools)

```bash
xcode-select --install          # falls noch nicht vorhanden
brew install cmake              # falls noch nicht vorhanden
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
# Installieren:
cp -R build/Tonfang_artefacts/Release/VST3/Tonfang.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R build/Tonfang_artefacts/Release/AU/Tonfang.component ~/Library/Audio/Plug-Ins/Components/
cp -R "build/TonfangInstrument_artefacts/Release/VST3/Tonfang Instrument.vst3" ~/Library/Audio/Plug-Ins/VST3/
cp -R "build/TonfangInstrument_artefacts/Release/AU/Tonfang Instrument.component" ~/Library/Audio/Plug-Ins/Components/
```

Standardmäßig wird ein Universal-Binary (Apple Silicon + Intel) gebaut. Schneller nur für deinen Mac:
`-DCMAKE_OSX_ARCHITECTURES=arm64`.

Wenn du fertige Builds aus GitHub Actions herunterlädst, entferne die Quarantäne, sonst blockiert macOS das Plugin:

```bash
xattr -cr ~/Library/Audio/Plug-Ins/VST3/Tonfang*.vst3 ~/Library/Audio/Plug-Ins/Components/Tonfang*.component
```

### Windows (Visual Studio 2022 mit „Desktopentwicklung mit C++“)

```powershell
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release --parallel
# Installieren (als Administrator):
xcopy /E /I build\Tonfang_artefacts\Release\VST3\Tonfang.vst3 "C:\Program Files\Common Files\VST3\Tonfang.vst3"
```

### Linux

```bash
sudo apt install libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev libx11-dev \
  libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libgl1-mesa-dev
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build
```

### Tests

```bash
cmake -B build -DTONFANG_BUILD_TESTS=ON && cmake --build build --config Release
./build/TonfangTest_artefacts/Release/TonfangTest                       # Erkennung mit Testsignalen
./build/TonfangHostTest_artefacts/Release/TonfangHostTest build/Tonfang_artefacts/Release/VST3/Tonfang.vst3
```

Die GitHub-Actions-Pipeline (`.github/workflows/build.yml`) baut macOS (VST3/AU/App, Universal), Windows und Linux,
führt beide Tests aus, prüft die AUs mit `auval` und stellt die fertigen Plugins als Download-Artefakte bereit.

## Aufbau des Codes

| Datei | Inhalt |
|---|---|
| `Source/PitchDetector.*` | YIN-Tonhöhenerkennung mit Anti-Aliasing und Dezimierung |
| `Source/VoiceTracker.*` | Gate, Onset/Offset, Quantisierung, Legato/Pitchbend, MPE, CC-Erzeugung |
| `Source/Scales.h` | Skalen und Tonart-Logik |
| `Source/Synth.*` | Monitor-Synth inkl. Effekte |
| `Source/Presets.*` | 40 Synth-Presets |
| `Source/VirtualMidiPort.*` | Virtueller MIDI-Ausgang (Lock-free FIFO + Sende-Thread) |
| `Source/Parameters.*` | Alle Parameter (IDs, Bereiche, Standardwerte) |
| `Source/PluginProcessor.*`, `Source/PluginEditor.*` | Plugin und Oberfläche |

## Lizenz-Hinweis

Tonfang nutzt das JUCE-Framework. Für private Nutzung und Open-Source-Projekte (AGPLv3) ist das kostenlos;
für einen kommerziellen Vertrieb ist eine JUCE-Lizenz nötig. VST ist eine Marke der Steinberg Media Technologies GmbH.
