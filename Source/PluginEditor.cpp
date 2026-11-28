#include "PluginEditor.h"
#include "Presets.h"
#include "Scales.h"

// ============================================================ text helpers
juce::String deText (const juce::String& s)
{
    static const std::pair<const char*, const char*> words[] = {
        { "Verstaerkung", "Verst\xc3\xa4rkung" }, { "verstaerkung", "verst\xc3\xa4rkung" }, { "Hoechste", "H\xc3\xb6\x63hste" }, { "Glaettung", "Gl\xc3\xa4ttung" },
        { "Lautstaerke", "Lautst\xc3\xa4rke" },  { "Abhoeren", "Abh\xc3\xb6ren" },     { "Groesse", "Gr\xc3\xb6\xc3\x9f" "e" },
        { "Saege", "S\xc3\xa4ge" },              { "Flaeche", "Fl\xc3\xa4\x63he" },    { "Huellkurve", "H\xc3\xbcllkurve" },
        { "Floete", "Fl\xc3\xb6te" },            { "Halbtoene", "Halbt\xc3\xb6ne" },    { "Toene", "T\xc3\xb6ne" },
        { "Oberflaeche", "Oberfl\xc3\xa4\x63he" }, { "waehle", "w\xc3\xa4hle" },
        { "verfuegbar", "verf\xc3\xbcgbar" }, { "zurueck", "zur\xc3\xbc\x63k" }, { "darueber", "dar\xc3\xbc\x62\x65r" },
        { "Gruen", "Gr\xc3\xbcn" }, { "Tonhoehe", "Tonh\xc3\xb6he" }, { " fuer ", " f\xc3\xbcr " },
    };
    juce::String r = s;
    for (auto& [a, b] : words)
        r = r.replace (a, juce::String (juce::CharPointer_UTF8 (b)));
    return r;
}

// ============================================================ Look & feel
const juce::Colour TonfangLookAndFeel::bg         { 0xff14161c };
const juce::Colour TonfangLookAndFeel::panel      { 0xff1d2029 };
const juce::Colour TonfangLookAndFeel::panelLight { 0xff2a2e3a };
const juce::Colour TonfangLookAndFeel::accent     { 0xff2ee6c5 };   // mint
const juce::Colour TonfangLookAndFeel::accent2    { 0xffff8a3d };   // orange
const juce::Colour TonfangLookAndFeel::text       { 0xffe8eaf0 };
const juce::Colour TonfangLookAndFeel::textDim    { 0xff8a90a0 };

TonfangLookAndFeel::TonfangLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Label::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, panelLight);
    setColour (juce::ComboBox::outlineColourId, panelLight.brighter (0.15f));
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.25f));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, accent2);
    setColour (juce::TextButton::buttonColourId, panelLight);
    setColour (juce::TextButton::buttonOnColourId, accent.darker (0.3f));
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, bg);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::TabbedComponent::backgroundColourId, panel);
    setColour (juce::TabbedComponent::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedButtonBar::tabOutlineColourId, juce::Colours::transparentBlack);
}

void TonfangLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                           float start, float end, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float size = juce::jmin (b.getWidth(), b.getHeight());
    b = b.withSizeKeepingCentre (size, size);
    const auto c = b.getCentre();
    const float r = size * 0.5f;
    const float angle = start + pos * (end - start);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - 3, r - 3, 0, start, end, true);
    g.setColour (panelLight.brighter (0.1f));
    g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r - 3, r - 3, 0, start, angle, true);
    g.setColour (accent);
    g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (panelLight);
    g.fillEllipse (b.reduced (8.0f));
    juce::Path tick;
    tick.addRoundedRectangle (-1.5f, -(r - 10.0f), 3.0f, (r - 10.0f) * 0.55f, 1.5f);
    g.setColour (text);
    g.fillPath (tick, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void TonfangLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto sw = r.removeFromLeft (40.0f).withSizeKeepingCentre (34.0f, 18.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent.withAlpha (0.85f) : panelLight.brighter (highlighted ? 0.15f : 0.0f));
    g.fillRoundedRectangle (sw, 9.0f);
    g.setColour (on ? bg : textDim);
    const float kx = on ? sw.getRight() - 16.0f : sw.getX() + 2.0f;
    g.fillEllipse (kx, sw.getY() + 2.0f, 14.0f, 14.0f);
    g.setColour (text);
    g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText (b.getButtonText(), r.toNearestInt().withTrimmedLeft (4), juce::Justification::centredLeft, 2);
}

