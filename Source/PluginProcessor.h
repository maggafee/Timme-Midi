#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "VoiceTracker.h"
#include "Synth.h"
#include "VirtualMidiPort.h"

class TonfangProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TonfangProcessor();
    ~TonfangProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Tonfang"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- used by the editor
    juce::AudioProcessorValueTreeState apvts;
    VoiceTracker tracker;
    std::atomic<int> currentPreset { 0 };
    void loadSynthPreset (int index);
    void startCalibration() { tracker.startCalibration (2.0); }
    bool isVirtualPortOpen() const { return virtualPort.isOpen(); }
    juce::String getVirtualPortName() const { return virtualPortName; }

    juce::ValueTree exportFullState();
    void importFullState (const juce::ValueTree& tree);

private:
    void timerCallback() override;
    void readSettings (TrackerSettings& t, SynthParams& sp);

    struct Sink : MidiSink
    {
        juce::MidiBuffer* buffer = nullptr;
        VirtualMidiPort* port = nullptr;
        void emit (const juce::MidiMessage& m, int offset) override
        {
            if (buffer) buffer->addEvent (m, offset);
            if (port) port->push (m);
        }
    } sink;

    Synth synth;
    VirtualMidiPort virtualPort;
    juce::String virtualPortName;
    std::vector<PerfEvent> perf;
    juce::AudioBuffer<float> monoBuffer, synthBuffer;

    std::unordered_map<std::string, std::atomic<float>*> raw;
    float get (const char* id) const { return raw.at (id)->load(); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonfangProcessor)
};
