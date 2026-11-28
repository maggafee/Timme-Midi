# Tonfang – Anleitung (Ableton Live & Logic Pro)

Tonfang macht aus deiner Stimme MIDI-Noten. Du singst, summst oder pfeifst – und auf einer MIDI-Spur
spielt ein beliebiges Instrument genau diese Töne, so lange du sie hältst.

> **Wichtig: Kopfhörer benutzen.** Kommt der Synth aus den Lautsprechern zurück ins Mikrofon,
> erkennt Tonfang ihn als „Gesang“ und es entstehen Geisternoten.

---

## 1. Schnellstart (gilt für jede DAW)

1. Tonfang auf eine **Audiospur** legen, deren Eingang dein Mikrofon ist, und das Mithören einschalten.
2. **„Gate kalibrieren“** klicken und 2 Sekunden still sein. Tonfang misst das Grundrauschen und setzt das Gate knapp darüber.
3. Singen. Oben links siehst du die erkannte Note, rechts die Tonhöhenkurve
   (grün = gesungen, orange = gesendete MIDI-Note).
4. Oben **Modus**, **Tonart** und **Skala** wählen:
   - *Noten (quantisiert)*: klare Einzeltöne, Abweichungen springen auf den nächsten (Skalen-)Ton.
   - *Legato-Glide (Theremin)*: stufenlose Tonhöhe per Pitchbend.
5. MIDI an eine Instrumentenspur leiten (siehe Ableton bzw. Logic unten).

Tonfang benennt Noten wie Ableton und Logic: **MIDI-Note 60 = C3**.

---

## 2. Ableton Live

Ableton leitet MIDI nur von Plugins weiter, die auf einer **MIDI-Spur** liegen. Ein Effekt auf einer
Audiospur kann sein MIDI also nicht direkt an eine andere Spur schicken. Darum gibt es drei Wege:

### Weg A – Mac: virtueller MIDI-Port (empfohlen, am einfachsten)

1. **Audiospur** anlegen → *Audio From*: dein Mikrofon → Monitor auf **In**.
2. **Tonfang** (Audio-Effekt) auf diese Spur ziehen.
3. In Tonfang → Tab **MIDI & Abhören** → **Virtueller MIDI-Port** einschalten.
   Unten rechts steht dann *Virtueller MIDI-Port aktiv: „Tonfang MIDI“*.
4. Ableton → *Einstellungen → Link, Tempo & MIDI*: beim Eingang **Tonfang MIDI** die Spalte **Spur** einschalten.
5. **MIDI-Spur** mit einem Instrument (z. B. Wavetable, Operator) anlegen → *MIDI From*: **Tonfang MIDI** →
   Monitor **In** (oder Spur scharf schalten).
6. In Tonfang *Abhören* auf **Stumm** stellen, damit du nur das Ableton-Instrument hörst.
7. Auf der MIDI-Spur aufnehmen – fertig.

### Weg B – Windows & Mac: „Tonfang Instrument“ mit Sidechain

1. **Audiospur 1**: *Audio From* = Mikrofon, Monitor **In**. *Audio To* kannst du auf *Sends Only* stellen.
2. **MIDI-Spur 2**: das Plugin **Tonfang Instrument** laden.
   Im Gerätekopf das **Sidechain**-Feld aufklappen → Audio From = **Audiospur 1**.
3. **MIDI-Spur 3** mit deinem Instrument: *MIDI From* = **Spur 2**, darunter **Tonfang Instrument** wählen,
   Monitor **In**.
4. Auf Spur 3 aufnehmen. Tonfang-Synth auf Spur 2 auf *Stumm* stellen, wenn du ihn nicht hören willst.

> Das Sidechain-Feld für VST3-Instrumente hängt von deiner Live-Version ab (Live 11/12). Getestet ist das
> Plugin in einem eigenen Test-Host, aber noch nicht in Ableton selbst. Wenn kein Sidechain-Feld erscheint, nimm Weg A oder C.

### Weg C – Windows: Standalone-App + loopMIDI (geht immer)

