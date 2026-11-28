// Renders the editor (each tab) to PNG after feeding a synthetic melody. Dev tool only.
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp");
    TonfangProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 256);
    proc.prepareToPlay (48000.0, 256);
    proc.apvts.getParameter (PID::scale)->setValueNotifyingHost (proc.apvts.getParameter (PID::scale)->convertTo0to1 (1));

    juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
    double phase = 0; const int notes[] = { 60, 62, 64, 65, 67, 65, 64, 62, 60 };
    for (int b = 0; b < 48000 * 3 / 256; ++b)
    {
        for (int i = 0; i < 256; ++i)
        {
            const int idx = (b * 256 + i) / 16000;
            const double t = (b * 256 + i) / 48000.0;
            const double hz = 440.0 * std::pow (2.0, (notes[idx % 9] + 0.15 * std::sin (t * 6.0 * 6.28) - 69) / 12.0);
            phase += hz / 48000.0;
            float s = 0; for (int h = 1; h < 8; ++h) s += (float) std::sin (6.2831853 * h * phase) / h;
            const float gate = std::fmod (t, 0.333) < 0.28 ? 0.25f : 0.0f;
            buf.setSample (0, i, s * gate); buf.setSample (1, i, s * gate);
        }
        proc.processBlock (buf, midi);
    }

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setVisible (true);
    auto* tabs = [&]() -> juce::TabbedComponent* {
        for (auto* c : ed->getChildren()) if (auto* t = dynamic_cast<juce::TabbedComponent*> (c)) return t; return nullptr; }();
    for (int i = 0; i < (tabs ? tabs->getNumTabs() : 1); ++i)
    {
        if (tabs) tabs->setCurrentTabIndex (i);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png; auto f = outDir.getChildFile ("tab" + juce::String (i) + ".png");
        f.deleteFile(); juce::FileOutputStream os (f); png.writeImageToStream (img, os);
    }
    ed = nullptr;
    return 0;
}