void TonfangLookAndFeel::drawTabButton (juce::TabBarButton& b, juce::Graphics& g, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f, 3.0f);
    const bool front = b.isFrontTab();
    g.setColour (front ? accent.withAlpha (0.18f) : (over ? panelLight : panel));
    g.fillRoundedRectangle (r, 6.0f);
    if (front)
    {
        g.setColour (accent);
        g.fillRoundedRectangle (r.removeFromBottom (3.0f).reduced (8.0f, 0), 1.5f);
    }
    g.setColour (front ? text : textDim);
    g.setFont (juce::FontOptions (13.5f, front ? juce::Font::bold : juce::Font::plain));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1);
}

// ============================================================ ParamPage
ParamPage::ParamPage (juce::AudioProcessorValueTreeState& apvts, std::vector<Section> secs)
{
    for (auto& s : secs)
    {
        SectionUI ui; ui.title = deText (s.title);
        for (auto& id : s.ids)
        {
            auto* param = apvts.getParameter (id);
            if (param == nullptr) { jassertfalse; continue; }
            auto c = std::make_unique<Control>();
            c->id = id;
            const auto name = deText (param->getName (64));

            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
            {
                c->combo = std::make_unique<juce::ComboBox>();
                int i = 1;
                for (auto& item : choice->choices) c->combo->addItem (deText (item), i++);
                c->ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, id, *c->combo);
                addAndMakeVisible (*c->combo);
                c->label = std::make_unique<juce::Label> ("", name);
            }
            else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
            {
                c->toggle = std::make_unique<juce::ToggleButton> (name);
                c->ba = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, id, *c->toggle);
                addAndMakeVisible (*c->toggle);
            }
            else
            {
                c->slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
                c->slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
                c->slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
                c->sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, *c->slider);
                c->slider->setDoubleClickReturnValue (true, (double) dynamic_cast<juce::RangedAudioParameter*> (param)
                                                             ->convertFrom0to1 (param->getDefaultValue()));
                c->slider->setTooltip (name);
                addAndMakeVisible (*c->slider);
                c->label = std::make_unique<juce::Label> ("", name);
            }
            if (c->label)
            {
                c->label->setJustificationType (juce::Justification::centred);
                c->label->setColour (juce::Label::textColourId, TonfangLookAndFeel::textDim);
                c->label->setFont (juce::FontOptions (12.0f));
                c->label->setMinimumHorizontalScale (0.7f);
                addAndMakeVisible (*c->label);
            }
            ui.controls.push_back (c.get());
            controls.push_back (std::move (c));
        }
        sections.push_back (std::move (ui));
    }
}

void ParamPage::resized()
{
    constexpr int knobW = 86, knobH = 104, comboW = 176, comboH = 50, toggleW = 190, toggleH = 30;
    constexpr int pad = 10, titleH = 22;
    const int areaW = getWidth() - 2 * pad;
    int x = pad, y = pad, rowH = 0;

    for (auto& s : sections)
    {
        // Lay out controls inside the section: combos/toggles stack in a column on the left,
        // knobs flow to the right.
        int stackW = 0, stackH = 0, knobs = 0;
        for (auto* c : s.controls)
        {
            if (c->combo)  { stackW = std::max (stackW, comboW);  stackH += comboH; }
            else if (c->toggle) { stackW = std::max (stackW, toggleW); stackH += toggleH; }
            else ++knobs;
        }
        const int maxKnobCols = std::max (1, (areaW - stackW - 2 * pad) / knobW);
        const int knobCols = std::min (knobs, maxKnobCols);
        const int knobRows = knobCols > 0 ? (knobs + knobCols - 1) / knobCols : 0;
        const int w = stackW + knobCols * knobW + 2 * pad + (stackW > 0 && knobCols > 0 ? pad : 0);
        const int h = titleH + std::max (stackH, knobRows * knobH) + pad;

        if (x + w > getWidth() - pad && x > pad) { x = pad; y += rowH + pad; rowH = 0; }
        s.bounds = { x, y, w, h };

        int sy = y + titleH, kx = x + pad + stackW + (stackW > 0 ? pad : 0), kcol = 0, krow = 0;
        for (auto* c : s.controls)
        {
            if (c->combo)
            {
                c->label->setBounds (x + pad, sy, comboW, 16);
                c->combo->setBounds (x + pad, sy + 17, comboW, 26);
                sy += comboH;
            }
            else if (c->toggle)
            {
                c->toggle->setBounds (x + pad, sy + 2, toggleW, toggleH - 4);
                sy += toggleH;
            }
            else
            {
                const int cx = kx + kcol * knobW, cy = y + titleH + krow * knobH;
                c->label->setBounds (cx, cy, knobW, 16);
                c->slider->setBounds (cx + 4, cy + 16, knobW - 8, knobH - 20);
                if (++kcol >= knobCols) { kcol = 0; ++krow; }
            }
        }
        x += w + pad;
        rowH = std::max (rowH, h);
    }
}

