#include "Parameters.h"
#include "Scales.h"

using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using API = juce::AudioParameterInt;
using Range = juce::NormalisableRange<float>;

namespace Choices
{
    juce::StringArray modes()       { return { "Noten (quantisiert)", "Legato-Glide (Theremin)" }; }
    juce::StringArray keys()        { return { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B/H" }; }
    juce::StringArray scales()
    {
        juce::StringArray s;
        for (auto& sc : allScales()) s.add (sc.name);
        return s;
    }
    juce::StringArray chords()      { return { "Aus (einstimmig)", "+ Oktave", "+ Quinte (Power)", "+ Quinte + Oktave",
                                               "Dur-Dreiklang", "Moll-Dreiklang", "Diatonischer Dreiklang",
                                               "Diatonischer Septakkord", "Sus4", "+ Terz unten (diatonisch)" }; }
    juce::StringArray velModes()    { return { "Fest", "Aus Lautstaerke" }; }
    juce::StringArray monitor()     { return { "Synth", "Stimme", "Synth + Stimme", "Stumm" }; }
    juce::StringArray waves()       { return { "Sinus", "Dreieck", "Saege", "Rechteck", "Puls", "SuperSaw", "Rauschen", "Aus" }; }
    juce::StringArray filterTypes() { return { "Tiefpass 12", "Tiefpass 24", "Bandpass", "Hochpass", "Aus" }; }
}

namespace
{
    juce::String fmt (float v, int dec, const char* unit)
    {
        return juce::String (v, dec) + unit;
    }

    auto unitFn (int dec, const char* unit)
    {
        return [dec, unit] (float v, int) { return fmt (v, dec, unit); };
    }

    auto msFn()
    {
        return [] (float v, int) { return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s"
                                                        : juce::String ((int) std::round (v)) + " ms"; };
    }

    auto pctFn()
    {
        return [] (float v, int) { return juce::String ((int) std::round (v * 100.0f)) + " %"; };
    }

    auto hzFn()
    {
        return [] (float v, int) { return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz"
                                                        : juce::String ((int) std::round (v)) + " Hz"; };
    }

    juce::String noteName (int n)
    {
        return juce::MidiMessage::getMidiNoteName (n, true, true, 3);
    }

    Range skewed (float lo, float hi, float centre)
    {
        Range r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }

    struct Builder
    {
        juce::AudioProcessorValueTreeState::ParameterLayout& layout;

        void f (const char* id, const char* name, Range r, float def,
                std::function<juce::String (float, int)> toStr = nullptr)
        {
            auto attr = juce::AudioParameterFloatAttributes();
            if (toStr) attr = attr.withStringFromValueFunction (toStr);
            layout.add (std::make_unique<APF> (juce::ParameterID { id, 1 }, name, r, def, attr));
        }
        void c (const char* id, const char* name, juce::StringArray items, int def)
        {
            layout.add (std::make_unique<APC> (juce::ParameterID { id, 1 }, name, items, def));
        }
        void b (const char* id, const char* name, bool def)
        {
            layout.add (std::make_unique<APB> (juce::ParameterID { id, 1 }, name, def));
        }
        void i (const char* id, const char* name, int lo, int hi, int def,
                std::function<juce::String (int, int)> toStr = nullptr)
        {
            auto attr = juce::AudioParameterIntAttributes();
            if (toStr) attr = attr.withStringFromValueFunction (toStr);
            layout.add (std::make_unique<API> (juce::ParameterID { id, 1 }, name, lo, hi, def, attr));
        }
    };
}

const juce::StringArray& synthParameterIds()
{
    static const juce::StringArray ids {
        PID::o1Wave, PID::o1Oct, PID::o1Level, PID::o2Wave, PID::o2Oct, PID::o2Semi, PID::o2Detune, PID::o2Level,
        PID::fmAmount, PID::pulseWidth, PID::superSpread, PID::subLevel, PID::noiseLevel,
        PID::fType, PID::fCutoff, PID::fReso, PID::fEnvAmt, PID::fKeyTrack, PID::fDrive,
        PID::aA, PID::aD, PID::aS, PID::aR, PID::fA, PID::fD, PID::fS, PID::fR,
        PID::sGlide, PID::sLegato, PID::lfoRate, PID::lfoVib, PID::lfoFilter, PID::lfoDelay,
        PID::levelFollow, PID::velToAmp, PID::chorusMix, PID::delayTime, PID::delayFb, PID::delayMix,
        PID::reverbSize, PID::reverbMix, PID::sMaster
    };
    return ids;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    Builder p { layout };

    // ---------------- Erkennung
    p.f (PID::inputGain,  "Eingangspegel", Range (-24.0f, 24.0f, 0.1f), 0.0f, unitFn (1, " dB"));
    p.f (PID::inputHpf,   "Trittschallfilter", skewed (20.0f, 400.0f, 80.0f), 60.0f, hzFn());
    p.f (PID::gate,       "Gate-Schwelle", Range (-80.0f, -6.0f, 0.1f), -45.0f, unitFn (1, " dB"));
    p.f (PID::gateHyst,   "Gate-Hysterese", Range (0.0f, 24.0f, 0.1f), 6.0f, unitFn (1, " dB"));
    p.f (PID::minFreq,    "Tiefster Ton", skewed (50.0f, 500.0f, 120.0f), 70.0f, hzFn());
    p.f (PID::maxFreq,    "Hoechster Ton", skewed (250.0f, 2000.0f, 900.0f), 1100.0f, hzFn());
    p.f (PID::sensitivity,"Empfindlichkeit", Range (0.0f, 1.0f, 0.01f), 0.6f, pctFn());
    p.f (PID::reaction,   "Ansprechzeit", skewed (0.0f, 150.0f, 30.0f), 18.0f, msFn());
    p.f (PID::releaseHold,"Ausklingzeit", skewed (5.0f, 400.0f, 60.0f), 30.0f, msFn());
    p.b (PID::accentRetrig,"Neuanschlag bei Akzent", true);
    p.f (PID::accentDb,   "Akzent-Empfindlichkeit", Range (3.0f, 24.0f, 0.1f), 10.0f, unitFn (1, " dB"));

    // ---------------- Noten & Skala
    p.c (PID::mode,  "Modus", Choices::modes(), 0);
    p.c (PID::key,   "Tonart", Choices::keys(), 0);
    p.c (PID::scale, "Skala", Choices::scales(), 0);
    p.f (PID::noteHyst,  "Noten-Hysterese", Range (0.0f, 50.0f, 1.0f), 20.0f, unitFn (0, " ct"));
    p.f (PID::minNoteMs, "Min. Notenwechsel", skewed (0.0f, 250.0f, 50.0f), 35.0f, msFn());
    p.i (PID::transpose, "Transponieren", -36, 36, 0, [] (int v, int) { return (v > 0 ? "+" : "") + juce::String (v) + " HT"; });
    p.f (PID::tuningA4,  "Stimmung A4", Range (415.0f, 466.0f, 0.1f), 440.0f, unitFn (1, " Hz"));
    p.i (PID::noteLow,   "Tiefste Note", 0, 127, 24,  [] (int v, int) { return noteName (v); });
    p.i (PID::noteHigh,  "Hoechste Note", 0, 127, 108, [] (int v, int) { return noteName (v); });
    p.c (PID::chord, "Akkord-Modus", Choices::chords(), 0);
    p.b (PID::fineBend, "Feinstimmung als Pitchbend", false);

    // ---------------- Legato / Glide / MPE
    p.i (PID::bendRange, "Pitchbend-Bereich", 1, 48, 12, [] (int v, int) { return "+/-" + juce::String (v) + " HT"; });
    p.f (PID::glideTime, "Glide-Glaettung", skewed (0.0f, 1000.0f, 80.0f), 25.0f, msFn());
    p.f (PID::glideSnap, "Zur Skala ziehen", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());
    p.b (PID::mpe, "MPE-Ausgabe", false);

    // ---------------- Ausdruck
    p.c (PID::velMode, "Anschlagsdynamik", Choices::velModes(), 1);
    p.i (PID::velFixed, "Feste Velocity", 1, 127, 100);
    p.f (PID::velMinDb, "Velocity leise bei", Range (-80.0f, -6.0f, 0.1f), -45.0f, unitFn (1, " dB"));
    p.f (PID::velMaxDb, "Velocity laut bei", Range (-40.0f, 0.0f, 0.1f), -8.0f, unitFn (1, " dB"));
    p.f (PID::velCurve, "Velocity-Kurve", Range (-1.0f, 1.0f, 0.01f), 0.0f, unitFn (2, ""));
    p.b (PID::ccLevelOn, "Lautstaerke -> CC", true);
    p.i (PID::ccLevelNum, "CC Lautstaerke", 0, 119, 11);
    p.i (PID::ccLevelMin, "CC Minimum", 0, 127, 0);
    p.i (PID::ccLevelMax, "CC Maximum", 0, 127, 127);
    p.f (PID::ccSmooth, "CC-Glaettung", skewed (0.0f, 500.0f, 60.0f), 30.0f, msFn());
    p.b (PID::ccBrightOn, "Klangfarbe -> CC", false);
    p.i (PID::ccBrightNum, "CC Klangfarbe", 0, 119, 74);
    p.b (PID::aftertouch, "Lautstaerke -> Aftertouch", false);

    // ---------------- MIDI & Monitor
    p.i (PID::midiChannel, "MIDI-Kanal", 1, 16, 1);
    p.b (PID::virtualPort, "Virtueller MIDI-Port", false);
    p.c (PID::monitor, "Abhoeren", Choices::monitor(), 0);
    p.f (PID::synthVol, "Synth-Pegel", Range (-60.0f, 6.0f, 0.1f), -6.0f, unitFn (1, " dB"));
    p.f (PID::dryVol,   "Stimm-Pegel", Range (-60.0f, 6.0f, 0.1f), -6.0f, unitFn (1, " dB"));

    // ---------------- Synth
    p.c (PID::o1Wave, "Osz 1 Welle", Choices::waves(), 2);
    p.i (PID::o1Oct,  "Osz 1 Oktave", -3, 3, 0);
    p.f (PID::o1Level,"Osz 1 Pegel", Range (0.0f, 1.0f, 0.01f), 0.8f, pctFn());
    p.c (PID::o2Wave, "Osz 2 Welle", Choices::waves(), 7);
    p.i (PID::o2Oct,  "Osz 2 Oktave", -3, 3, 0);
    p.i (PID::o2Semi, "Osz 2 Halbtoene", -12, 12, 0);
    p.f (PID::o2Detune,"Osz 2 Verstimmung", Range (-50.0f, 50.0f, 0.1f), 7.0f, unitFn (1, " ct"));
    p.f (PID::o2Level,"Osz 2 Pegel", Range (0.0f, 1.0f, 0.01f), 0.5f, pctFn());
    p.f (PID::fmAmount,"FM (Osz 2 -> 1)", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());
    p.f (PID::pulseWidth,"Pulsbreite", Range (0.05f, 0.95f, 0.01f), 0.5f, pctFn());
    p.f (PID::superSpread,"SuperSaw-Breite", Range (0.0f, 1.0f, 0.01f), 0.4f, pctFn());
    p.f (PID::subLevel,"Sub-Oszillator", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());
    p.f (PID::noiseLevel,"Rauschen", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());

    p.c (PID::fType,   "Filtertyp", Choices::filterTypes(), 0);
    p.f (PID::fCutoff, "Cutoff", skewed (20.0f, 20000.0f, 1200.0f), 4000.0f, hzFn());
    p.f (PID::fReso,   "Resonanz", Range (0.0f, 1.0f, 0.01f), 0.2f, pctFn());
    p.f (PID::fEnvAmt, "Filter-Huellkurve", Range (-1.0f, 1.0f, 0.01f), 0.2f, pctFn());
    p.f (PID::fKeyTrack,"Keytracking", Range (0.0f, 1.0f, 0.01f), 0.5f, pctFn());
    p.f (PID::fDrive,  "Drive", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());

    auto envRange = skewed (0.0f, 5000.0f, 300.0f);
    p.f (PID::aA, "Amp Attack",  envRange, 5.0f, msFn());
    p.f (PID::aD, "Amp Decay",   envRange, 200.0f, msFn());
    p.f (PID::aS, "Amp Sustain", Range (0.0f, 1.0f, 0.01f), 1.0f, pctFn());
    p.f (PID::aR, "Amp Release", envRange, 120.0f, msFn());
    p.f (PID::fA, "Filter Attack",  envRange, 5.0f, msFn());
    p.f (PID::fD, "Filter Decay",   envRange, 300.0f, msFn());
    p.f (PID::fS, "Filter Sustain", Range (0.0f, 1.0f, 0.01f), 0.5f, pctFn());
    p.f (PID::fR, "Filter Release", envRange, 200.0f, msFn());

    p.f (PID::sGlide, "Portamento", skewed (0.0f, 1000.0f, 100.0f), 0.0f, msFn());
    p.b (PID::sLegato, "Synth-Legato", true);
    p.f (PID::lfoRate, "LFO-Rate", skewed (0.05f, 20.0f, 5.0f), 5.5f, unitFn (2, " Hz"));
    p.f (PID::lfoVib,  "Vibrato", Range (0.0f, 100.0f, 0.1f), 0.0f, unitFn (0, " ct"));
    p.f (PID::lfoFilter,"LFO -> Filter", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());
    p.f (PID::lfoDelay,"LFO-Einblendung", skewed (0.0f, 3000.0f, 400.0f), 300.0f, msFn());
    p.f (PID::levelFollow,"Stimm-Dynamik folgen", Range (0.0f, 1.0f, 0.01f), 0.5f, pctFn());
    p.f (PID::velToAmp,"Velocity -> Pegel", Range (0.0f, 1.0f, 0.01f), 0.3f, pctFn());

    p.f (PID::chorusMix, "Chorus", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());
    p.f (PID::delayTime, "Delay-Zeit", skewed (10.0f, 1500.0f, 350.0f), 375.0f, msFn());
    p.f (PID::delayFb,   "Delay-Feedback", Range (0.0f, 0.95f, 0.01f), 0.35f, pctFn());
    p.f (PID::delayMix,  "Delay-Mix", Range (0.0f, 1.0f, 0.01f), 0.0f, pctFn());
    p.f (PID::reverbSize,"Hall-Groesse", Range (0.0f, 1.0f, 0.01f), 0.6f, pctFn());
    p.f (PID::reverbMix, "Hall-Mix", Range (0.0f, 1.0f, 0.01f), 0.15f, pctFn());
    p.f (PID::sMaster,   "Synth-Master", Range (-30.0f, 6.0f, 0.1f), -3.0f, unitFn (1, " dB"));

    return layout;
}
