#include "VoiceTracker.h"
#include <algorithm>
#include <cmath>

namespace
{
    inline float toDb (float lin) { return 20.0f * std::log10 (lin + 1.0e-9f); }
    inline float onePoleCoef (double sr, double ms)
    {
        if (ms <= 0.0) return 0.0f;
        return (float) std::exp (-1.0 / (sr * ms * 0.001));
    }
}

void VoiceTracker::prepare (double sampleRate)
{
    sr = sampleRate;
    detector.prepare (sr);
    hopMs = detector.getHopSeconds() * 1000.0;
    atkFast = onePoleCoef (sr, 1.0);
    relFast = onePoleCoef (sr, 12.0);
    coefSlow = onePoleCoef (sr, 160.0);
    coefBright = onePoleCoef (sr, 25.0);
    brightHp.setHighpass (sr, 2500.0);
    lastHpfHz = lastMinHz = lastMaxHz = -1;
    reset();
}

void VoiceTracker::reset()
{
    detector.reset();
    hpf.reset(); brightHp.reset();
    envFast = envSlow = envBright = envTotal = 0;
    state = State::Idle;
    numActive = 0; baseNote = quantNote = -1; octaveShift = 0;
    medianCount = medianPos = 0;
    gateClosedMs = unvoicedMs = pendingMs = 0; sinceOnsetMs = 1000;
    lastChannelBend.fill (-1);
    lastCcLevel = lastCcBright = lastAftertouch = -1;
    configSent = false;
}

void VoiceTracker::startCalibration (double seconds)
{
    calibPeakDb = -120.0f;
    calibSamplesLeft.store ((int) (seconds * sr));
}

float VoiceTracker::pitchFromFreq (float hz, const TrackerSettings& s) const
{
    return 69.0f + 12.0f * std::log2 (hz / s.tuningA4) + (float) s.transpose;
}

int VoiceTracker::clampToRange (int note, const TrackerSettings& s) const
{
    const int lo = std::min (s.noteLow, s.noteHigh), hi = std::max (s.noteLow, s.noteHigh);
    if (hi - lo < 12) return std::clamp (note, lo, hi);
    while (note < lo) note += 12;
    while (note > hi) note -= 12;
    return note;
}

int VoiceTracker::velocityFromLevel (const TrackerSettings& s, float db) const
{
    if (s.velMode == 0) return s.velFixed;
    const float range = std::max (1.0f, s.velMaxDb - s.velMinDb);
    float t = std::clamp ((db - s.velMinDb) / range, 0.0f, 1.0f);
    const float expo = s.velCurve >= 0 ? 1.0f / (1.0f + 3.0f * s.velCurve) : 1.0f - 3.0f * s.velCurve;
    t = std::pow (t, expo);
    return std::clamp (1 + (int) std::lround (t * 126.0f), 1, 127);
}

int VoiceTracker::computeChord (const TrackerSettings& s, int base, int* notes, float* intervals) const
{
    int iv[4] = { 0, 0, 0, 0 }; int n = 1;
    switch (s.chord)
    {
        case 1: iv[1] = 12; n = 2; break;
        case 2: iv[1] = 7;  n = 2; break;
        case 3: iv[1] = 7; iv[2] = 12; n = 3; break;
        case 4: iv[1] = 4; iv[2] = 7; n = 3; break;
        case 5: iv[1] = 3; iv[2] = 7; n = 3; break;
        case 6: iv[1] = mask.addDegrees (base, 2) - base; iv[2] = mask.addDegrees (base, 4) - base; n = 3; break;
        case 7: iv[1] = mask.addDegrees (base, 2) - base; iv[2] = mask.addDegrees (base, 4) - base;
                iv[3] = mask.addDegrees (base, 6) - base; n = 4; break;
        case 8: iv[1] = 5; iv[2] = 7; n = 3; break;
        case 9: iv[1] = mask.addDegrees (base, -2) - base; n = 2; break;
        default: break;
    }
    int count = 0;
    for (int i = 0; i < n; ++i)
    {
        const int note = base + iv[i];
        if (note < 0 || note > 127) continue;
        notes[count] = note;
        intervals[count] = (float) iv[i];
        ++count;
    }
    return count;
}

