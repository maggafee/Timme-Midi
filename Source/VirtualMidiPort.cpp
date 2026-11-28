#include "VirtualMidiPort.h"

VirtualMidiPort::VirtualMidiPort() : juce::Thread ("Tonfang virtual MIDI") {}

VirtualMidiPort::~VirtualMidiPort()
{
    signalThreadShouldExit();
    wake.signal();
    stopThread (1000);
    const juce::ScopedLock sl (outputLock);
    output.reset();
}

bool VirtualMidiPort::isSupported()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_IOS
    return true;
   #else
    return false;
   #endif
}

void VirtualMidiPort::setEnabled (bool shouldBeEnabled, const juce::String& name)
{
    if (shouldBeEnabled == open.load()) return;

    if (shouldBeEnabled)
    {
       #if JUCE_MAC || JUCE_LINUX || JUCE_IOS
        auto dev = juce::MidiOutput::createNewDevice (name);
        if (dev != nullptr)
        {
            {
                const juce::ScopedLock sl (outputLock);
                output = std::move (dev);
            }
            open.store (true);
            if (! isThreadRunning())
                startThread (juce::Thread::Priority::high);
        }
       #else
        juce::ignoreUnused (name);
       #endif
    }
    else
    {
        open.store (false);
        const juce::ScopedLock sl (outputLock);
        output.reset();
    }
}

void VirtualMidiPort::push (const juce::MidiMessage& m)
{
    if (! open.load(std::memory_order_relaxed)) return;
    const int size = m.getRawDataSize();
    if (size < 1 || size > 3) return;

    int s1, n1, s2, n2;
    fifo.prepareToWrite (1, s1, n1, s2, n2);
    if (n1 + n2 < 1) return;   // full: drop
    auto& slot = buffer[(size_t) (n1 > 0 ? s1 : s2)];
    std::memcpy (slot.data, m.getRawData(), (size_t) size);
    slot.size = (juce::uint8) size;
    fifo.finishedWrite (1);
    wake.signal();
}

void VirtualMidiPort::run()
{
    while (! threadShouldExit())
    {
        wake.wait (5);
        int s1, n1, s2, n2;
        const int ready = fifo.getNumReady();
        if (ready == 0) continue;
        fifo.prepareToRead (ready, s1, n1, s2, n2);
        {
            const juce::ScopedLock sl (outputLock);
            auto send = [this] (int start, int num)
            {
                for (int i = 0; i < num; ++i)
                {
                    const auto& m = buffer[(size_t) (start + i)];
                    if (output != nullptr)
                        output->sendMessageNow (juce::MidiMessage (m.data, (int) m.size));
                }
            };
            send (s1, n1);
            send (s2, n2);
        }
        fifo.finishedRead (n1 + n2);
    }
}