void ParamPage::paint (juce::Graphics& g)
{
    g.fillAll (TonfangLookAndFeel::panel);
    for (auto& s : sections)
    {
        auto r = s.bounds.toFloat();
        g.setColour (TonfangLookAndFeel::bg.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (TonfangLookAndFeel::accent2);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (s.title, s.bounds.withHeight (22).reduced (10, 0), juce::Justification::centredLeft);
    }
}

// ============================================================ PitchTrace
void PitchTrace::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (TonfangLookAndFeel::panel);
    g.fillRoundedRectangle (r, 8.0f);
    r = r.reduced (6.0f);

    auto& t = proc.tracker;
    const int write = t.historyWrite.load (std::memory_order_acquire);
    const int N = VoiceTracker::historySize;
    const int shown = 600;   // ~2.4 s

    // auto-centre on recent pitch
    float sum = 0; int cnt = 0;
    for (int i = 0; i < 120; ++i)
    {
        const auto& h = t.history[(size_t) ((write - 1 - i + N) % N)];
        if (h.pitch > 0) { sum += h.pitch; ++cnt; }
    }
    if (cnt > 0) centre += (sum / cnt - centre) * 0.08f;
    const float span = 26.0f;
    const float lo = centre - span * 0.5f, hi = centre + span * 0.5f;
    auto yFor = [&] (float p) { return r.getBottom() - (p - lo) / (hi - lo) * r.getHeight(); };

    ScaleMask mask;
    mask.set ((int) proc.apvts.getRawParameterValue (PID::key)->load(),
              (int) proc.apvts.getRawParameterValue (PID::scale)->load());

    g.saveState();
    g.reduceClipRegion (r.toNearestInt());
    for (int n = (int) std::floor (lo); n <= (int) std::ceil (hi); ++n)
    {
        const float y = yFor ((float) n);
        const float h = r.getHeight() / (hi - lo);
        if (mask.contains (n))
        {
            g.setColour (TonfangLookAndFeel::panelLight.withAlpha (n % 12 == mask.root ? 0.95f : 0.55f));
            g.fillRect (juce::Rectangle<float> (r.getX() + 34, y - h * 0.5f, r.getWidth() - 34, h - 1.0f));
        }
        if (n % 12 == 0 || n % 12 == mask.root)
        {
            g.setColour (TonfangLookAndFeel::textDim);
            g.setFont (juce::FontOptions (10.5f));
            g.drawText (juce::MidiMessage::getMidiNoteName (n, true, true, 3), juce::Rectangle<float> (r.getX(), y - 7, 32, 14),
                        juce::Justification::centredLeft);
        }
    }

    const float dx = (r.getWidth() - 36) / (float) shown;
    // output (sounding) notes: thick orange
    for (int i = 0; i < shown; ++i)
    {
        const auto& h = t.history[(size_t) ((write - shown + i + N) % N)];
        if (h.outPitch < 0) continue;
        const float x = r.getX() + 36 + i * dx;
        g.setColour (TonfangLookAndFeel::accent2.withAlpha (0.9f));
        g.fillRect (x, yFor (h.outPitch) - 3.0f, dx + 0.6f, 6.0f);
    }
    // raw detected pitch: thin mint line
    juce::Path raw; bool started = false;
    for (int i = 0; i < shown; ++i)
    {
        const auto& h = t.history[(size_t) ((write - shown + i + N) % N)];
        const float x = r.getX() + 36 + i * dx;
        if (h.pitch < 0) { started = false; continue; }
        const float y = yFor (h.pitch);
        if (! started) { raw.startNewSubPath (x, y); started = true; }
        else raw.lineTo (x, y);
    }
    g.setColour (TonfangLookAndFeel::accent);
    g.strokePath (raw, juce::PathStrokeType (1.6f));
    g.restoreState();

    g.setColour (TonfangLookAndFeel::textDim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (deText ("Gruen: gesungene Tonhoehe   Orange: gesendete MIDI-Note"),
                getLocalBounds().reduced (12, 6), juce::Justification::topRight);
}

// ============================================================ NoteDisplay
void NoteDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (TonfangLookAndFeel::panel);
    g.fillRoundedRectangle (r, 8.0f);
    auto area = getLocalBounds().reduced (12);

    auto& t = proc.tracker;
    const int note = t.uiNote.load();
    const float pitch = t.uiPitch.load();
    const float freq = t.uiFrequency.load();
    const float level = t.uiLevelDb.load();
    shownLevel = level > shownLevel ? level : shownLevel - 1.5f;

    g.setColour (TonfangLookAndFeel::textDim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("MIDI-NOTE", area.removeFromTop (16), juce::Justification::centredLeft);

    auto big = area.removeFromTop (78);
    g.setColour (note >= 0 ? TonfangLookAndFeel::accent2 : TonfangLookAndFeel::panelLight.brighter (0.3f));
    g.setFont (juce::FontOptions (64.0f, juce::Font::bold));
    g.drawText (note >= 0 ? juce::MidiMessage::getMidiNoteName (note, true, true, 3) : juce::String ("--"),
                big, juce::Justification::centredLeft);

    // sung pitch + cents meter
    auto line = area.removeFromTop (20);
    g.setColour (TonfangLookAndFeel::text);
    g.setFont (juce::FontOptions (13.0f));
    juce::String sung = "Gesungen: --";
    float cents = 0.0f;
    if (pitch > 0)
    {
        const int nearest = (int) std::lround (pitch);
        cents = (pitch - (float) nearest) * 100.0f;
        sung = "Gesungen: " + juce::MidiMessage::getMidiNoteName (nearest, true, true, 3)
             + "  " + (cents >= 0 ? "+" : "") + juce::String ((int) std::lround (cents)) + " ct"
             + "   " + juce::String (freq, 1) + " Hz";
    }
    g.drawText (sung, line, juce::Justification::centredLeft);

    area.removeFromTop (6);
    auto meter = area.removeFromTop (14).toFloat();
    g.setColour (TonfangLookAndFeel::panelLight);
    g.fillRoundedRectangle (meter, 4.0f);
    g.setColour (TonfangLookAndFeel::textDim);
    g.fillRect (meter.getCentreX() - 0.5f, meter.getY(), 1.0f, meter.getHeight());
    if (pitch > 0)
    {
        const float x = meter.getCentreX() + cents / 50.0f * meter.getWidth() * 0.5f;
        g.setColour (std::abs (cents) < 15 ? TonfangLookAndFeel::accent : TonfangLookAndFeel::accent2);
        g.fillRoundedRectangle (x - 4.0f, meter.getY() - 2.0f, 8.0f, meter.getHeight() + 4.0f, 3.0f);
    }

    area.removeFromTop (14);
    g.setColour (TonfangLookAndFeel::textDim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (deText ("PEGEL & GATE"), area.removeFromTop (16), juce::Justification::centredLeft);
    auto lv = area.removeFromTop (16).toFloat();
    g.setColour (TonfangLookAndFeel::panelLight);
    g.fillRoundedRectangle (lv, 4.0f);
    auto toX = [&] (float db) { return lv.getX() + juce::jlimit (0.0f, 1.0f, (db + 80.0f) / 80.0f) * lv.getWidth(); };
    const bool gateOpen = t.uiGateOpen.load();
    g.setColour (gateOpen ? TonfangLookAndFeel::accent : TonfangLookAndFeel::textDim);
    g.fillRoundedRectangle (lv.withRight (toX (shownLevel)), 4.0f);
    const float gateDb = proc.apvts.getRawParameterValue (PID::gate)->load();
    g.setColour (TonfangLookAndFeel::accent2);
    g.fillRect (toX (gateDb) - 1.0f, lv.getY() - 3.0f, 2.0f, lv.getHeight() + 6.0f);

    area.removeFromTop (4);
    g.setColour (TonfangLookAndFeel::textDim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String (shownLevel, 1) + " dB   (Gate " + juce::String (gateDb, 1) + " dB)",
                area.removeFromTop (14), juce::Justification::centredLeft);
}

// ============================================================ Editor
TonfangEditor::TonfangEditor (TonfangProcessor& p)
    : AudioProcessorEditor (p), proc (p), noteDisplay (p), trace (p)
{
    setLookAndFeel (&lnf);

    title.setText ("TONFANG", juce::dontSendNotification);
    title.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, TonfangLookAndFeel::accent);
    subtitle.setText (deText ("Stimme -> MIDI in Echtzeit"), juce::dontSendNotification);
    subtitle.setColour (juce::Label::textColourId, TonfangLookAndFeel::textDim);
    addAndMakeVisible (title);
    addAndMakeVisible (subtitle);

    for (auto& item : Choices::modes()) modeBox.addItem (deText (item), modeBox.getNumItems() + 1);
    modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, PID::mode, modeBox);
    for (auto& item : Choices::keys()) keyBox.addItem (item, keyBox.getNumItems() + 1);
    keyAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, PID::key, keyBox);
    for (auto& item : Choices::scales()) scaleBox.addItem (deText (item), scaleBox.getNumItems() + 1);
    scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, PID::scale, scaleBox);
    addAndMakeVisible (modeBox);
    addAndMakeVisible (keyBox);
    addAndMakeVisible (scaleBox);

    refreshPresetBox();
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.currentPreset.load()) proc.loadSynthPreset (idx);
    };
    prevPreset.onClick = [this]
    {
        const int n = (int) synthPresets().size();
        presetBox.setSelectedId ((proc.currentPreset.load() - 1 + n) % n + 1);
    };
    nextPreset.onClick = [this]
    {
        const int n = (int) synthPresets().size();
        presetBox.setSelectedId ((proc.currentPreset.load() + 1) % n + 1);
    };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevPreset);
    addAndMakeVisible (nextPreset);

    saveButton.setButtonText ("Speichern");
    loadButton.setButtonText ("Laden");
    saveButton.onClick = [this] { saveState(); };
    loadButton.onClick = [this] { loadState(); };
    addAndMakeVisible (saveButton);
    addAndMakeVisible (loadButton);

    calibrateButton.setButtonText ("Gate kalibrieren");
    calibrateButton.setTooltip (deText ("2 Sekunden still sein: misst das Grundrauschen und setzt das Gate knapp darueber."));
    calibrateButton.onClick = [this] { proc.startCalibration(); };
    addAndMakeVisible (calibrateButton);

    portStatus.setFont (juce::FontOptions (12.0f));
    portStatus.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (portStatus);

    hint.setFont (juce::FontOptions (11.5f));
    hint.setColour (juce::Label::textColourId, TonfangLookAndFeel::textDim);
    hint.setText (deText ("Tipp: Doppelklick auf einen Regler setzt ihn zurueck."), juce::dontSendNotification);
    addAndMakeVisible (hint);

    addAndMakeVisible (noteDisplay);
    addAndMakeVisible (trace);

    using S = ParamPage::Section;
    auto& a = p.apvts;
    const auto tabCol = TonfangLookAndFeel::panel;
    tabs.setTabBarDepth (34);
    tabs.addTab ("Erkennung", tabCol, new ParamPage (a, {
        S { "Eingang", { PID::inputGain, PID::inputHpf, PID::gate, PID::gateHyst } },
        S { "Tonhoehe", { PID::minFreq, PID::maxFreq, PID::sensitivity } },
        S { "Timing", { PID::accentRetrig, PID::reaction, PID::releaseHold, PID::accentDb } } }), true);
    tabs.addTab ("Noten & Skala", tabCol, new ParamPage (a, {
        S { "Tonart & Akkorde", { PID::mode, PID::key, PID::scale, PID::chord } },
        S { "Quantisierung", { PID::fineBend, PID::noteHyst, PID::minNoteMs } },
        S { "Bereich & Stimmung", { PID::transpose, PID::tuningA4, PID::noteLow, PID::noteHigh } } }), true);
    tabs.addTab ("Legato & MPE", tabCol, new ParamPage (a, {
        S { "Theremin-Glide", { PID::glideTime, PID::glideSnap, PID::bendRange } },
        S { "MPE", { PID::mpe } } }), true);
    tabs.addTab ("Ausdruck", tabCol, new ParamPage (a, {
        S { "Velocity", { PID::velMode, PID::velFixed, PID::velMinDb, PID::velMaxDb, PID::velCurve } },
        S { "Controller", { PID::ccLevelOn, PID::ccBrightOn, PID::aftertouch, PID::ccLevelNum, PID::ccLevelMin,
                            PID::ccLevelMax, PID::ccSmooth, PID::ccBrightNum } } }), true);
    tabs.addTab ("MIDI & Abhoeren", tabCol, new ParamPage (a, {
        S { "MIDI-Ausgang", { PID::virtualPort, PID::midiChannel } },
        S { "Abhoeren", { PID::monitor, PID::synthVol, PID::dryVol } } }), true);
    tabs.addTab ("Synth: Oszillatoren", tabCol, new ParamPage (a, {
        S { "Oszillator 1", { PID::o1Wave, PID::o1Oct, PID::o1Level, PID::pulseWidth, PID::superSpread } },
        S { "Oszillator 2", { PID::o2Wave, PID::o2Oct, PID::o2Semi, PID::o2Detune, PID::o2Level, PID::fmAmount } },
        S { "Sub & Rauschen", { PID::subLevel, PID::noiseLevel } } }), true);
    tabs.addTab ("Synth: Filter & Huellkurven", tabCol, new ParamPage (a, {
        S { "Filter", { PID::fType, PID::fCutoff, PID::fReso, PID::fEnvAmt, PID::fKeyTrack, PID::fDrive } },
        S { "Lautstaerke-Huellkurve", { PID::aA, PID::aD, PID::aS, PID::aR } },
        S { "Filter-Huellkurve", { PID::fA, PID::fD, PID::fS, PID::fR } } }), true);
    tabs.addTab ("Synth: Spielweise & FX", tabCol, new ParamPage (a, {
        S { "Spielweise", { PID::sLegato, PID::sGlide, PID::levelFollow, PID::velToAmp } },
        S { "LFO", { PID::lfoRate, PID::lfoVib, PID::lfoFilter, PID::lfoDelay } },
        S { "Effekte", { PID::chorusMix, PID::delayTime, PID::delayFb, PID::delayMix, PID::reverbSize, PID::reverbMix, PID::sMaster } } }), true);
    for (int i = 0; i < tabs.getNumTabs(); ++i)
        tabs.setTabName (i, deText (tabs.getTabNames()[i]));
    addAndMakeVisible (tabs);

    setResizable (true, true);
    setResizeLimits (960, 680, 1800, 1200);
    setSize (1100, 760);
    startTimerHz (30);
}