void VoiceTracker::pushPerf (std::vector<PerfEvent>& perf, const PerfEvent& e)
{
    if (perf.size() < perf.capacity())   // never reallocate on the audio thread
        perf.push_back (e);
}

void VoiceTracker::sendBend (int offset, int channel, float semis, int range, MidiSink& sink)
{
    const int value = std::clamp (8192 + (int) std::lround (semis / (float) std::max (1, range) * 8192.0f), 0, 16383);
    if (lastChannelBend[(size_t) channel] == value) return;
    lastChannelBend[(size_t) channel] = value;
    sink.emit (juce::MidiMessage::pitchWheel (channel, value), offset);
}

void VoiceTracker::sendConfig (int offset, const TrackerSettings& s, MidiSink& sink)
{
    auto rpn = [&] (int ch, int msb, int lsb, int value)
    {
        sink.emit (juce::MidiMessage::controllerEvent (ch, 101, msb), offset);
        sink.emit (juce::MidiMessage::controllerEvent (ch, 100, lsb), offset);
        sink.emit (juce::MidiMessage::controllerEvent (ch, 6, value), offset);
        sink.emit (juce::MidiMessage::controllerEvent (ch, 38, 0), offset);
        sink.emit (juce::MidiMessage::controllerEvent (ch, 101, 127), offset);
        sink.emit (juce::MidiMessage::controllerEvent (ch, 100, 127), offset);
    };

    if (s.mpe)
    {
        rpn (1, 0, 6, 15);                     // MPE Configuration Message: lower zone, 15 member channels
        for (int ch = 2; ch <= 16; ++ch) rpn (ch, 0, 0, s.bendRange);
        rpn (1, 0, 0, 2);
    }
    else
    {
        rpn (s.channel, 0, 0, s.bendRange);    // pitch bend sensitivity
    }
    lastChannelBend.fill (-1);
    configSent = true;
}

void VoiceTracker::sendAllOff (int offset, MidiSink& sink)
{
    for (int i = 0; i < numActive; ++i)
        sink.emit (juce::MidiMessage::noteOff (activeChannels[(size_t) i], activeNotes[(size_t) i]), offset);
    numActive = 0;
}

void VoiceTracker::changeNotes (int offset, const TrackerSettings& s, int newBase, int velocity, float bendSemis, MidiSink& sink)
{
    int notes[4]; float iv[4];
    const int n = computeChord (s, newBase, notes, iv);

    std::array<int, 4> newChannels {};
    std::array<bool, 4> oldKept {}; oldKept.fill (false);

    if (s.mpe)
    {
        for (int i = 0; i < n; ++i)
        {
            const int ch = mpeNextChannel;
            mpeNextChannel = mpeNextChannel >= 16 ? 2 : mpeNextChannel + 1;
            newChannels[(size_t) i] = ch;
            sendBend (offset, ch, bendSemis, s.bendRange, sink);
            sink.emit (juce::MidiMessage::noteOn (ch, notes[i], (juce::uint8) velocity), offset);
        }
    }
    else
    {
        const int ch = s.channel;
        sendBend (offset, ch, bendSemis, s.bendRange, sink);
        for (int i = 0; i < n; ++i)
        {
            newChannels[(size_t) i] = ch;
            bool alreadyOn = false;
            for (int j = 0; j < numActive; ++j)
                if (activeNotes[(size_t) j] == notes[i] && activeChannels[(size_t) j] == ch) { alreadyOn = true; oldKept[(size_t) j] = true; }
            if (! alreadyOn)
                sink.emit (juce::MidiMessage::noteOn (ch, notes[i], (juce::uint8) velocity), offset);
        }
    }

    // note-offs after note-ons => legato overlap for mono synths
    for (int j = 0; j < numActive; ++j)
        if (! oldKept[(size_t) j])
            sink.emit (juce::MidiMessage::noteOff (activeChannels[(size_t) j], activeNotes[(size_t) j]), offset);

    numActive = n;
    for (int i = 0; i < n; ++i)
    {
        activeNotes[(size_t) i] = notes[i];
        activeChannels[(size_t) i] = newChannels[(size_t) i];
        activeIntervals[(size_t) i] = iv[i];
    }
    baseNote = newBase;
    noteVelocity = velocity;
}

