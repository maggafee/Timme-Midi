#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include "VoiceTracker.h"

struct SynthParams
{
    int o1Wave = 2, o1Oct = 0; float o1Level = 0.8f;
    int o2Wave = 7, o2Oct = 0, o2Semi = 0; float o2Detune = 7, o2Level = 0.5f;
    float fm = 0, pw = 0.5f, spread = 0.4f, sub = 0, noise = 0;
    int fType = 0; float cutoff = 4000, reso = 0.2f, envAmt = 0.2f, keyTrack = 0.5f, drive = 0;
    float aA = 5, aD = 200, aS = 1, aR = 120;
    float fA = 5, fD = 300, fS = 0.5f, fR = 200;
    float glideMs = 0; bool legato = true;
    float lfoRate = 5.5f, lfoVib = 0, lfoFilter = 0, lfoDelayMs = 300;
    float levelFollow = 0.5f, velToAmp = 0.3f;
    float chorusMix = 0, delayMs = 375, delayFb = 0.35f, delayMix = 0, reverbSize = 0.6f, reverbMix = 0.15f;
    float masterDb = -3;
};

// Small monophonic (with up to 4 chord lanes) synth for monitoring.
class Synth
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void render (float* left, float* right, int numSamples,
                 const std::vector<PerfEvent>& events, const SynthParams& p);

private:
    struct Env
    {
        enum Stage { Off, Attack, Decay, Sustain, Release } stage = Off;
        float value = 0;
        void gateOn()  { stage = Attack; }
        void gateOff() { if (stage != Off) stage = Release; }
        float next (float aInc, float dCoef, float s, float rCoef);
    };

    struct Svf
    {
        float ic1 = 0, ic2 = 0;
        void reset() { ic1 = ic2 = 0; }
        // returns lp, bp, hp through refs
        inline void process (float x, float g, float k, float& lp, float& bp, float& hp)
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + g * a1 * v3;
            const float v2 = ic2 + g * v1;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            lp = v2; bp = v1; hp = x - k * v1 - v2;
        }
    };

    struct Lane
    {
        std::array<double, 7> superPhase {};
        double phase1 = 0, phase2 = 0, phaseSub = 0;
        Svf f1, f2;
        float g = 0.1f, k = 1.4f;
    };

    float oscillator (int wave, double& phase, double inc, float pw, float pm = 0.0f);
    void handleEvent (const PerfEvent& e, const SynthParams& p);

    double sr = 48000.0;
    std::array<Lane, 4> lanes;
    std::array<float, 4> intervals {};
    int numLanes = 1;

    Env amp, fenv;
    float targetPitch = 60, currentPitch = 60;
    float velocity = 0.8f;
    float voiceLevelTarget = 0, voiceLevel = 0;
    bool gate = false;
    double lfoPhase = 0;
    float sinceNoteOnSec = 0;
    juce::Random rng;
    int filterCounter = 0;

    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    std::vector<float> delayL, delayR;
    int delayWrite = 0;
    float delaySmoothed = 375;
    juce::AudioBuffer<float> wetBuffer;
};