TonfangEditor::~TonfangEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TonfangEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    juce::String lastCat;
    const auto& ps = synthPresets();
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        if (ps[(size_t) i].category != lastCat)
        {
            lastCat = ps[(size_t) i].category;
            presetBox.addSectionHeading (lastCat);
        }
        presetBox.addItem (deText (ps[(size_t) i].name), i + 1);
    }
    presetBox.setSelectedId (proc.currentPreset.load() + 1, juce::dontSendNotification);
}

void TonfangEditor::saveState()
{
    chooser = std::make_unique<juce::FileChooser> ("Einstellungen speichern",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Tonfang.tonfang"), "*.tonfang");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            if (auto xml = proc.exportFullState().createXml())
                xml->writeTo (f.withFileExtension ("tonfang"));
        });
}

void TonfangEditor::loadState()
{
    chooser = std::make_unique<juce::FileChooser> ("Einstellungen laden",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.tonfang");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            if (auto xml = juce::XmlDocument::parse (f))
            {
                proc.importFullState (juce::ValueTree::fromXml (*xml));
                presetBox.setSelectedId (proc.currentPreset.load() + 1, juce::dontSendNotification);
            }
        });
}

void TonfangEditor::timerCallback()
{
    noteDisplay.repaint();
    trace.repaint();

    if (presetBox.getSelectedId() != proc.currentPreset.load() + 1)
        presetBox.setSelectedId (proc.currentPreset.load() + 1, juce::dontSendNotification);

    const bool calibrating = proc.tracker.isCalibrating();
    calibrateButton.setButtonText (calibrating ? deText ("Bitte still sein...") : "Gate kalibrieren");
    calibrateButton.setEnabled (! calibrating);

    juce::String status;
    juce::Colour col = TonfangLookAndFeel::textDim;
    if (! VirtualMidiPort::isSupported())
        status = deText ("Virtueller MIDI-Port: unter Windows nicht verfuegbar (MIDI geht an die DAW-Spur)");
    else if (proc.isVirtualPortOpen())
    {
        status = "Virtueller MIDI-Port aktiv: \"" + proc.getVirtualPortName() + "\"";
        col = TonfangLookAndFeel::accent;
    }
    else
        status = "Virtueller MIDI-Port aus (Tab \"MIDI\" -> einschalten, z.B. fuer Logic)";
    portStatus.setText (deText (status), juce::dontSendNotification);
    portStatus.setColour (juce::Label::textColourId, col);
}