void VoiceTracker::allNotesOff (MidiSink& sink, std::vector<PerfEvent>& perf, int offset)
{
    if (numActive > 0)
    {
        sendAllOff (offset, sink);
        pushPerf (perf, { PerfEvent::NoteOff, offset, 0, 0, {}, 0, false });
    }
    state = State::Idle;
    baseNote = quantNote = -1;
    pendingMs = 0;
}

void VoiceTracker::startNote (int offset, const TrackerSettings& s, float pitch, MidiSink& sink, std::vector<PerfEvent>& perf)
{
    const int vel = velocityFromLevel (s, peakDbSinceOpen);
    float bend = 0.0f, synthPitch;
    int base;

    if (s.mode == 0)
    {
        quantNote = mask.nearest (pitch);
        base = clampToRange (quantNote, s);
        bend = s.fineBend ? std::clamp (pitch - (float) quantNote, -(float) s.bendRange, (float) s.bendRange) : 0.0f;
        synthPitch = (float) base + bend;
    }
    else
    {
        const float target = pitch + (mask.nearest (pitch) - pitch) * s.glideSnap;
        const int rounded = (int) std::lround (target);
        base = clampToRange (rounded, s);
        octaveShift = base - rounded;
        outPitch = target + (float) octaveShift;
        bend = outPitch - (float) base;
        synthPitch = outPitch;
    }

    changeNotes (offset, s, base, vel, bend, sink);

    PerfEvent e { PerfEvent::NoteOn, offset, synthPitch, (float) vel / 127.0f, {}, numActive, true };
    for (int i = 0; i < numActive; ++i) e.intervals[(size_t) i] = activeIntervals[(size_t) i];
    pushPerf (perf, e);

    state = State::Active;
    gateClosedMs = unvoicedMs = 0;
    sinceOnsetMs = 0;
    changeCandidate = -1; changeMs = 0;
}

void VoiceTracker::stopNote (int offset, const TrackerSettings&, MidiSink& sink, std::vector<PerfEvent>& perf)
{
    sendAllOff (offset, sink);
    pushPerf (perf, { PerfEvent::NoteOff, offset, 0, 0, {}, 0, false });
    state = State::Idle;
    baseNote = quantNote = -1;
    pendingMs = 0;
    peakDbSinceOpen = -100;
}

