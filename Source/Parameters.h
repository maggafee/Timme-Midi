#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// All parameter IDs in one place. UI labels are German.
namespace PID
{
    // --- Erkennung (Detection)
    inline constexpr const char* inputGain   = "inputGain";
    inline constexpr const char* inputHpf    = "inputHpf";
    inline constexpr const char* gate        = "gate";
    inline constexpr const char* gateHyst    = "gateHyst";
    inline constexpr const char* minFreq     = "minFreq";
    inline constexpr const char* maxFreq     = "maxFreq";
    inline constexpr const char* sensitivity = "sensitivity";
    inline constexpr const char* reaction    = "reaction";
    inline constexpr const char* releaseHold = "releaseHold";
    inline constexpr const char* accentRetrig= "accentRetrig";
    inline constexpr const char* accentDb    = "accentDb";

    // --- Noten & Skala
    inline constexpr const char* mode        = "mode";
    inline constexpr const char* key         = "key";
    inline constexpr const char* scale       = "scale";
    inline constexpr const char* noteHyst    = "noteHyst";
    inline constexpr const char* minNoteMs   = "minNoteMs";
    inline constexpr const char* transpose   = "transpose";
    inline constexpr const char* tuningA4    = "tuningA4";
    inline constexpr const char* noteLow     = "noteLow";
    inline constexpr const char* noteHigh    = "noteHigh";
    inline constexpr const char* chord       = "chord";
    inline constexpr const char* fineBend    = "fineBend";

    // --- Legato / Glide / MPE
    inline constexpr const char* bendRange   = "bendRange";
    inline constexpr const char* glideTime   = "glideTime";
    inline constexpr const char* glideSnap   = "glideSnap";
    inline constexpr const char* mpe         = "mpe";

    // --- Ausdruck
    inline constexpr const char* velMode     = "velMode";
    inline constexpr const char* velFixed    = "velFixed";
    inline constexpr const char* velMinDb    = "velMinDb";
    inline constexpr const char* velMaxDb    = "velMaxDb";
    inline constexpr const char* velCurve    = "velCurve";
    inline constexpr const char* ccLevelOn   = "ccLevelOn";
    inline constexpr const char* ccLevelNum  = "ccLevelNum";
    inline constexpr const char* ccLevelMin  = "ccLevelMin";
    inline constexpr const char* ccLevelMax  = "ccLevelMax";
    inline constexpr const char* ccSmooth    = "ccSmooth";
    inline constexpr const char* ccBrightOn  = "ccBrightOn";
    inline constexpr const char* ccBrightNum = "ccBrightNum";
    inline constexpr const char* aftertouch  = "aftertouch";

    // --- MIDI / Monitor
    inline constexpr const char* midiChannel = "midiChannel";
    inline constexpr const char* virtualPort = "virtualPort";
    inline constexpr const char* monitor     = "monitor";
    inline constexpr const char* synthVol    = "synthVol";
    inline constexpr const char* dryVol      = "dryVol";

    // --- Synth
    inline constexpr const char* o1Wave   = "o1Wave";
    inline constexpr const char* o1Oct    = "o1Oct";
    inline constexpr const char* o1Level  = "o1Level";
    inline constexpr const char* o2Wave   = "o2Wave";
    inline constexpr const char* o2Oct    = "o2Oct";
    inline constexpr const char* o2Semi   = "o2Semi";
    inline constexpr const char* o2Detune = "o2Detune";
    inline constexpr const char* o2Level  = "o2Level";
    inline constexpr const char* fmAmount = "fmAmount";
    inline constexpr const char* pulseWidth = "pulseWidth";
    inline constexpr const char* superSpread = "superSpread";
    inline constexpr const char* subLevel = "subLevel";
    inline constexpr const char* noiseLevel = "noiseLevel";
    inline constexpr const char* fType    = "fType";
    inline constexpr const char* fCutoff  = "fCutoff";
    inline constexpr const char* fReso    = "fReso";
    inline constexpr const char* fEnvAmt  = "fEnvAmt";
    inline constexpr const char* fKeyTrack= "fKeyTrack";
    inline constexpr const char* fDrive   = "fDrive";
    inline constexpr const char* aA = "aA";
    inline constexpr const char* aD = "aD";
    inline constexpr const char* aS = "aS";
    inline constexpr const char* aR = "aR";
    inline constexpr const char* fA = "fA";
    inline constexpr const char* fD = "fD";
    inline constexpr const char* fS = "fS";
    inline constexpr const char* fR = "fR";
    inline constexpr const char* sGlide   = "sGlide";
    inline constexpr const char* sLegato  = "sLegato";
    inline constexpr const char* lfoRate  = "lfoRate";
    inline constexpr const char* lfoVib   = "lfoVib";
    inline constexpr const char* lfoFilter= "lfoFilter";
    inline constexpr const char* lfoDelay = "lfoDelay";
    inline constexpr const char* levelFollow = "levelFollow";
    inline constexpr const char* velToAmp = "velToAmp";
    inline constexpr const char* chorusMix= "chorusMix";
    inline constexpr const char* delayTime= "delayTime";
    inline constexpr const char* delayFb  = "delayFb";
    inline constexpr const char* delayMix = "delayMix";
    inline constexpr const char* reverbSize = "reverbSize";
    inline constexpr const char* reverbMix  = "reverbMix";
    inline constexpr const char* sMaster  = "sMaster";
}

namespace Choices
{
    juce::StringArray modes();
    juce::StringArray keys();
    juce::StringArray scales();
    juce::StringArray chords();
    juce::StringArray velModes();
    juce::StringArray monitor();
    juce::StringArray waves();
    juce::StringArray filterTypes();
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Ids of all synth parameters (used by presets: reset before applying)
const juce::StringArray& synthParameterIds();