void TonfangEditor::paint (juce::Graphics& g)
{
    g.fillAll (TonfangLookAndFeel::bg);
    // header accent line
    g.setGradientFill (juce::ColourGradient (TonfangLookAndFeel::accent, 0, 0,
                                             TonfangLookAndFeel::accent2, (float) getWidth(), 0, false));
    g.fillRect (0, 0, getWidth(), 3);

    g.setColour (TonfangLookAndFeel::textDim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Modus", modeBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("Tonart", keyBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("Skala", scaleBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("Synth-Sound", presetBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
}

void TonfangEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromTop (4);

    auto header = r.removeFromTop (58);
    auto titleArea = header.removeFromLeft (190);
    title.setBounds (titleArea.removeFromTop (32));
    subtitle.setBounds (titleArea);

    header.removeFromTop (18);
    auto row = header.removeFromTop (28);
    modeBox.setBounds (row.removeFromLeft (220)); row.removeFromLeft (10);
    keyBox.setBounds (row.removeFromLeft (90));   row.removeFromLeft (10);
    scaleBox.setBounds (row.removeFromLeft (200)); row.removeFromLeft (20);
    loadButton.setBounds (row.removeFromRight (70)); row.removeFromRight (6);
    saveButton.setBounds (row.removeFromRight (86)); row.removeFromRight (14);
    nextPreset.setBounds (row.removeFromRight (28));
    presetBox.setBounds (row.removeFromRight (juce::jmin (220, row.getWidth() - 34)));
    prevPreset.setBounds (presetBox.getBounds().translated (-32, 0).withWidth (28));

    r.removeFromTop (8);
    auto status = r.removeFromBottom (18);
    hint.setBounds (status.removeFromLeft (360));
    portStatus.setBounds (status);
    r.removeFromBottom (6);

    auto top = r.removeFromTop (juce::jmax (220, r.getHeight() * 38 / 100));
    auto left = top.removeFromLeft (290);
    calibrateButton.setBounds (left.removeFromBottom (30));
    left.removeFromBottom (8);
    noteDisplay.setBounds (left);
    top.removeFromLeft (10);
    trace.setBounds (top);

    r.removeFromTop (10);
    tabs.setBounds (r);
}

juce::AudioProcessorEditor* TonfangProcessor::createEditor()
{
    return new TonfangEditor (*this);
}
