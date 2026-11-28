#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

juce::String deText (const juce::String& asciiGerman);   // "Lautstaerke" -> "Lautstärke"

class TonfangLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TonfangLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawTabButton (juce::TabBarButton&, juce::Graphics&, bool isMouseOver, bool isMouseDown) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (14.0f)); }

    static const juce::Colour bg, panel, panelLight, accent, accent2, text, textDim;
};

// A page of automatically generated controls (knobs, combos, toggles)
class ParamPage : public juce::Component
{
public:
    struct Section { juce::String title; juce::StringArray ids; };
    ParamPage (juce::AudioProcessorValueTreeState&, std::vector<Section>);
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    struct Control
    {
        juce::String id;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
    };
    struct SectionUI { juce::String title; std::vector<Control*> controls; juce::Rectangle<int> bounds; };

    std::vector<std::unique_ptr<Control>> controls;
    std::vector<SectionUI> sections;
};

class PitchTrace : public juce::Component
{
public:
    PitchTrace (TonfangProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    TonfangProcessor& proc;
    float centre = 60.0f;
};

class NoteDisplay : public juce::Component
{
public:
    NoteDisplay (TonfangProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    TonfangProcessor& proc;
    float shownLevel = -100.0f;
};

class TonfangEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TonfangEditor (TonfangProcessor&);
    ~TonfangEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetBox();
    void saveState();
    void loadState();

    TonfangProcessor& proc;
    TonfangLookAndFeel lnf;

    juce::Label title, subtitle, portStatus, hint;
    juce::ComboBox modeBox, presetBox, keyBox, scaleBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt, keyAtt, scaleAtt;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" }, saveButton, loadButton, calibrateButton;
    std::unique_ptr<juce::FileChooser> chooser;

    NoteDisplay noteDisplay;
    PitchTrace trace;
    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonfangEditor)
};
