#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace { std::atomic<int> instanceCounter { 0 }; }

TonfangProcessor::TonfangProcessor()
    : AudioProcessor (BusesProperties()
                       #if JucePlugin_IsSynth
                        .withOutput ("Ausgang",  juce::AudioChannelSet::stereo(), true)
                        .withInput  ("Mikrofon (Sidechain)", juce::AudioChannelSet::stereo(), true)),
                       #else
                        .withInput  ("Mikrofon", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Ausgang",  juce::AudioChannelSet::stereo(), true)),
                       #endif
      apvts (*this, nullptr, "TONFANG", createParameterLayout())
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            raw[rp->getParameterID().toStdString()] = apvts.getRawParameterValue (rp->getParameterID());

    const int n = ++instanceCounter;
    virtualPortName = n == 1 ? juce::String ("Tonfang MIDI") : "Tonfang MIDI " + juce::String (n);
    perf.reserve (2048);
    applySynthPreset (apvts, 0);   // start with the "Theremin" sound
    startTimerHz (10);
}

TonfangProcessor::~TonfangProcessor()
{
    stopTimer();
    virtualPort.setEnabled (false, virtualPortName);
}

bool TonfangProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()
        && in != juce::AudioChannelSet::disabled()) return false;
    return true;
}

void TonfangProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int maxBlock = std::max (samplesPerBlock, 32);
    tracker.prepare (sampleRate);
    synth.prepare (sampleRate, maxBlock);
    monoBuffer.setSize (1, maxBlock);
    synthBuffer.setSize (2, maxBlock);
}

void TonfangProcessor::readSettings (TrackerSettings& t, SynthParams& sp)
{
    using namespace PID;
    t.inputGainDb = get (inputGain); t.hpfHz = get (inputHpf);
    t.gateDb = get (gate); t.gateHystDb = get (gateHyst);
    t.minHz = get (minFreq); t.maxHz = get (maxFreq); t.sensitivity = get (sensitivity);
    t.reactionMs = get (reaction); t.releaseMs = get (releaseHold);
    t.accentRetrig = get (accentRetrig) > 0.5f; t.accentDb = get (accentDb);
    t.mode = (int) get (mode); t.key = (int) get (key); t.scale = (int) get (scale);
    t.noteHystCents = get (noteHyst); t.minNoteMs = get (minNoteMs);
    t.transpose = (int) get (transpose); t.tuningA4 = get (tuningA4);
    t.noteLow = (int) get (noteLow); t.noteHigh = (int) get (noteHigh);
    t.chord = (int) get (chord); t.fineBend = get (fineBend) > 0.5f;
    t.bendRange = (int) get (bendRange); t.glideMs = get (glideTime); t.glideSnap = get (glideSnap);
    t.mpe = get (mpe) > 0.5f;
    t.velMode = (int) get (velMode); t.velFixed = (int) get (velFixed);
    t.velMinDb = get (velMinDb); t.velMaxDb = get (velMaxDb); t.velCurve = get (velCurve);
    t.ccLevelOn = get (ccLevelOn) > 0.5f; t.ccLevelNum = (int) get (ccLevelNum);
    t.ccLevelMin = (int) get (ccLevelMin); t.ccLevelMax = (int) get (ccLevelMax); t.ccSmoothMs = get (ccSmooth);
    t.ccBrightOn = get (ccBrightOn) > 0.5f; t.ccBrightNum = (int) get (ccBrightNum);
    t.aftertouch = get (aftertouch) > 0.5f;
    t.channel = std::clamp ((int) get (midiChannel), 1, 16);

    sp.o1Wave = (int) get (o1Wave); sp.o1Oct = (int) get (o1Oct); sp.o1Level = get (o1Level);
    sp.o2Wave = (int) get (o2Wave); sp.o2Oct = (int) get (o2Oct); sp.o2Semi = (int) get (o2Semi);
    sp.o2Detune = get (o2Detune); sp.o2Level = get (o2Level);
    sp.fm = get (fmAmount); sp.pw = get (pulseWidth); sp.spread = get (superSpread);
    sp.sub = get (subLevel); sp.noise = get (noiseLevel);
    sp.fType = (int) get (fType); sp.cutoff = get (fCutoff); sp.reso = get (fReso);
    sp.envAmt = get (fEnvAmt); sp.keyTrack = get (fKeyTrack); sp.drive = get (fDrive);
    sp.aA = get (aA); sp.aD = get (aD); sp.aS = get (aS); sp.aR = get (aR);
    sp.fA = get (fA); sp.fD = get (fD); sp.fS = get (fS); sp.fR = get (fR);
    sp.glideMs = get (sGlide); sp.legato = get (sLegato) > 0.5f;
    sp.lfoRate = get (lfoRate); sp.lfoVib = get (lfoVib); sp.lfoFilter = get (lfoFilter); sp.lfoDelayMs = get (lfoDelay);
    sp.levelFollow = get (levelFollow); sp.velToAmp = get (velToAmp);
    sp.chorusMix = get (chorusMix); sp.delayMs = get (delayTime); sp.delayFb = get (delayFb); sp.delayMix = get (delayMix);
    sp.reverbSize = get (reverbSize); sp.reverbMix = get (reverbMix); sp.masterDb = get (sMaster);
}

void TonfangProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;
    if (n > monoBuffer.getNumSamples())   // host broke its promise: grow (rare)
    {
        monoBuffer.setSize (1, n, false, false, true);
        synthBuffer.setSize (2, n, false, false, true);
    }

    TrackerSettings ts; SynthParams sp;
    readSettings (ts, sp);

    // mono mix of the input
    const int inCh = getTotalNumInputChannels();
    auto* mono = monoBuffer.getWritePointer (0);
    if (inCh <= 0) juce::FloatVectorOperations::clear (mono, n);
    else
    {
        juce::FloatVectorOperations::copy (mono, buffer.getReadPointer (0), n);
        for (int c = 1; c < inCh; ++c)
            juce::FloatVectorOperations::add (mono, buffer.getReadPointer (c), n);
        if (inCh > 1) juce::FloatVectorOperations::multiply (mono, 1.0f / (float) inCh, n);
    }

    midi.clear();
    midi.ensureSize (4096);
    sink.buffer = &midi;
    sink.port = &virtualPort;
    perf.clear();

    tracker.process (mono, n, ts, sink, perf);

    // monitor synth
    auto* sl = synthBuffer.getWritePointer (0);
    auto* sr = synthBuffer.getWritePointer (1);
    synth.render (sl, sr, n, perf, sp);

    const int monitorMode = (int) get (PID::monitor);
    const float synthGain = (monitorMode == 0 || monitorMode == 2) ? juce::Decibels::decibelsToGain (get (PID::synthVol)) : 0.0f;
    const float dryGain   = (monitorMode == 1 || monitorMode == 2) ? juce::Decibels::decibelsToGain (get (PID::dryVol)) : 0.0f;

    const int outCh = getTotalNumOutputChannels();
    for (int c = 0; c < outCh; ++c)
    {
        auto* out = buffer.getWritePointer (c);
        const float* syn = (c == 0 || outCh == 1) ? sl : sr;
        for (int i = 0; i < n; ++i)
        {
            float v = syn[i] * synthGain + mono[i] * dryGain;
            if (outCh == 1) v = (sl[i] + sr[i]) * 0.5f * synthGain + mono[i] * dryGain;
            out[i] = v;
        }
    }
    sink.buffer = nullptr;
}

void TonfangProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    midi.clear();
    sink.buffer = &midi;
    sink.port = &virtualPort;
    perf.clear();
    tracker.allNotesOff (sink, perf, 0);
    sink.buffer = nullptr;
    juce::ignoreUnused (buffer);   // audio passes through unchanged
}

void TonfangProcessor::loadSynthPreset (int index)
{
    currentPreset.store (index);
    applySynthPreset (apvts, index);
}

void TonfangProcessor::timerCallback()
{
    // virtual MIDI port on/off (must happen on the message thread)
    const bool wantPort = get (PID::virtualPort) > 0.5f && VirtualMidiPort::isSupported();
    if (wantPort != virtualPort.isOpen())
        virtualPort.setEnabled (wantPort, virtualPortName);

    // calibration finished?
    const float calib = tracker.uiCalibResultDb.exchange (1.0f);
    if (calib <= 0.0f)
    {
        if (auto* p = apvts.getParameter (PID::gate))
        {
            const float newGate = juce::jlimit (-80.0f, -6.0f, calib + 6.0f);
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (newGate));
            p->endChangeGesture();
        }
    }
}

juce::ValueTree TonfangProcessor::exportFullState()
{
    auto state = apvts.copyState();
    state.setProperty ("synthPreset", currentPreset.load(), nullptr);
    state.setProperty ("version", JucePlugin_VersionString, nullptr);
    return state;
}

void TonfangProcessor::importFullState (const juce::ValueTree& tree)
{
    if (! tree.hasType (apvts.state.getType())) return;
    apvts.replaceState (tree);
    currentPreset.store ((int) tree.getProperty ("synthPreset", 0));
}

void TonfangProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = exportFullState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TonfangProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        importFullState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonfangProcessor();
}
