#include "Synth.h"
#include <cmath>

namespace
{
    constexpr double twoPi = 6.283185307179586;

    inline float polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt;               return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }

    inline double midiToHz (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

    inline float msToInc (double sr, float ms) { return ms <= 0.5f ? 1.0f : (float) (1.0 / (sr * ms * 0.001)); }
    inline float msToCoef (double sr, float ms) { return ms <= 0.5f ? 0.0f : (float) std::exp (-4.6 / (sr * ms * 0.001)); }

    constexpr float superDetune[7] = { -1.0f, -0.62f, -0.3f, 0.0f, 0.28f, 0.6f, 0.97f };
}

float Synth::Env::next (float aInc, float dCoef, float s, float rCoef)
{
    switch (stage)
    {
        case Attack:
            value += aInc;
            if (value >= 1.0f) { value = 1.0f; stage = Decay; }
            break;
        case Decay:
            value = s + (value - s) * dCoef;
            if (std::abs (value - s) < 1.0e-4f) { value = s; stage = Sustain; }
            break;
        case Sustain: value = s; break;
        case Release:
            value *= rCoef;
            if (value < 1.0e-5f) { value = 0; stage = Off; }
            break;
        case Off: default: value = 0; break;
    }
    return value;
}

void Synth::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 2 };
    chorus.prepare (spec);
    chorus.setRate (0.6f);
    chorus.setDepth (0.35f);
    chorus.setCentreDelay (9.0f);
    chorus.setFeedback (0.0f);
    reverb.setSampleRate (sr);
    delayL.assign ((size_t) (sr * 2.0) + 4, 0.0f);
    delayR.assign ((size_t) (sr * 2.0) + 4, 0.0f);
    wetBuffer.setSize (2, maxBlock);
    for (auto& l : lanes)
        for (size_t i = 0; i < l.superPhase.size(); ++i)
            l.superPhase[i] = rng.nextDouble();
    reset();
}

void Synth::reset()
{
    amp = {}; fenv = {};
    gate = false;
    for (auto& l : lanes) { l.f1.reset(); l.f2.reset(); }
    chorus.reset();
    reverb.reset();
    std::fill (delayL.begin(), delayL.end(), 0.0f);
    std::fill (delayR.begin(), delayR.end(), 0.0f);
    voiceLevel = voiceLevelTarget = 0;
}

float Synth::oscillator (int wave, double& phase, double inc, float pw, float pm)
{
    double t = phase + pm;
    t -= std::floor (t);
    float y = 0.0f;
    switch (wave)
    {
        case 0: y = (float) std::sin (twoPi * t); break;                                   // sine
        case 1: y = (float) (t < 0.5 ? 4.0 * t - 1.0 : 3.0 - 4.0 * t); break;               // triangle
        case 2: y = (float) (2.0 * t - 1.0) - polyBlep (t, inc); break;                     // saw
        case 3: case 4:                                                                    // square / pulse
        {
            const double w = wave == 3 ? 0.5 : (double) pw;
            y = t < w ? 1.0f : -1.0f;
            y += polyBlep (t, inc);
            double t2 = t + (1.0 - w); t2 -= std::floor (t2);
            y -= polyBlep (t2, inc);
            break;
        }
        case 6: y = rng.nextFloat() * 2.0f - 1.0f; break;                                  // noise
        default: y = 0.0f; break;
    }
    phase += inc;
    if (phase >= 1.0) phase -= 1.0;
    return y;
}

void Synth::handleEvent (const PerfEvent& e, const SynthParams& p)
{
    switch (e.type)
    {
        case PerfEvent::NoteOn:
        {
            const bool wasOn = gate && amp.stage != Env::Off && amp.stage != Env::Release;
            targetPitch = e.pitch;
            if (! wasOn && p.glideMs <= 0.5f) currentPitch = e.pitch;
            if (! wasOn && amp.stage == Env::Off) currentPitch = e.pitch;   // no glide from silence
            numLanes = std::max (1, e.numIntervals);
            for (int i = 0; i < 4; ++i) intervals[(size_t) i] = i < e.numIntervals ? e.intervals[(size_t) i] : 0.0f;
            velocity = e.value;
            if (! wasOn || e.retrigger || ! p.legato)
            {
                amp.gateOn(); fenv.gateOn();
                if (! wasOn) sinceNoteOnSec = 0;
            }
            gate = true;
            break;
        }
        case PerfEvent::NoteOff:
            amp.gateOff(); fenv.gateOff();
            gate = false;
            break;
        case PerfEvent::Pitch:
            targetPitch = e.pitch;
            break;
        case PerfEvent::Level:
            voiceLevelTarget = e.value;
            break;
    }
}

