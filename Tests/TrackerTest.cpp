// Offline test: synthetic "voice" through the tracker, prints MIDI output.
#include <juce_audio_basics/juce_audio_basics.h>
#include "VoiceTracker.h"
#include <cstdio>
#include <cmath>

struct PrintSink : MidiSink
{
    double blockStart = 0, sr = 48000; int notes = 0, offs = 0, bends = 0, ccs = 0; bool verbose = true;
    void emit (const juce::MidiMessage& m, int off) override
    {
        const double t = (blockStart + off) / sr * 1000.0;
        if (m.isNoteOn())  { ++notes; if (verbose) std::printf ("%8.1f ms  NOTE ON  %-4s (%d) vel %d ch %d\n", t, m.getMidiNoteName (m.getNoteNumber(), true, true, 4).toRawUTF8(), m.getNoteNumber(), m.getVelocity(), m.getChannel()); }
        else if (m.isNoteOff()) { ++offs; if (verbose) std::printf ("%8.1f ms  NOTE OFF %-4s ch %d\n", t, m.getMidiNoteName (m.getNoteNumber(), true, true, 4).toRawUTF8(), m.getChannel()); }
        else if (m.isPitchWheel()) ++bends;
        else if (m.isController()) ++ccs;
    }
};

// harmonic-rich voice-like signal with vibrato and breath noise
static void voice (std::vector<float>& out, double sr, double secs, double hzStart, double hzEnd, float amp, double& phase, juce::Random& rng)
{
    const int n = (int) (secs * sr);
    for (int i = 0; i < n; ++i)
    {
        const double t = (double) i / n;
        const double hz = hzStart * std::pow (hzEnd / hzStart, t) * (1.0 + 0.004 * std::sin (2 * juce::MathConstants<double>::pi * 5.5 * i / sr));
        phase += hz / sr;
        float s = 0;
        for (int h = 1; h <= 12; ++h) s += (float) (std::sin (2 * juce::MathConstants<double>::pi * h * phase) / (h * (h < 4 ? 1.0 : 1.6)));
        const float env = (float) std::min (1.0, std::min (i / (0.02 * sr), (n - i) / (0.02 * sr)));
        out.push_back (amp * env * s * 0.4f + (rng.nextFloat() - 0.5f) * 0.002f);
    }
}
static void silence (std::vector<float>& out, double sr, double secs, juce::Random& rng)
{
    for (int i = 0; i < (int) (secs * sr); ++i) out.push_back ((rng.nextFloat() - 0.5f) * 0.002f);
}
static double hz (double midi) { return 440.0 * std::pow (2.0, (midi - 69) / 12.0); }

static void run (const char* title, TrackerSettings s, const std::vector<float>& sig, double sr, bool verbose = true)
{
    std::printf ("\n=== %s ===\n", title);
    VoiceTracker tr; tr.prepare (sr);
    PrintSink sink; sink.sr = sr; sink.verbose = verbose;
    std::vector<PerfEvent> perf; perf.reserve (2048);
    const int block = 256;
    for (size_t pos = 0; pos < sig.size(); pos += block)
    {
        perf.clear();
        sink.blockStart = (double) pos;
        tr.process (sig.data() + pos, (int) std::min<size_t> (block, sig.size() - pos), s, sink, perf);
    }
    std::printf ("-> %d note-ons, %d note-offs, %d pitchbends, %d CCs\n", sink.notes, sink.offs, sink.bends, sink.ccs);
}

int main()
{
    juce::Random rng (42);
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        std::vector<float> sig; double ph = 0;
        silence (sig, sr, 0.3, rng);
        voice (sig, sr, 0.6, hz (60), hz (60), 0.5f, ph, rng);          // C4
        silence (sig, sr, 0.25, rng);
        voice (sig, sr, 0.5, hz (65 - 0.3), hz (65 - 0.3), 0.5f, ph, rng); // F4, 30 cents flat
        silence (sig, sr, 0.25, rng);
        voice (sig, sr, 0.4, hz (45), hz (45), 0.6f, ph, rng);          // A2 (low male)
        silence (sig, sr, 0.25, rng);
        voice (sig, sr, 0.4, hz (61.4), hz (61.4), 0.5f, ph, rng);      // between C#4 and D4 -> D in C major
        silence (sig, sr, 0.25, rng);
        voice (sig, sr, 1.2, hz (57), hz (69), 0.5f, ph, rng);          // glide A3 -> A4
        silence (sig, sr, 0.4, rng);

        // "da-da-da": same pitch, level dips by ~20 dB between syllables
        {
            std::vector<float> d; double ph2 = 0; silence (d, sr, 0.2, rng);
            for (int k = 0; k < 4; ++k)
            {
                std::vector<float> syl; voice (syl, sr, 0.25, hz (62), hz (62), 0.5f, ph2, rng);
                for (auto v : syl) d.push_back (v);
                std::vector<float> dip; voice (dip, sr, 0.05, hz (62), hz (62), 0.05f, ph2, rng);
                for (auto v : dip) d.push_back (v);
            }
            silence (d, sr, 0.3, rng);
            if (sr == 48000.0) { TrackerSettings s2; run ("Akzente da-da-da (4 Noten erwartet)", s2, d, sr); }
        }
        char t[128];
        TrackerSettings s; s.scale = 0;
        std::snprintf (t, sizeof t, "Noten chromatisch @ %.0f Hz", sr);
        run (t, s, sig, sr, sr == 48000.0);
        if (sr == 48000.0)
        {
            s.scale = 1; run ("Noten C-Dur (C#/D-Ton -> D erwartet)", s, sig, sr);
            s.scale = 0; s.chord = 4; run ("Akkord Dur-Dreiklang", s, sig, sr, false);
            s.chord = 0; s.mode = 1; run ("Legato-Glide", s, sig, sr);
            s.mpe = true; run ("Legato-Glide MPE", s, sig, sr, false);
        }
    }
    return 0;
}