void VoiceTracker::sendControllers (int offset, const TrackerSettings& s, float levelDb, MidiSink& sink)
{
    const float hopSec = (float) (hopMs * 0.001);
    const float a = s.ccSmoothMs <= 0 ? 0.0f : std::exp (-hopSec / (s.ccSmoothMs * 0.001f));

    const float range = std::max (1.0f, s.velMaxDb - s.gateDb);
    const float lvl = std::clamp ((levelDb - s.gateDb) / range, 0.0f, 1.0f);
    ccLevelSmoothed = a * ccLevelSmoothed + (1.0f - a) * lvl;

    const float ratio = envTotal > 1.0e-10f ? std::sqrt (envBright / envTotal) : 0.0f;
    ccBrightSmoothed = a * ccBrightSmoothed + (1.0f - a) * std::clamp (ratio * 2.5f, 0.0f, 1.0f);

    auto forChannels = [&] (auto&& fn)
    {
        if (s.mpe)
        {
            for (int i = 0; i < numActive; ++i) fn (activeChannels[(size_t) i]);
        }
        else fn (s.channel);
    };

    if (s.ccLevelOn)
    {
        const int v = std::clamp (s.ccLevelMin + (int) std::lround (ccLevelSmoothed * (float) (s.ccLevelMax - s.ccLevelMin)), 0, 127);
        if (v != lastCcLevel)
        {
            lastCcLevel = v;
            forChannels ([&] (int ch) { sink.emit (juce::MidiMessage::controllerEvent (ch, s.ccLevelNum, v), offset); });
        }
    }
    if (s.ccBrightOn)
    {
        const int v = std::clamp ((int) std::lround (ccBrightSmoothed * 127.0f), 0, 127);
        if (v != lastCcBright)
        {
            lastCcBright = v;
            forChannels ([&] (int ch) { sink.emit (juce::MidiMessage::controllerEvent (ch, s.ccBrightNum, v), offset); });
        }
    }
    if (s.aftertouch && numActive > 0)
    {
        const int v = std::clamp ((int) std::lround (ccLevelSmoothed * 127.0f), 0, 127);
        if (v != lastAftertouch)
        {
            lastAftertouch = v;
            forChannels ([&] (int ch) { sink.emit (juce::MidiMessage::channelPressureChange (ch, v), offset); });
        }
    }
}

