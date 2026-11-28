// Loads the built VST3 like a DAW would, feeds a sung-like melody, checks MIDI output.
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::printf ("usage: HostTest <plugin.vst3>\n"); return 2; }
    juce::VST3PluginFormat fmt;
    juce::OwnedArray<juce::PluginDescription> descs;
    fmt.findAllTypesForFile (descs, argv[1]);
    if (descs.isEmpty()) { std::printf ("FAIL: no plugin found\n"); return 1; }
    std::printf ("Found: %s by %s, producesMidi=%d\n", descs[0]->name.toRawUTF8(), descs[0]->manufacturerName.toRawUTF8(), 1);
    juce::String err;
    auto inst = fmt.createInstanceFromDescription (*descs[0], 48000.0, 256, err);
    if (! inst) { std::printf ("FAIL: %s\n", err.toRawUTF8()); return 1; }
    std::printf ("Instance OK, params=%d, in=%d out=%d, producesMidi=%d\n", (int) inst->getParameters().size(),
                 inst->getTotalNumInputChannels(), inst->getTotalNumOutputChannels(), (int) inst->producesMidi());
    inst->prepareToPlay (48000.0, 256);

    juce::AudioBuffer<float> buf (std::max (2, inst->getTotalNumOutputChannels()), 256);
    juce::MidiBuffer midi;
    const int notes[] = { 60, 64, 67, 72 };
    double phase = 0; int ons = 0, offs = 0; float peak = 0;
    for (int b = 0; b < 48000 * 4 / 256; ++b)
    {
        for (int i = 0; i < 256; ++i)
        {
            const int n = b * 256 + i;
            const int idx = n / 48000;
            const double hz = 440.0 * std::pow (2.0, (notes[idx % 4] - 69) / 12.0);
            phase += hz / 48000.0;
            float s = 0; for (int h = 1; h < 8; ++h) s += (float) std::sin (6.2831853 * h * phase) / h;
            const float g = (n % 48000) < 36000 ? 0.2f : 0.0f;
            for (int c = 0; c < buf.getNumChannels(); ++c) buf.setSample (c, i, s * g);
        }
        midi.clear();
        inst->processBlock (buf, midi);
        peak = std::max (peak, buf.getMagnitude (0, 256));
        for (const auto meta : midi)
        {
            auto m = meta.getMessage();
            if (m.isNoteOn()) { ++ons; std::printf ("  t=%.3fs NOTE ON %s\n", (b * 256 + meta.samplePosition) / 48000.0, juce::MidiMessage::getMidiNoteName (m.getNoteNumber(), true, true, 3).toRawUTF8()); }
            if (m.isNoteOff()) ++offs;
        }
    }
    // state round trip
    juce::MemoryBlock state; inst->getStateInformation (state); inst->setStateInformation (state.getData(), (int) state.getSize());
    // open + close the editor
    std::unique_ptr<juce::AudioProcessorEditor> ed (inst->createEditorIfNeeded());
    std::printf ("Editor: %s %dx%d\n", ed ? "OK" : "none", ed ? ed->getWidth() : 0, ed ? ed->getHeight() : 0);
    ed = nullptr;
    inst->releaseResources();
    std::printf ("Result: %d note-ons, %d note-offs, synth output peak %.3f, state %d bytes\n", ons, offs, peak, (int) state.getSize());
    const bool ok = ons == 4 && offs == 4 && peak > 0.01f;
    std::printf (ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
