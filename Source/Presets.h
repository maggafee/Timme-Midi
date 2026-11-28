#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

struct SynthPreset
{
    juce::String category, name;
    std::vector<std::pair<const char*, float>> values;   // parameter id -> real value
};

const std::vector<SynthPreset>& synthPresets();

// Resets all synth parameters to default, then applies the preset.
void applySynthPreset (juce::AudioProcessorValueTreeState& apvts, int index);
