#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include "PitchDetector.h"
#include "Scales.h"

// Everything the tracker needs from the parameter tree, read once per block.
struct TrackerSettings
{
    float inputGainDb = 0, hpfHz = 60, gateDb = -45, gateHystDb = 6;
    float minHz = 70, maxHz = 1100, sensitivity = 0.6f;
    float reactionMs = 18, releaseMs = 30;
    bool  accentRetrig = true; float accentDb = 10;

    int   mode = 0;            // 0 = notes, 1 = legato glide
    int   key = 0, scale = 0;
    float noteHystCents = 20, minNoteMs = 35;
    int   transpose = 0; float tuningA4 = 440;
    int   noteLow = 24, noteHigh = 108;
    int   chord = 0;
    bool  fineBend = false;

    int   bendRange = 12; float glideMs = 25, glideSnap = 0; bool mpe = false;

    int   velMode = 1, velFixed = 100; float velMinDb = -45, velMaxDb = -8, velCurve = 0;
    bool  ccLevelOn = true; int ccLevelNum = 11, ccLevelMin = 0, ccLevelMax = 127; float ccSmoothMs = 30;
    bool  ccBrightOn = false; int ccBrightNum = 74;
    bool  aftertouch = false;

    int   channel = 1;
};

// Performance events for the internal synth (independent of MIDI encoding,
// so the monitor synth glides perfectly smoothly).
struct PerfEvent
{
    enum Type { NoteOn, NoteOff, Pitch, Level } type;
    int offset;
    float pitch;        // base pitch (fractional MIDI)
    float value;        // velocity 0..1 (NoteOn) or level 0..1 (Level)
    std::array<float, 4> intervals;
    int numIntervals;
    bool retrigger;
};

class MidiSink
{
public:
    virtual ~MidiSink() = default;
    virtual void emit (const juce::MidiMessage& m, int sampleOffset) = 0;
};

class VoiceTracker
{
public:
    void prepare (double sampleRate);
    void reset();

    // Process a block of mono input. Emits MIDI through `sink` and synth
    // events into `perf` (which is cleared by the caller).
    void process (const float* input, int numSamples, const TrackerSettings& s,
                  MidiSink& sink, std::vector<PerfEvent>& perf);

    // Immediately end all notes (e.g. on mode change or transport stop)
    void allNotesOff (MidiSink& sink, std::vector<PerfEvent>& perf, int offset);

    // Noise floor calibration: listen for `seconds`, then report result.
    void startCalibration (double seconds);
    bool isCalibrating() const { return calibSamplesLeft.load() > 0; }

    // ---- Telemetry for the UI (written on audio thread, read on UI thread)
    std::atomic<float> uiFrequency { 0 }, uiPitch { -1 }, uiConfidence { 0 }, uiLevelDb { -100 };
    std::atomic<int>   uiNote { -1 };
    std::atomic<bool>  uiGateOpen { false };
    std::atomic<float> uiCalibResultDb { 1.0f }; // > 0 means "no new result"

    static constexpr int historySize = 1024;
    struct HistoryPoint { float pitch; float outPitch; int note; float level; };
    std::array<HistoryPoint, historySize> history {};
    std::atomic<int> historyWrite { 0 };

private:
    void analysisStep (int offset, const TrackerSettings& s, MidiSink& sink, std::vector<PerfEvent>& perf);
    void startNote (int offset, const TrackerSettings& s, float pitch, MidiSink& sink, std::vector<PerfEvent>& perf);
    void stopNote (int offset, const TrackerSettings& s, MidiSink& sink, std::vector<PerfEvent>& perf);
    void changeNotes (int offset, const TrackerSettings& s, int newBase, int velocity, float bendSemis, MidiSink& sink);
    void sendAllOff (int offset, MidiSink& sink);
    void sendBend (int offset, int channel, float semis, int range, MidiSink& sink);
    void sendControllers (int offset, const TrackerSettings& s, float levelDb, MidiSink& sink);
    void sendConfig (int offset, const TrackerSettings& s, MidiSink& sink);
    int  computeChord (const TrackerSettings& s, int base, int* notesOut, float* intervalsOut) const;
    int  clampToRange (int note, const TrackerSettings& s) const;
    int  velocityFromLevel (const TrackerSettings& s, float db) const;
    float pitchFromFreq (float hz, const TrackerSettings& s) const;
    void pushPerf (std::vector<PerfEvent>& perf, const PerfEvent& e);

    double sr = 48000.0;
    PitchDetector detector;
    Biquad hpf, brightHp;
    float lastHpfHz = -1, lastMinHz = -1, lastMaxHz = -1;

    // envelopes (linear)
    float envFast = 0, envSlow = 0, envBright = 0, envTotal = 0;
    float atkFast = 0, relFast = 0, coefSlow = 0, coefBright = 0;

    // state machine
    enum class State { Idle, Pending, Active } state = State::Idle;
    double hopMs = 4.0;
    float pendingMs = 0, pendingPitch = 0, peakDbSinceOpen = -100;
    float dipDb = -100, gateClosedMs = 0, unvoicedMs = 0, sinceOnsetMs = 1000;
    float lastVoicedPitch = 60;
    std::array<float, 5> medianBuf {}; int medianCount = 0, medianPos = 0;

    // active note data
    int baseNote = -1;                 // note actually sent (after range clamp)
    int quantNote = -1;                // quantised note before range clamp (notes mode)
    int octaveShift = 0;               // range clamp shift (legato mode)
    int numActive = 0;
    std::array<int, 4> activeNotes {};
    std::array<int, 4> activeChannels {};
    std::array<float, 4> activeIntervals {};
    int changeCandidate = -1; float changeMs = 0;
    float outPitch = 60;               // glide-smoothed output pitch
    int lastBendValue = 8192;
    std::array<int, 17> lastChannelBend {};
    int noteVelocity = 100;
    int mpeNextChannel = 2;

    // CC state
    float ccLevelSmoothed = 0, ccBrightSmoothed = 0;
    int lastCcLevel = -1, lastCcBright = -1, lastAftertouch = -1;

    // config tracking
    bool configSent = false;
    int lastMode = -1, lastChannel = -1, lastBendRange = -1, lastChord = -1, lastKey = -1, lastScale = -1;
    bool lastMpe = false;

    ScaleMask mask;
    std::atomic<int> calibSamplesLeft { 0 };
    float calibPeakDb = -120;
};
