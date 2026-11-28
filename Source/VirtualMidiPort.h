#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <array>

// A virtual MIDI output device ("Tonfang MIDI") that DAWs such as Logic Pro
// can record from. Messages are pushed from the audio thread into a lock-free
// FIFO and delivered by a background thread. Available on macOS and Linux;
// Windows has no virtual MIDI ports (use loopMIDI + Standalone there).
class VirtualMidiPort : private juce::Thread
{
public:
    VirtualMidiPort();
    ~VirtualMidiPort() override;

    static bool isSupported();

    // Call from the message thread
    void setEnabled (bool shouldBeEnabled, const juce::String& name);
    bool isOpen() const { return open.load(); }

    // Call from the audio thread (real-time safe)
    void push (const juce::MidiMessage& m);

private:
    void run() override;

    struct Msg { juce::uint8 data[3]; juce::uint8 size; };
    std::array<Msg, 4096> buffer;
    juce::AbstractFifo fifo { 4096 };

    std::unique_ptr<juce::MidiOutput> output;
    juce::CriticalSection outputLock;
    std::atomic<bool> open { false };
    juce::WaitableEvent wake;
};