void VoiceTracker::analysisStep (int offset, const TrackerSettings& s, MidiSink& sink, std::vector<PerfEvent>& perf)
{
    const float hop = (float) hopMs;
    const float levelDb = toDb (envFast);
    const float f = detector.getFrequency();
    const bool voiced = f > 0.0f;
    sinceOnsetMs += hop;

    float pitchMed = lastVoicedPitch;
    if (voiced)
    {
        const float p = pitchFromFreq (f, s);
        medianBuf[(size_t) medianPos] = p;
        medianPos = (medianPos + 1) % (int) medianBuf.size();
        medianCount = std::min (medianCount + 1, (int) medianBuf.size());
        // median of the most recent (up to 5) voiced frames; 3 is enough for speed
        const int use = std::min (medianCount, 3);
        float tmp[5];
        for (int i = 0; i < use; ++i)
            tmp[i] = medianBuf[(size_t) ((medianPos - 1 - i + 10) % 5)];
        std::sort (tmp, tmp + use);
        pitchMed = tmp[use / 2];
        lastVoicedPitch = pitchMed;
    }

    const bool aboveOpen  = levelDb > s.gateDb;
    const bool belowClose = levelDb < s.gateDb - s.gateHystDb;

    switch (state)
    {
        case State::Idle:
            if (aboveOpen)
            {
                peakDbSinceOpen = levelDb;
                if (voiced)
                {
                    state = State::Pending;
                    pendingMs = 0; pendingPitch = pitchMed; unvoicedMs = 0;
                    if (s.reactionMs <= 0.0f) startNote (offset, s, pitchMed, sink, perf);
                }
            }
            break;

        case State::Pending:
            peakDbSinceOpen = std::max (peakDbSinceOpen, levelDb);
            if (belowClose) { state = State::Idle; break; }
            if (voiced)
            {
                unvoicedMs = 0;
                if (std::abs (pitchMed - pendingPitch) < 0.75f)
                {
                    pendingMs += hop;
                    pendingPitch = 0.6f * pendingPitch + 0.4f * pitchMed;
                }
                else
                {
                    pendingMs = 0; pendingPitch = pitchMed;
                }
                if (pendingMs >= s.reactionMs)
                    startNote (offset, s, pitchMed, sink, perf);
            }
            else
            {
                unvoicedMs += hop;
                if (unvoicedMs > 80.0f) state = State::Idle;
            }
            break;

        case State::Active:
        {
            // running minimum of the level (recovers ~60 dB/s) for accent detection
            dipDb = sinceOnsetMs < 120.0f ? levelDb : std::min (levelDb, dipDb + 0.06f * hop);
            if (sinceOnsetMs < 120.0f) peakDbSinceOpen = std::max (peakDbSinceOpen, levelDb);
            const bool fadedOut = levelDb < peakDbSinceOpen - 30.0f;
            gateClosedMs = (belowClose || fadedOut) ? gateClosedMs + hop : 0.0f;
            unvoicedMs = voiced ? 0.0f : unvoicedMs + hop;

            if (gateClosedMs >= s.releaseMs || unvoicedMs >= std::max (80.0f, s.releaseMs * 2.0f))
            {
                stopNote (offset, s, sink, perf);
                break;
            }

            if (s.mode == 0)
            {
                // Accent => retrigger the same note (syllables, "da-da-da")
                if (s.accentRetrig && sinceOnsetMs > 120.0f && (levelDb - dipDb) > s.accentDb && voiced)
                {
                    dipDb = levelDb;
                    peakDbSinceOpen = levelDb;
                    sendAllOff (offset, sink);
                    startNote (offset, s, pitchMed, sink, perf);
                    break;
                }

                if (voiced)
                {
                    const int q = mask.nearestWithHysteresis (pitchMed, quantNote, s.noteHystCents / 100.0f);
                    if (q != quantNote)
                    {
                        if (q == changeCandidate) changeMs += hop;
                        else { changeCandidate = q; changeMs = 0; }

                        if (changeMs >= s.minNoteMs)
                        {
                            quantNote = q;
                            const int base = clampToRange (q, s);
                            const float bend = s.fineBend ? std::clamp (pitchMed - (float) q, -(float) s.bendRange, (float) s.bendRange) : 0.0f;
                            const int vel = velocityFromLevel (s, levelDb);
                            changeNotes (offset, s, base, vel, bend, sink);
                            PerfEvent e { PerfEvent::NoteOn, offset, (float) base + bend, (float) vel / 127.0f, {}, numActive, false };
                            for (int i = 0; i < numActive; ++i) e.intervals[(size_t) i] = activeIntervals[(size_t) i];
                            pushPerf (perf, e);
                            changeCandidate = -1; changeMs = 0;
                        }
                    }
                    else
                    {
                        changeCandidate = -1; changeMs = 0;
                    }

                    if (s.fineBend)
                    {
                        const float bend = std::clamp (pitchMed - (float) quantNote, -(float) s.bendRange, (float) s.bendRange);
                        if (s.mpe) for (int i = 0; i < numActive; ++i) sendBend (offset, activeChannels[(size_t) i], bend, s.bendRange, sink);
                        else sendBend (offset, s.channel, bend, s.bendRange, sink);
                        pushPerf (perf, { PerfEvent::Pitch, offset, (float) baseNote + bend, 0, {}, 0, false });
                    }
                }
            }
            else
            {
                // Legato / theremin glide
                const float src = pitchMed + (float) octaveShift;
                const float target = src + ((float) mask.nearest (src) - src) * s.glideSnap;
                const float a = s.glideMs <= 0 ? 0.0f : std::exp (-hop / s.glideMs);
                outPitch = a * outPitch + (1.0f - a) * target;

                float bend = outPitch - (float) baseNote;
                const float limit = (float) s.bendRange - 0.5f;
                if (std::abs (bend) > std::max (0.5f, limit))
                {
                    // out of bend range: hand over to a new note (overlapping => seamless)
                    const int rounded = (int) std::lround (outPitch);
                    const int newBase = clampToRange (rounded, s);
                    if (newBase != rounded)
                    {
                        octaveShift += newBase - rounded;
                        outPitch += (float) (newBase - rounded);
                    }
                    changeNotes (offset, s, newBase, velocityFromLevel (s, levelDb), outPitch - (float) newBase, sink);
                    bend = outPitch - (float) baseNote;
                }

                if (s.mpe) for (int i = 0; i < numActive; ++i) sendBend (offset, activeChannels[(size_t) i], bend, s.bendRange, sink);
                else sendBend (offset, s.channel, bend, s.bendRange, sink);

                pushPerf (perf, { PerfEvent::Pitch, offset, outPitch, 0, {}, 0, false });
            }
            break;
        }
    }

    sendControllers (offset, s, levelDb, sink);
    pushPerf (perf, { PerfEvent::Level, offset, 0, std::clamp ((levelDb - s.gateDb + 6.0f) / std::max (6.0f, -s.gateDb), 0.0f, 1.0f), {}, 0, false });

    // ---- telemetry
    uiFrequency.store (voiced ? f : 0.0f);
    uiPitch.store (voiced ? pitchMed : -1.0f);
    uiConfidence.store (detector.getConfidence());
    uiLevelDb.store (levelDb);
    uiNote.store (state == State::Active ? baseNote : -1);
    uiGateOpen.store (! belowClose && (state != State::Idle || aboveOpen));

    const int w = historyWrite.load (std::memory_order_relaxed);
    float sounding = -1.0f;
    if (state == State::Active)
        sounding = s.mode == 1 ? outPitch : (float) baseNote;
    history[(size_t) w] = { voiced && ! belowClose ? pitchMed : -1.0f, sounding, state == State::Active ? baseNote : -1, levelDb };
    historyWrite.store ((w + 1) % historySize, std::memory_order_release);
}