void Synth::render (float* left, float* right, int numSamples,
                    const std::vector<PerfEvent>& events, const SynthParams& p)
{
    const float aInc = msToInc (sr, p.aA), dCoef = msToCoef (sr, p.aD), rCoef = msToCoef (sr, p.aR);
    const float faInc = msToInc (sr, p.fA), fdCoef = msToCoef (sr, p.fD), frCoef = msToCoef (sr, p.fR);
    const float glideCoef = p.glideMs <= 0.5f ? 0.0f : (float) std::exp (-1.0 / (sr * p.glideMs * 0.001 * 0.33));
    const float levelCoef = (float) std::exp (-1.0 / (sr * 0.012));
    const double lfoInc = p.lfoRate / sr;
    const float o2Shift = (float) (p.o2Oct * 12 + p.o2Semi) + p.o2Detune * 0.01f;
    const float k = 2.0f - 1.96f * std::clamp (p.reso, 0.0f, 1.0f);
    const float driveGain = 1.0f + p.drive * 6.0f;
    const float driveNorm = 1.0f / std::tanh (driveGain);
    const float master = juce::Decibels::decibelsToGain (p.masterDb);
    const float inv = 1.0f / (float) sr;

    size_t ev = 0;
    for (int i = 0; i < numSamples; ++i)
    {
        while (ev < events.size() && events[ev].offset <= i)
            handleEvent (events[ev++], p);

        // glide + level smoothing
        currentPitch = glideCoef * currentPitch + (1.0f - glideCoef) * targetPitch;
        voiceLevel = levelCoef * voiceLevel + (1.0f - levelCoef) * voiceLevelTarget;

        const float envA = amp.next (aInc, dCoef, p.aS, rCoef);
        const float envF = fenv.next (faInc, fdCoef, p.fS, frCoef);
        if (amp.stage == Env::Off)
        {
            left[i] = right[i] = 0.0f;
            continue;
        }

        // LFO with fade-in
        const float lfo = (float) std::sin (twoPi * lfoPhase);
        lfoPhase += lfoInc; if (lfoPhase >= 1.0) lfoPhase -= 1.0;
        sinceNoteOnSec += inv;
        const float fade = p.lfoDelayMs <= 1.0f ? 1.0f : std::min (1.0f, sinceNoteOnSec * 1000.0f / p.lfoDelayMs);
        const float vib = lfo * p.lfoVib * 0.01f * fade;

        const bool updateFilter = (filterCounter++ & 7) == 0;
        const float gainShape = (1.0f - p.velToAmp + p.velToAmp * velocity)
                              * (1.0f - p.levelFollow + p.levelFollow * std::min (1.0f, voiceLevel * 1.4f));

        float mix = 0.0f;
        for (int l = 0; l < numLanes; ++l)
        {
            auto& lane = lanes[(size_t) l];
            const float pitch = currentPitch + intervals[(size_t) l] + vib;
            const double f1 = midiToHz (pitch + p.o1Oct * 12.0f);
            const double inc1 = std::min (0.45, f1 / sr);
            const double f2 = midiToHz (pitch + o2Shift);
            const double inc2 = std::min (0.45, f2 / sr);

            float s2 = 0.0f;
            if (p.o2Wave != 7) s2 = oscillator (p.o2Wave == 5 ? 2 : p.o2Wave, lane.phase2, inc2, p.pw);

            float s1 = 0.0f;
            if (p.o1Wave == 5)
            {
                const float spreadSemis = 0.5f * p.spread;   // up to +/- 50 cents
                for (int v = 0; v < 7; ++v)
                {
                    const double inc = std::min (0.45, inc1 * std::pow (2.0, superDetune[v] * spreadSemis / 12.0));
                    double ph = lane.superPhase[(size_t) v];
                    const float y = (float) (2.0 * ph - 1.0) - polyBlep (ph, inc);
                    ph += inc; if (ph >= 1.0) ph -= 1.0;
                    lane.superPhase[(size_t) v] = ph;
                    s1 += y * (v == 3 ? 0.4f : 0.22f);
                }
                lane.phase1 += inc1; if (lane.phase1 >= 1.0) lane.phase1 -= 1.0;
            }
            else if (p.o1Wave != 7)
            {
                s1 = oscillator (p.o1Wave, lane.phase1, inc1, p.pw, p.fm * 1.5f * s2);
            }

            const double fs = midiToHz (pitch + p.o1Oct * 12.0f - 12.0f);
            const double incS = std::min (0.45, fs / sr);
            const float sub = (float) std::sin (twoPi * lane.phaseSub);
            lane.phaseSub += incS; if (lane.phaseSub >= 1.0) lane.phaseSub -= 1.0;

            float x = s1 * p.o1Level + s2 * p.o2Level * (p.fm > 0.0f ? (1.0f - p.fm) : 1.0f)
                    + sub * p.sub + (rng.nextFloat() * 2.0f - 1.0f) * p.noise * 0.5f;

            if (p.drive > 0.001f) x = std::tanh (x * driveGain) * driveNorm;

            if (p.fType != 4)
            {
                if (updateFilter)
                {
                    const float oct = p.envAmt * 6.0f * envF + p.lfoFilter * 2.0f * lfo * fade
                                    + p.keyTrack * (pitch - 60.0f) / 12.0f;
                    const float fc = std::clamp (p.cutoff * std::exp2 (oct), 20.0f, (float) sr * 0.45f);
                    lane.g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
                }
                float lp, bp, hp;
                lane.f1.process (x, lane.g, k, lp, bp, hp);
                switch (p.fType)
                {
                    case 0: x = lp; break;
                    case 1: { float lp2, bp2, hp2; lane.f2.process (lp, lane.g, std::max (k, 1.0f), lp2, bp2, hp2); x = lp2; break; }
                    case 2: x = bp * k; break;
                    case 3: x = hp; break;
                    default: break;
                }
            }
            mix += x;
        }

        const float y = mix / std::sqrt ((float) numLanes) * envA * gainShape * 0.5f;
        left[i] = y; right[i] = y;
    }

    // ---- effects (stereo)
    float* chans[2] = { left, right };
    juce::dsp::AudioBlock<float> block (chans, 2, (size_t) numSamples);

    if (p.chorusMix > 0.001f)
    {
        chorus.setMix (p.chorusMix * 0.6f);
        chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    if (p.delayMix > 0.001f)
    {
        const int len = (int) delayL.size();
        for (int i = 0; i < numSamples; ++i)
        {
            delaySmoothed += (p.delayMs - delaySmoothed) * 0.0005f;
            const double d = std::clamp ((double) delaySmoothed * 0.001 * sr, 1.0, (double) len - 2.0);
            double rp = (double) delayWrite - d; if (rp < 0) rp += len;
            const int i0 = (int) rp; const int i1 = (i0 + 1) % len; const float fr = (float) (rp - i0);
            const float dl = delayL[(size_t) i0] + (delayL[(size_t) i1] - delayL[(size_t) i0]) * fr;
            const float dr = delayR[(size_t) i0] + (delayR[(size_t) i1] - delayR[(size_t) i0]) * fr;
            const float inL = left[i], inR = right[i];
            // ping-pong
            delayL[(size_t) delayWrite] = inL * 0.7f + dr * p.delayFb;
            delayR[(size_t) delayWrite] = inR * 0.3f + dl * p.delayFb;
            delayWrite = (delayWrite + 1) % len;
            left[i]  = inL + dl * p.delayMix;
            right[i] = inR + dr * p.delayMix;
        }
    }

    if (p.reverbMix > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.3f + 0.69f * p.reverbSize;
        rp.damping = 0.45f;
        rp.width = 1.0f;
        rp.wetLevel = p.reverbMix * 0.5f;
        rp.dryLevel = 1.0f - p.reverbMix * 0.35f;
        reverb.setParameters (rp);
        reverb.processStereo (left, right, numSamples);
    }

    for (int i = 0; i < numSamples; ++i)
    {
        left[i]  = std::tanh (left[i] * master);
        right[i] = std::tanh (right[i] * master);
    }
}
