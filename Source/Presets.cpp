#include "Presets.h"
#include "Parameters.h"

// Waves: 0 Sinus, 1 Dreieck, 2 Saege, 3 Rechteck, 4 Puls, 5 SuperSaw, 6 Rauschen, 7 Aus
// Filter: 0 LP12, 1 LP24, 2 BP, 3 HP, 4 Aus
using namespace PID;

const std::vector<SynthPreset>& synthPresets()
{
    static const std::vector<SynthPreset> presets {
        // ------------------------------------------------ Leads
        { "Lead", "Theremin", { { o1Wave, 0 }, { o2Wave, 1 }, { o2Oct, 1 }, { o2Level, 0.12f }, { fType, 4 },
            { aA, 60 }, { aR, 400 }, { sGlide, 60 }, { lfoVib, 18 }, { lfoRate, 6.0f }, { lfoDelay, 500 },
            { levelFollow, 0.9f }, { velToAmp, 0 }, { reverbMix, 0.3f }, { reverbSize, 0.75f }, { delayMix, 0.12f } } },
        { "Lead", "Sinus pur", { { o1Wave, 0 }, { fType, 4 }, { aA, 8 }, { aR, 150 }, { levelFollow, 0.6f }, { reverbMix, 0.1f } } },
        { "Lead", "Klassik Saege", { { o1Wave, 2 }, { o2Wave, 2 }, { o2Detune, 9 }, { o2Level, 0.6f }, { fType, 1 },
            { fCutoff, 2200 }, { fReso, 0.25f }, { fEnvAmt, 0.35f }, { fD, 400 }, { fS, 0.4f }, { sGlide, 25 } } },
        { "Lead", "Hyper Lead", { { o1Wave, 5 }, { superSpread, 0.55f }, { o2Wave, 2 }, { o2Oct, 1 }, { o2Level, 0.35f },
            { fType, 0 }, { fCutoff, 6000 }, { chorusMix, 0.4f }, { delayMix, 0.25f }, { delayTime, 333 }, { reverbMix, 0.25f } } },
        { "Lead", "Chip-Tune", { { o1Wave, 4 }, { pulseWidth, 0.25f }, { fType, 4 }, { aA, 1 }, { aR, 40 }, { lfoVib, 25 },
            { lfoRate, 7.5f }, { lfoDelay, 250 }, { levelFollow, 0.2f }, { reverbMix, 0.05f } } },
        { "Lead", "Pfeifen", { { o1Wave, 0 }, { o1Oct, 1 }, { noiseLevel, 0.06f }, { fType, 2 }, { fCutoff, 2500 }, { fKeyTrack, 1 },
            { fReso, 0.3f }, { aA, 30 }, { aR, 200 }, { lfoVib, 12 }, { lfoDelay, 600 }, { levelFollow, 0.9f }, { reverbMix, 0.25f } } },
        { "Lead", "Synth-Brass Lead", { { o1Wave, 2 }, { o2Wave, 2 }, { o2Detune, -12 }, { fType, 1 }, { fCutoff, 900 }, { fEnvAmt, 0.55f },
            { fA, 60 }, { fD, 500 }, { fS, 0.45f }, { aA, 25 }, { fReso, 0.15f }, { chorusMix, 0.25f }, { reverbMix, 0.2f } } },
        { "Lead", "Square Lead", { { o1Wave, 3 }, { o2Wave, 3 }, { o2Oct, -1 }, { o2Level, 0.4f }, { fType, 0 }, { fCutoff, 3000 },
            { fReso, 0.3f }, { sGlide, 40 }, { delayMix, 0.2f } } },
        { "Lead", "FM Glocke-Lead", { { o1Wave, 0 }, { o2Wave, 0 }, { o2Oct, 1 }, { o2Semi, 7 }, { o2Detune, 0 }, { fmAmount, 0.45f },
            { fType, 4 }, { aD, 900 }, { aS, 0.5f }, { aR, 500 }, { reverbMix, 0.3f } } },
        { "Lead", "Screamer", { { o1Wave, 2 }, { o2Wave, 4 }, { pulseWidth, 0.2f }, { o2Detune, 14 }, { fType, 0 }, { fCutoff, 1800 },
            { fReso, 0.65f }, { fDrive, 0.7f }, { lfoVib, 20 }, { lfoDelay, 400 }, { delayMix, 0.2f } } },

        // ------------------------------------------------ Bass
        { "Bass", "Sub Bass", { { o1Wave, 0 }, { o1Oct, -1 }, { subLevel, 0.4f }, { fType, 4 }, { aA, 3 }, { aR, 80 },
            { levelFollow, 0.3f }, { reverbMix, 0 } } },
        { "Bass", "Fetter Saegebass", { { o1Wave, 2 }, { o1Oct, -1 }, { o2Wave, 3 }, { o2Oct, -1 }, { o2Detune, 5 }, { subLevel, 0.5f },
            { fType, 1 }, { fCutoff, 500 }, { fReso, 0.2f }, { fEnvAmt, 0.5f }, { fD, 250 }, { fS, 0.3f }, { reverbMix, 0 } } },
        { "Bass", "Acid 303", { { o1Wave, 2 }, { o1Oct, -1 }, { fType, 1 }, { fCutoff, 350 }, { fReso, 0.85f }, { fEnvAmt, 0.7f },
            { fD, 180 }, { fS, 0.1f }, { fDrive, 0.5f }, { sGlide, 60 }, { sLegato, 1 }, { aR, 30 }, { reverbMix, 0 }, { delayMix, 0.15f } } },
        { "Bass", "Reese", { { o1Wave, 2 }, { o1Oct, -1 }, { o2Wave, 2 }, { o2Oct, -1 }, { o2Detune, 22 }, { o2Level, 0.8f }, { fType, 1 },
            { fCutoff, 800 }, { lfoFilter, 0.2f }, { lfoRate, 0.3f }, { chorusMix, 0.3f }, { reverbMix, 0 } } },
        { "Bass", "Wobble", { { o1Wave, 5 }, { o1Oct, -1 }, { subLevel, 0.6f }, { fType, 1 }, { fCutoff, 400 }, { fReso, 0.5f },
            { lfoFilter, 0.9f }, { lfoRate, 3.0f }, { lfoDelay, 0 }, { fDrive, 0.4f }, { reverbMix, 0 } } },
        { "Bass", "Pluck Bass", { { o1Wave, 3 }, { o1Oct, -1 }, { fType, 1 }, { fCutoff, 300 }, { fEnvAmt, 0.7f }, { fD, 160 }, { fS, 0 },
            { aD, 400 }, { aS, 0.4f }, { aR, 60 }, { sLegato, 0 }, { reverbMix, 0 } } },
        { "Bass", "Moog-Stil Bass", { { o1Wave, 2 }, { o1Oct, -1 }, { o2Wave, 3 }, { o2Oct, -2 }, { o2Level, 0.6f }, { fType, 1 },
            { fCutoff, 600 }, { fReso, 0.35f }, { fEnvAmt, 0.4f }, { fD, 300 }, { fS, 0.4f }, { fDrive, 0.3f }, { reverbMix, 0 } } },
        { "Bass", "808 Boom", { { o1Wave, 0 }, { o1Oct, -2 }, { fDrive, 0.35f }, { fType, 4 }, { aD, 1200 }, { aS, 0.2f }, { aR, 300 },
            { sGlide, 80 }, { sLegato, 0 }, { reverbMix, 0 } } },

        // ------------------------------------------------ Pads / Flächen
        { "Pad", "Warme Flaeche", { { o1Wave, 2 }, { o2Wave, 2 }, { o2Detune, 12 }, { fType, 1 }, { fCutoff, 1500 }, { aA, 600 },
            { aR, 1500 }, { chorusMix, 0.6f }, { reverbMix, 0.45f }, { reverbSize, 0.85f }, { levelFollow, 0.6f } } },
        { "Pad", "Trance Supersaw", { { o1Wave, 5 }, { superSpread, 0.75f }, { fType, 0 }, { fCutoff, 7000 }, { aA, 200 }, { aR, 1200 },
            { chorusMix, 0.3f }, { reverbMix, 0.4f }, { delayMix, 0.2f } } },
        { "Pad", "Glas", { { o1Wave, 0 }, { o2Wave, 0 }, { o2Oct, 2 }, { fmAmount, 0.2f }, { fType, 4 }, { aA, 300 }, { aR, 2000 },
            { reverbMix, 0.6f }, { reverbSize, 0.95f }, { chorusMix, 0.4f } } },
        { "Pad", "Streicher", { { o1Wave, 5 }, { superSpread, 0.3f }, { o2Wave, 4 }, { pulseWidth, 0.3f }, { o2Level, 0.3f }, { fType, 0 },
            { fCutoff, 2500 }, { aA, 350 }, { aR, 900 }, { lfoVib, 8 }, { lfoDelay, 800 }, { chorusMix, 0.5f }, { reverbMix, 0.4f } } },
        { "Pad", "Choir Aah", { { o1Wave, 2 }, { o2Wave, 2 }, { o2Oct, 1 }, { o2Detune, -6 }, { o2Level, 0.3f }, { fType, 2 }, { fCutoff, 900 },
            { fReso, 0.45f }, { fKeyTrack, 0.3f }, { aA, 300 }, { aR, 800 }, { lfoVib, 10 }, { chorusMix, 0.7f }, { reverbMix, 0.5f } } },
        { "Pad", "Dunkler Drone", { { o1Wave, 2 }, { o1Oct, -1 }, { o2Wave, 3 }, { o2Semi, 7 }, { o2Level, 0.4f }, { fType, 1 }, { fCutoff, 500 },
            { fReso, 0.4f }, { lfoFilter, 0.3f }, { lfoRate, 0.15f }, { lfoDelay, 0 }, { aA, 1200 }, { aR, 3000 }, { reverbMix, 0.6f }, { reverbSize, 0.95f } } },

        // ------------------------------------------------ Keys / Plucks
        { "Keys", "Pluck", { { o1Wave, 2 }, { o2Wave, 3 }, { o2Oct, 1 }, { o2Level, 0.3f }, { fType, 1 }, { fCutoff, 600 }, { fEnvAmt, 0.6f },
            { fD, 220 }, { fS, 0 }, { aD, 500 }, { aS, 0 }, { aR, 250 }, { sLegato, 0 }, { delayMix, 0.25f }, { reverbMix, 0.3f } } },
        { "Keys", "E-Piano", { { o1Wave, 0 }, { o2Wave, 0 }, { o2Oct, 1 }, { o2Detune, 0 }, { fmAmount, 0.3f }, { fType, 4 }, { aD, 1500 },
            { aS, 0.25f }, { aR, 400 }, { sLegato, 0 }, { chorusMix, 0.4f }, { reverbMix, 0.2f } } },
        { "Keys", "Orgel", { { o1Wave, 0 }, { o2Wave, 0 }, { o2Oct, 1 }, { o2Level, 0.6f }, { subLevel, 0.6f }, { fType, 4 }, { aA, 3 },
            { aR, 60 }, { chorusMix, 0.6f }, { reverbMix, 0.2f }, { levelFollow, 0.2f } } },
        { "Keys", "Glocke", { { o1Wave, 0 }, { o2Wave, 0 }, { o2Oct, 2 }, { o2Semi, 2 }, { o2Detune, 0 }, { fmAmount, 0.6f }, { fType, 4 },
            { aA, 1 }, { aD, 2000 }, { aS, 0 }, { aR, 1500 }, { sLegato, 0 }, { reverbMix, 0.45f }, { reverbSize, 0.85f } } },
        { "Keys", "Marimba", { { o1Wave, 0 }, { o2Wave, 0 }, { o2Oct, 2 }, { fmAmount, 0.15f }, { fType, 4 }, { aA, 1 }, { aD, 350 },
            { aS, 0 }, { aR, 300 }, { sLegato, 0 }, { reverbMix, 0.2f } } },
        { "Keys", "Harfe", { { o1Wave, 1 }, { o2Wave, 2 }, { o2Level, 0.25f }, { fType, 0 }, { fCutoff, 1200 }, { fEnvAmt, 0.5f }, { fD, 600 },
            { fS, 0 }, { aD, 1800 }, { aS, 0 }, { aR, 900 }, { sLegato, 0 }, { reverbMix, 0.4f } } },

        // ------------------------------------------------ Instrument-artig
        { "Instrument", "Floete", { { o1Wave, 1 }, { noiseLevel, 0.05f }, { fType, 0 }, { fCutoff, 2000 }, { fKeyTrack, 0.8f }, { aA, 50 },
            { aR, 150 }, { lfoVib, 14 }, { lfoRate, 5.0f }, { lfoDelay, 400 }, { levelFollow, 0.9f }, { reverbMix, 0.3f } } },
        { "Instrument", "Klarinette", { { o1Wave, 3 }, { fType, 0 }, { fCutoff, 1400 }, { fKeyTrack, 0.7f }, { fReso, 0.1f }, { aA, 40 },
            { aR, 120 }, { lfoVib, 6 }, { lfoDelay, 600 }, { levelFollow, 0.85f }, { reverbMix, 0.25f } } },
        { "Instrument", "Oboe", { { o1Wave, 4 }, { pulseWidth, 0.15f }, { fType, 2 }, { fCutoff, 1500 }, { fReso, 0.35f }, { fKeyTrack, 0.6f },
            { aA, 40 }, { aR, 120 }, { lfoVib, 10 }, { lfoDelay, 500 }, { levelFollow, 0.85f }, { reverbMix, 0.25f } } },
        { "Instrument", "Trompete", { { o1Wave, 2 }, { fType, 1 }, { fCutoff, 700 }, { fEnvAmt, 0.45f }, { fA, 70 }, { fD, 300 }, { fS, 0.6f },
            { fKeyTrack, 0.6f }, { aA, 30 }, { aR, 100 }, { lfoVib, 12 }, { lfoDelay, 500 }, { levelFollow, 0.8f }, { reverbMix, 0.2f } } },
        { "Instrument", "Cello", { { o1Wave, 2 }, { o1Oct, -1 }, { o2Wave, 4 }, { o2Oct, -1 }, { pulseWidth, 0.35f }, { o2Level, 0.35f },
            { fType, 0 }, { fCutoff, 1200 }, { fKeyTrack, 0.5f }, { aA, 120 }, { aR, 300 }, { lfoVib, 16 }, { lfoRate, 5.2f },
            { lfoDelay, 400 }, { levelFollow, 0.9f }, { reverbMix, 0.35f } } },
        { "Instrument", "Saxophon-artig", { { o1Wave, 2 }, { o2Wave, 4 }, { pulseWidth, 0.3f }, { o2Level, 0.4f }, { noiseLevel, 0.04f },
            { fType, 2 }, { fCutoff, 1100 }, { fReso, 0.3f }, { fEnvAmt, 0.3f }, { fKeyTrack, 0.6f }, { fDrive, 0.3f }, { aA, 35 },
            { lfoVib, 14 }, { lfoDelay, 350 }, { levelFollow, 0.9f }, { reverbMix, 0.25f } } },

        // ------------------------------------------------ Effekte / Spezial
        { "Spezial", "Dub-Sirene", { { o1Wave, 3 }, { fType, 0 }, { fCutoff, 3000 }, { lfoVib, 100 }, { lfoRate, 4.0f }, { lfoDelay, 0 },
            { delayMix, 0.55f }, { delayFb, 0.65f }, { delayTime, 428 }, { reverbMix, 0.3f } } },
        { "Spezial", "Laser", { { o1Wave, 2 }, { fType, 1 }, { fCutoff, 200 }, { fReso, 0.8f }, { fEnvAmt, 1.0f }, { fD, 120 }, { fS, 0 },
            { sGlide, 250 }, { sLegato, 0 }, { delayMix, 0.3f } } },
        { "Spezial", "Robo-Stimme", { { o1Wave, 4 }, { pulseWidth, 0.1f }, { o2Wave, 2 }, { o2Oct, -1 }, { fType, 2 }, { fCutoff, 800 },
            { fReso, 0.7f }, { lfoFilter, 0.6f }, { lfoRate, 7.0f }, { lfoDelay, 0 }, { levelFollow, 1.0f } } },
        { "Spezial", "Rausch-Wind", { { o1Wave, 6 }, { o1Level, 0.5f }, { fType, 2 }, { fCutoff, 1000 }, { fKeyTrack, 1.0f }, { fReso, 0.85f },
            { aA, 200 }, { aR, 800 }, { levelFollow, 1.0f }, { reverbMix, 0.5f } } },
        { "Spezial", "Ufo", { { o1Wave, 0 }, { o2Wave, 0 }, { o2Semi, 5 }, { o2Detune, 30 }, { fmAmount, 0.7f }, { fType, 4 }, { lfoVib, 60 },
            { lfoRate, 9.0f }, { lfoDelay, 0 }, { sGlide, 200 }, { delayMix, 0.4f }, { delayFb, 0.6f }, { reverbMix, 0.4f } } },
        { "Spezial", "Retro Game Bass", { { o1Wave, 1 }, { o1Oct, -1 }, { fType, 4 }, { aA, 1 }, { aR, 20 }, { levelFollow, 0 }, { reverbMix, 0 } } },
    };
    return presets;
}

void applySynthPreset (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const auto& all = synthPresets();
    if (index < 0 || index >= (int) all.size()) return;

    auto set = [&] (const juce::String& id, float realValue, bool useDefault)
    {
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        {
            const float norm = useDefault ? p->getDefaultValue() : p->convertTo0to1 (realValue);
            p->beginChangeGesture();
            p->setValueNotifyingHost (norm);
            p->endChangeGesture();
        }
    };

    for (auto& id : synthParameterIds())
        set (id, 0.0f, true);
    for (auto& [id, v] : all[(size_t) index].values)
        set (id, v, false);
}