void VoiceTracker::process (const float* input, int numSamples, const TrackerSettings& s,
                            MidiSink& sink, std::vector<PerfEvent>& perf)
{
    if (std::abs (s.hpfHz - lastHpfHz) > 0.01f) { hpf.setHighpass (sr, s.hpfHz); lastHpfHz = s.hpfHz; }
    if (std::abs (s.minHz - lastMinHz) > 0.01f || std::abs (s.maxHz - lastMaxHz) > 0.01f)
    {
        detector.setRange (s.minHz, s.maxHz);
        lastMinHz = s.minHz; lastMaxHz = s.maxHz;
    }
    detector.setThreshold (0.04f + std::clamp (s.sensitivity, 0.0f, 1.0f) * 0.30f);

    if (s.key != lastKey || s.scale != lastScale)
    {
        mask.set (s.key, s.scale);
        lastKey = s.key; lastScale = s.scale;
    }

    // Structural changes => end notes cleanly
    if (s.mode != lastMode || s.channel != lastChannel || s.mpe != lastMpe || s.chord != lastChord)
    {
        allNotesOff (sink, perf, 0);
        if (s.channel != lastChannel || s.mpe != lastMpe) configSent = false;
        lastMode = s.mode; lastChannel = s.channel; lastMpe = s.mpe; lastChord = s.chord;
    }
    if (s.bendRange != lastBendRange) { configSent = false; lastBendRange = s.bendRange; }
    if (! configSent && numActive == 0) sendConfig (0, s, sink);

    const float gain = juce::Decibels::decibelsToGain (s.inputGainDb);
    int calib = calibSamplesLeft.load();

    for (int i = 0; i < numSamples; ++i)
    {
        const float x = hpf.process (input[i] * gain);
        const float ax = std::abs (x);
        envFast = ax > envFast ? atkFast * envFast + (1.0f - atkFast) * ax
                               : relFast * envFast + (1.0f - relFast) * ax;
        envSlow = coefSlow * envSlow + (1.0f - coefSlow) * ax;
        const float b = brightHp.process (x);
        envBright = coefBright * envBright + (1.0f - coefBright) * b * b;
        envTotal  = coefBright * envTotal  + (1.0f - coefBright) * x * x;

        if (calib > 0) calibPeakDb = std::max (calibPeakDb, toDb (envFast));

        if (detector.push (x))
            analysisStep (i, s, sink, perf);
    }

    if (calib > 0)
    {
        calib -= numSamples;
        if (calib <= 0) { calib = 0; uiCalibResultDb.store (calibPeakDb); }
        calibSamplesLeft.store (calib);
    }
}