1. [loopMIDI](https://www.tobias-erichsen.de/software/loopmidi.html) installieren und einen Port „Tonfang“ anlegen.
2. **Tonfang.exe** (Standalone) starten → *Options → Audio/MIDI Settings*:
   Eingang = Mikrofon, **MIDI-Ausgang = loopMIDI-Port „Tonfang“**.
   Den Haken **„Mute audio input“** entfernen, sonst hört Tonfang nichts.
3. In Ableton beim Eingang *Tonfang* die Spalte **Spur** einschalten, MIDI-Spur → *MIDI From* = Tonfang.

---

## 3. Logic Pro

Logic nimmt kein MIDI von Audio-Effekten auf. Tonfang schickt seine Noten deshalb über einen
**virtuellen MIDI-Port**, den Logic wie ein angeschlossenes Keyboard sieht.

1. **Audiospur** anlegen → Eingang = Mikrofon → **Eingangsmonitoring (I)** einschalten.
2. Im Audio-FX-Slot: *Audio Units → Tonfang Audio → Tonfang*.
3. In Tonfang → Tab **MIDI & Abhören** → **Virtueller MIDI-Port** einschalten.
4. **Software-Instrument-Spur** anlegen (z. B. Retro Synth, Alchemy, Sampler) und **aufnahmebereit (R)** schalten.
   Logic hört standardmäßig auf alle MIDI-Eingänge, also auch auf „Tonfang MIDI“.
5. Tonfang *Abhören* auf **Stumm** stellen und auf der Instrumentenspur aufnehmen.

Falls keine Noten ankommen: *Logic Pro → Einstellungen → MIDI → Eingänge* öffnen und prüfen, ob **Tonfang MIDI** aktiviert ist.

Statt des Plugins kannst du auch die **Tonfang-App** (Standalone) benutzen; der virtuelle Port funktioniert dort genauso.
Auch dort in *Options → Audio/MIDI Settings* den Haken „Mute audio input“ entfernen.

---

## 4. Theremin-Modus (Legato-Glide) richtig einstellen

Im Legato-Modus schickt Tonfang eine Note und bewegt dann den **Pitchbend**. Damit das nahtlos klingt:

- Den **Pitchbend-Bereich** im Ziel-Instrument auf denselben Wert stellen wie in Tonfang
  (Tab *Legato & MPE*, Standard **±12 Halbtöne**). Bei Logic Retro Synth/Alchemy und Ableton Wavetable/Operator
  findest du das in den Instrument-Einstellungen.
- Das Ziel-Instrument **monophon / Legato** stellen, mit etwas Glide. Wird der Bend-Bereich überschritten,
  übergibt Tonfang an eine neue Note und überlappt sie kurz. Mit Legato hört man dabei keinen Neuanschlag.
- **Glide-Glättung** (25 ms) macht die Kurve weicher, **Zur Skala ziehen** zieht die Tonhöhe zur Tonart hin
  (0 % = freies Theremin, 100 % = gleitet von Skalenton zu Skalenton).
- **MPE**: Für MPE-Instrumente (Alchemy, Wavetable, Vital, Surge …) *MPE-Ausgabe* einschalten und
  den Pitchbend-Bereich auf **48** stellen (MPE-Standard).
- Der eingebaute Synth folgt der Stimme ohnehin stufenlos. Probier das Preset **Theremin**.

---

## 5. Alle Einstellungen

### Erkennung
| Regler | Bedeutung | Tipp |
|---|---|---|
| Eingangspegel | Verstärkung vor der Erkennung | Bei leisem Mikro anheben |
| Trittschallfilter | Hochpass gegen Rumpeln | 60–100 Hz |
| Gate-Schwelle | Ab diesem Pegel beginnt eine Note | Mit „Gate kalibrieren“ setzen |
| Gate-Hysterese | So viel leiser muss es werden, damit die Note endet | Verhindert Flattern |
| Tiefster / Höchster Ton | Suchbereich der Tonhöhe | **Tiefsten Ton höher stellen = weniger Latenz** (z. B. 150 Hz für hohe Stimmen) |
| Empfindlichkeit | Wie „unsauber“ ein Ton sein darf, um erkannt zu werden | Höher bei rauer Stimme, niedriger gegen Fehlnoten |
| Ansprechzeit | So lange muss ein Ton stabil sein, bevor die Note startet | 10–30 ms |
| Ausklingzeit | So lange wird nach Stille gewartet, bevor die Note endet | Länger = weniger Abbrüche |
| Neuanschlag bei Akzent | „da-da-da“ auf gleicher Tonhöhe ergibt einzelne Noten | Nur im Noten-Modus |
| Akzent-Empfindlichkeit | So viel dB Lautstärkesprung löst einen Neuanschlag aus | |

### Noten & Skala
| Regler | Bedeutung |
|---|---|
| Modus | Noten (quantisiert) oder Legato-Glide (Theremin) |
| Tonart / Skala | 20 Skalen; Töne außerhalb springen zum nächsten Skalenton |
| Akkord-Modus | Spielt zur gesungenen Note Oktave, Quinte, Dur/Moll oder passende (diatonische) Akkorde |
| Noten-Hysterese | So weit (in Cent) musst du über die Mitte zwischen zwei Tönen hinaus, damit gewechselt wird |
| Min. Notenwechsel | So lange muss ein neuer Ton anliegen, bevor gewechselt wird |
| Feinstimmung als Pitchbend | Sendet im Noten-Modus zusätzlich die genaue Abweichung als Pitchbend |
| Transponieren | ±36 Halbtöne, z. B. +12 für Lead-Sounds oder −12 für Bass |
| Stimmung A4 | 415–466 Hz |
| Tiefste / Höchste Note | Ausgabe wird oktavweise in diesen Bereich verschoben |

### Ausdruck
| Regler | Bedeutung |
|---|---|
| Anschlagsdynamik | Fest oder aus der Lautstärke beim Einsatz |
| Velocity leise/laut bei, Kurve | Welcher Pegel Velocity 1 bzw. 127 ergibt |
| Lautstärke → CC | Sendet deine Lautstärke laufend als CC (Standard CC11 = Expression; CC1 = Modwheel, CC7 = Volume) |
| Klangfarbe → CC | Helle Vokale („i“, „e“) ergeben hohe Werte, dunkle („o“, „u“) niedrige. Standard CC74 (Filter in vielen Synths) |
| Lautstärke → Aftertouch | Lautstärke als Channel-Pressure |
| CC-Glättung | Macht die Controller-Kurven ruhiger |

### MIDI & Abhören
| Regler | Bedeutung |
|---|---|
| MIDI-Kanal | Ausgabekanal (bei MPE ignoriert) |
| Virtueller MIDI-Port | „Tonfang MIDI“ für Logic/Ableton (macOS) |
| Abhören | Synth, Stimme, beides oder stumm |

### Synth
2 Oszillatoren, FM, Sub, Rauschen, Filter mit Drive, 2 Hüllkurven, LFO (Vibrato/Filter, mit Einblendung),
Portamento, **Stimm-Dynamik folgen** (der Synth wird lauter und leiser wie deine Stimme), Chorus, Delay, Hall.
40 Presets in den Gruppen Lead, Bass, Pad, Keys, Instrument und Spezial. Mit **<** und **>** blätterst du durch.
**Speichern/Laden** sichert alle Einstellungen als `.tonfang`-Datei.

---

## 6. Tipps & Fehlerbehebung

- **Kleiner Audiopuffer** (64 oder 128 Samples) senkt die Gesamtlatenz.
- **Tonfang erkennt Oktaven falsch**: *Tiefster Ton* knapp unter deine tiefste Note stellen, *Empfindlichkeit* etwas senken.
- **Noten brechen ab**: *Ausklingzeit* erhöhen oder *Gate-Schwelle* senken.
- **Geisternoten bei Stille**: Gate kalibrieren, Kopfhörer benutzen, *Trittschallfilter* erhöhen.
- **Noten flattern zwischen zwei Tönen**: *Noten-Hysterese* und *Min. Notenwechsel* erhöhen oder eine Skala wählen.
- **macOS blockiert das Plugin** (aus dem Internet geladen): im Terminal
  `xattr -cr ~/Library/Audio/Plug-Ins/VST3/Tonfang*.vst3 ~/Library/Audio/Plug-Ins/Components/Tonfang*.component`
- **Logic findet das AU nicht**: Logic → *Plug-in-Manager* → „Erneut prüfen“.
- **Standalone hört nichts**: In *Options → Audio/MIDI Settings* den Haken „Mute audio input“ entfernen und das richtige Mikrofon wählen.
