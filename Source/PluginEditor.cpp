#include "PluginEditor.h"

using namespace s4;

namespace
{
juce::Font makeFont (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}
}

// =====================================================================
//  Small building blocks
// =====================================================================
KnobControl::KnobControl (APVTS& apvts, const juce::String& paramId, const juce::String& label)
{
    name.setText (label, juce::dontSendNotification);
    name.setJustificationType (juce::Justification::centred);
    name.setFont (makeFont (11.0f, true));
    name.setColour (juce::Label::textColourId, Theme::textDim);
    addAndMakeVisible (name);

    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 16);
    slider.setColour (juce::Slider::textBoxTextColourId,       Theme::text);
    slider.setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, Theme::inset);
    addAndMakeVisible (slider);
    attachment = std::make_unique<APVTS::SliderAttachment> (apvts, paramId, slider);
}

void KnobControl::resized()
{
    auto r = getLocalBounds();
    name.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

ChoiceControl::ChoiceControl (APVTS& apvts, const juce::String& paramId, const juce::String& label)
{
    name.setText (label, juce::dontSendNotification);
    name.setJustificationType (juce::Justification::centred);
    name.setFont (makeFont (11.0f, true));
    name.setColour (juce::Label::textColourId, Theme::textDim);
    addAndMakeVisible (name);

    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramId)))
        combo.addItemList (p->choices, 1);
    addAndMakeVisible (combo);
    attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, paramId, combo);
}

void ChoiceControl::resized()
{
    auto r = getLocalBounds();
    name.setBounds (r.removeFromTop (16));
    combo.setBounds (r.removeFromTop (26));
}

// ---------------------------------------------------------------------
//  Green displays
// ---------------------------------------------------------------------
ScopeDisplay::ScopeDisplay (APVTS& apvts, Kind k, const char* idA, const char* idB)
    : kind (k), a (apvts.getRawParameterValue (idA)), b (apvts.getRawParameterValue (idB))
{
    startTimerHz (20);
}

void ScopeDisplay::timerCallback()
{
    const float va = a->load(), vb = b->load();
    if (va != lastA || vb != lastB) { lastA = va; lastB = vb; repaint(); }
}

void ScopeDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::inset);
    g.fillRoundedRectangle (r, 5.0f);

    auto area = r.reduced (5.0f, 4.0f);
    const float w = area.getWidth(), h = area.getHeight();
    const float midY = area.getCentreY();

    // grid
    g.setColour (Theme::grid);
    for (int i = 1; i < 4; ++i)
        g.drawVerticalLine ((int) (area.getX() + w * (float) i / 4.0f), area.getY(), area.getBottom());
    if (kind != Kind::Filter)
        g.drawHorizontalLine ((int) midY, area.getX(), area.getRight());

    juce::Path p;
    const int sel = (int) a->load();
    const float vb = b->load();

    if (kind == Kind::Filter)
    {
        const float fc = a->load();
        const float k1 = 1.9f - 1.75f * vb, k2 = 1.414f;
        for (int xi = 0; xi <= (int) w; ++xi)
        {
            const float f  = 20.0f * std::pow (1000.0f, (float) xi / w);     // 20 Hz .. 20 kHz
            const float x  = f / fc;
            const float m1 = 1.0f / std::sqrt ((1.0f - x * x) * (1.0f - x * x) + k1 * k1 * x * x);
            const float m2 = 1.0f / std::sqrt ((1.0f - x * x) * (1.0f - x * x) + k2 * k2 * x * x);
            const float db = juce::jlimit (-48.0f, 18.0f, 20.0f * std::log10 (m1 * m2 + 1.0e-9f));
            const float y  = juce::jmap (db, -48.0f, 18.0f, area.getBottom(), area.getY());
            if (xi == 0) p.startNewSubPath (area.getX(), y); else p.lineTo (area.getX() + (float) xi, y);
        }
    }
    else
    {
        static const float sh[8] = { 0.6f, -0.35f, 0.9f, -0.8f, 0.15f, -0.6f, 0.75f, -0.1f };
        const float amp = (kind == Kind::Lfo ? 0.3f + 0.7f * vb : 0.25f + 0.75f * vb) * 0.85f;
        const float cycles = 2.0f;

        for (int xi = 0; xi <= (int) w; ++xi)
        {
            float ph = std::fmod ((float) xi / w * cycles, 1.0f);
            float v = 0.0f;
            if (kind == Kind::Lfo)
            {
                switch (sel)
                {
                    case 0:  v = std::sin (2.0f * s4::kPi * ph); break;
                    case 1:  v = 4.0f * std::abs (ph - 0.5f) - 1.0f; break;
                    case 2:  v = 1.0f - 2.0f * ph; break;
                    case 3:  v = ph < 0.5f ? 1.0f : -1.0f; break;
                    default: v = sh[juce::jlimit (0, 7, (int) (ph * 8.0f))]; break;
                }
            }
            else
            {
                const int wave = (kind == Kind::Sub) ? (sel == 0 ? 3 : 1) : sel;
                switch (wave)
                {
                    case 0:  v = 2.0f * ph - 1.0f; break;
                    case 1:  v = ph < 0.5f ? 1.0f : -1.0f; break;
                    case 2:  v = 1.0f - 4.0f * std::abs (ph - 0.5f); break;
                    default: v = std::sin (2.0f * s4::kPi * ph); break;
                }
            }
            const float y = midY - v * amp * (h * 0.5f);
            if (xi == 0) p.startNewSubPath (area.getX(), y); else p.lineTo (area.getX() + (float) xi, y);
        }
    }

    if (kind == Kind::Filter)   // soft fill under the curve
    {
        juce::Path fill (p);
        fill.lineTo (area.getRight(), area.getBottom());
        fill.lineTo (area.getX(), area.getBottom());
        fill.closeSubPath();
        g.setColour (Theme::green.withAlpha (0.10f));
        g.fillPath (fill);
    }

    g.setColour (Theme::green.withAlpha (0.16f));
    g.strokePath (p, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved));
    g.setColour (Theme::green.withAlpha (0.35f));
    g.strokePath (p, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved));
    g.setColour (Theme::green);
    g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved));

    g.setColour (Theme::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
}

ToggleControl::ToggleControl (APVTS& apvts, const juce::String& paramId, const juce::String& label)
{
    button.setButtonText (label);
    button.setClickingTogglesState (true);
    addAndMakeVisible (button);
    attachment = std::make_unique<APVTS::ButtonAttachment> (apvts, paramId, button);
}

void ToggleControl::resized() { button.setBounds (getLocalBounds()); }

StepCell::StepCell (APVTS& apvts, int index)
{
    button.setButtonText (juce::String (index + 1));
    button.setClickingTogglesState (true);
    addAndMakeVisible (button);

    pitch.setTooltip ("Drag to set the semitone offset of this step (double-click = 0)");
    pitch.onValueChange = [this] { repaint(); };
    addAndMakeVisible (pitch);

    buttonAttachment = std::make_unique<APVTS::ButtonAttachment> (apvts, stepOnId (index), button);
    pitchAttachment  = std::make_unique<APVTS::SliderAttachment> (apvts, stepPitchId (index), pitch);
}

void StepCell::setActive (bool shouldBeActive)
{
    if (active != shouldBeActive) { active = shouldBeActive; repaint(); }
}

void StepCell::resized()
{
    auto r = getLocalBounds().reduced (2);
    button.setBounds (r.removeFromTop ((int) ((float) r.getHeight() * 0.58f)));
    r.removeFromTop (3);
    pitch.setBounds (r);
}

void StepCell::paint (juce::Graphics& g)
{
    if (active)
    {
        g.setColour (Theme::green.withAlpha (0.16f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f);
    }
}

void StepCell::paintOverChildren (juce::Graphics& g)
{
    const int v = (int) std::lround (pitch.getValue());
    g.setColour (Theme::text);
    g.setFont (makeFont (11.0f));
    g.drawText ((v > 0 ? "+" : "") + juce::String (v) + " st", pitch.getBounds(), juce::Justification::centred);

    if (active)
    {
        g.setColour (Theme::green);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f, 2.0f);
    }
}

// =====================================================================
//  The main window
// =====================================================================
template <typename T>
void Sheffield4x4Editor::addControl (const char* id, const char* label)
{
    auto c = std::make_unique<T> (processor.apvts, id, label);
    addAndMakeVisible (*c);
    ctl[id] = c.get();
    controls.push_back (std::move (c));
}

void Sheffield4x4Editor::addScope (const char* key, ScopeDisplay::Kind kind, const char* idA, const char* idB)
{
    auto c = std::make_unique<ScopeDisplay> (processor.apvts, kind, idA, idB);
    addAndMakeVisible (*c);
    ctl[key] = c.get();
    controls.push_back (std::move (c));
}

Sheffield4x4Editor::Sheffield4x4Editor (Sheffield4x4Processor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);

    // ---- oscillators + sub ----
    addControl<ChoiceControl> ("osc1_wave", "WAVE");  addControl<KnobControl> ("osc1_oct", "OCTAVE");
    addControl<KnobControl>   ("osc1_fine", "FINE");  addControl<KnobControl> ("osc1_level", "LEVEL");
    addControl<ChoiceControl> ("osc2_wave", "WAVE");  addControl<KnobControl> ("osc2_oct", "OCTAVE");
    addControl<KnobControl>   ("osc2_fine", "DETUNE");addControl<KnobControl> ("osc2_level", "LEVEL");
    addControl<ChoiceControl> ("sub_wave", "WAVE");   addControl<KnobControl> ("sub_oct", "OCTAVE");
    addControl<KnobControl>   ("sub_level", "LEVEL");

    addScope ("scope_osc1", ScopeDisplay::Kind::Osc,    "osc1_wave", "osc1_level");
    addScope ("scope_osc2", ScopeDisplay::Kind::Osc,    "osc2_wave", "osc2_level");
    addScope ("scope_sub",  ScopeDisplay::Kind::Sub,    "sub_wave",  "sub_level");
    addScope ("scope_lfo",  ScopeDisplay::Kind::Lfo,    "lfo_shape", "lfo_depth");
    addScope ("scope_flt",  ScopeDisplay::Kind::Filter, "cutoff",    "res");

    // ---- filter + envelopes ----
    addControl<KnobControl> ("cutoff", "CUTOFF");  addControl<KnobControl> ("res", "RESONANCE");
    addControl<KnobControl> ("flt_amt", "ENV AMOUNT");
    addControl<KnobControl> ("amp_a", "ATTACK");   addControl<KnobControl> ("amp_d", "DECAY");
    addControl<KnobControl> ("amp_s", "SUSTAIN");  addControl<KnobControl> ("amp_r", "RELEASE");
    addControl<KnobControl> ("flt_a", "ATTACK");   addControl<KnobControl> ("flt_d", "DECAY");
    addControl<KnobControl> ("flt_s", "SUSTAIN");  addControl<KnobControl> ("flt_r", "RELEASE");

    // ---- LFO + effects ----
    addControl<ChoiceControl> ("lfo_shape", "SHAPE");  addControl<ChoiceControl> ("lfo_sync", "SYNC");
    addControl<ChoiceControl> ("lfo_dest", "TARGET");
    addControl<KnobControl>   ("lfo_rate", "RATE");    addControl<KnobControl> ("lfo_depth", "DEPTH");
    addControl<KnobControl> ("drive", "DRIVE");        addControl<KnobControl> ("drive_mix", "MIX");
    addControl<KnobControl> ("dly_time", "TIME");      addControl<KnobControl> ("dly_fb", "FEEDBACK");
    addControl<KnobControl> ("dly_mix", "MIX");
    addControl<KnobControl> ("rev_size", "SIZE");      addControl<KnobControl> ("rev_damp", "DAMP");
    addControl<KnobControl> ("rev_mix", "MIX");

    // ---- sequencer, voice, master ----
    addControl<ToggleControl> ("seq_on", "SEQ ON");    addControl<KnobControl> ("seq_gate", "GATE");
    addControl<ToggleControl> ("mono", "MONO");        addControl<KnobControl> ("glide", "GLIDE");
    addControl<KnobControl>   ("master", "MASTER");

    for (int i = 0; i < kNumSteps; ++i)
    {
        cells.push_back (std::make_unique<StepCell> (processor.apvts, i));
        addAndMakeVisible (*cells.back());
    }

    // ---- preset browser ----
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != processor.getCurrentProgram()) selectPreset (idx);
    };
    addAndMakeVisible (presetBox);

    prevButton.onClick = [this] { selectPreset ((processor.getCurrentProgram() - 1 + processor.getNumPrograms()) % processor.getNumPrograms()); };
    nextButton.onClick = [this] { selectPreset ((processor.getCurrentProgram() + 1) % processor.getNumPrograms()); };
    saveButton.onClick = [this] { saveUserPreset(); };
    loadButton.onClick = [this] { loadUserPreset(); };
    for (auto* b : { &prevButton, &nextButton, &saveButton, &loadButton })
        addAndMakeVisible (b);

    setSize (1200, 740);
    startTimerHz (30);
}

Sheffield4x4Editor::~Sheffield4x4Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);   // very important: detach our look before it is destroyed
}

void Sheffield4x4Editor::selectPreset (int index)
{
    processor.setCurrentProgram (index);
    presetBox.setSelectedId (index + 1, juce::dontSendNotification);
}

void Sheffield4x4Editor::saveUserPreset()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("SHEFFIELD 4X4 Presets");
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Save your preset", dir.getChildFile ("My Bassline.s4x4"), "*.s4x4");
    juce::Component::SafePointer<Sheffield4x4Editor> safe (this);

    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr) return;
            auto file = fc.getResult();
            if (file == juce::File()) return;
            if (auto xml = safe->processor.apvts.copyState().createXml())
                xml->writeTo (file.withFileExtension ("s4x4"));
        });
}

void Sheffield4x4Editor::loadUserPreset()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("SHEFFIELD 4X4 Presets");
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Load a preset", dir, "*.s4x4");
    juce::Component::SafePointer<Sheffield4x4Editor> safe (this);

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr) return;
            auto file = fc.getResult();
            if (! file.existsAsFile()) return;
            if (auto xml = juce::parseXML (file))
                if (xml->hasTagName (safe->processor.apvts.state.getType()))
                    safe->processor.apvts.replaceState (juce::ValueTree::fromXml (*xml));
        });
}

void Sheffield4x4Editor::timerCallback()
{
    const bool seqOn = processor.apvts.getRawParameterValue ("seq_on")->load() > 0.5f;
    const int shown = seqOn ? processor.currentStep.load() : -1;
    if (shown != lastShownStep)
    {
        lastShownStep = shown;
        for (int i = 0; i < (int) cells.size(); ++i)
            cells[(size_t) i]->setActive (i == shown);
    }

    const int prog = processor.getCurrentProgram();
    if (presetBox.getSelectedId() != prog + 1)
        presetBox.setSelectedId (prog + 1, juce::dontSendNotification);
}

void Sheffield4x4Editor::layoutPanel (const juce::String& title, juce::Rectangle<int> area,
                                      std::initializer_list<const char*> combos,
                                      std::initializer_list<const char*> knobs,
                                      const char* display, int displayHeight)
{
    panels.push_back ({ title, area });
    auto inner = area.reduced (8);
    inner.removeFromTop (20);

    if (combos.size() > 0)
    {
        auto strip = inner.removeFromTop (44);
        const int w = strip.getWidth() / (int) combos.size();
        for (auto* id : combos)
            ctl.at (id)->setBounds (strip.removeFromLeft (w).reduced (3, 0));
        inner.removeFromTop (6);
    }

    if (display != nullptr)
    {
        ctl.at (display)->setBounds (inner.removeFromTop (displayHeight).reduced (3, 0));
        inner.removeFromTop (6);
    }

    const int w = inner.getWidth() / (int) knobs.size();
    for (auto* id : knobs)
        ctl.at (id)->setBounds (inner.removeFromLeft (w));
}

void Sheffield4x4Editor::resized()
{
    panels.clear();

    auto area = getLocalBounds().reduced (14);
    auto header = area.removeFromTop (56);
    area.removeFromTop (6);

    // preset browser (top right)
    {
        auto h = header.removeFromRight (560).reduced (0, 12);
        loadButton.setBounds (h.removeFromRight (56)); h.removeFromRight (6);
        saveButton.setBounds (h.removeFromRight (56)); h.removeFromRight (16);
        nextButton.setBounds (h.removeFromRight (34)); h.removeFromRight (4);
        prevButton.setBounds (h.removeFromLeft (34));  h.removeFromLeft (4);
        presetBox.setBounds (h);
    }

    auto left = area.removeFromLeft (860);
    area.removeFromLeft (12);
    auto right = area;

    // ---- row 1: oscillators ----
    auto row = left.removeFromTop (230);  left.removeFromTop (10);
    layoutPanel ("OSCILLATOR 1", row.removeFromLeft (290), { "osc1_wave" }, { "osc1_oct", "osc1_fine", "osc1_level" }, "scope_osc1", 40);
    row.removeFromLeft (10);
    layoutPanel ("OSCILLATOR 2", row.removeFromLeft (290), { "osc2_wave" }, { "osc2_oct", "osc2_fine", "osc2_level" }, "scope_osc2", 40);
    row.removeFromLeft (10);
    layoutPanel ("SUB OSCILLATOR", row, { "sub_wave" }, { "sub_oct", "sub_level" }, "scope_sub", 40);

    // ---- row 2: filter + envelopes ----
    row = left.removeFromTop (180);  left.removeFromTop (10);
    layoutPanel ("FILTER (24 dB LOW-PASS)", row.removeFromLeft (260), {}, { "cutoff", "res", "flt_amt" }, "scope_flt", 40);
    row.removeFromLeft (10);
    layoutPanel ("AMP ENVELOPE", row.removeFromLeft (290), {}, { "amp_a", "amp_d", "amp_s", "amp_r" });
    row.removeFromLeft (10);
    layoutPanel ("FILTER ENVELOPE", row, {}, { "flt_a", "flt_d", "flt_s", "flt_r" });

    // ---- row 3: LFO + effects ----
    row = left.removeFromTop (220);
    layoutPanel ("LFO", row.removeFromLeft (280), { "lfo_shape", "lfo_sync", "lfo_dest" }, { "lfo_rate", "lfo_depth" }, "scope_lfo", 34);
    row.removeFromLeft (10);
    layoutPanel ("DISTORTION", row.removeFromLeft (130), {}, { "drive", "drive_mix" });
    row.removeFromLeft (10);
    layoutPanel ("DELAY", row.removeFromLeft (210), {}, { "dly_time", "dly_fb", "dly_mix" });
    row.removeFromLeft (10);
    layoutPanel ("REVERB", row, {}, { "rev_size", "rev_damp", "rev_mix" });

    // ---- right column: sequencer ----
    auto seqArea = right.removeFromTop (440);
    right.removeFromTop (10);
    panels.push_back ({ "4x4 STEP SEQUENCER", seqArea });
    {
        auto inner = seqArea.reduced (8);
        inner.removeFromTop (20);
        auto top = inner.removeFromTop (72);
        auto topLeft = top.removeFromLeft (top.getWidth() / 2);
        ctl.at ("seq_on")->setBounds (topLeft.withSizeKeepingCentre (topLeft.getWidth() - 10, 30));
        ctl.at ("seq_gate")->setBounds (top);
        inner.removeFromTop (4);

        const int cw = inner.getWidth() / 4, ch = inner.getHeight() / 4;
        for (int i = 0; i < kNumSteps; ++i)
            cells[(size_t) i]->setBounds (inner.getX() + (i % 4) * cw, inner.getY() + (i / 4) * ch, cw, ch);
    }

    // ---- right column: voice + master ----
    panels.push_back ({ "VOICE / OUTPUT", right });
    {
        auto inner = right.reduced (8);
        inner.removeFromTop (20);
        const int w = inner.getWidth() / 3;
        auto c1 = inner.removeFromLeft (w);
        ctl.at ("mono")->setBounds (c1.withSizeKeepingCentre (c1.getWidth() - 10, 30));
        ctl.at ("glide")->setBounds (inner.removeFromLeft (w));
        ctl.at ("master")->setBounds (inner);
    }
}

void Sheffield4x4Editor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    // header glow
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1d1f), 0.0f, 0.0f,
                                             Theme::background, 0.0f, 76.0f, false));
    g.fillRect (0, 0, getWidth(), 76);

    // logo
    juce::AttributedString logo;
    logo.append ("SHEFFIELD ", makeFont (32.0f, true), Theme::text);
    logo.append ("4X4", makeFont (32.0f, true), Theme::green);
    logo.draw (g, juce::Rectangle<float> (18.0f, 10.0f, 440.0f, 40.0f));

    g.setColour (Theme::green);
    g.fillRect (20, 47, 28, 2);
    g.setColour (Theme::textDim);
    g.setFont (makeFont (11.0f));
    g.drawText ("UK BASSLINE SYNTHESIZER", 20, 50, 300, 14, juce::Justification::left);

    // panels
    for (auto& p : panels)
    {
        auto b = p.bounds.toFloat();
        g.setGradientFill (juce::ColourGradient (Theme::panelTop, 0.0f, b.getY(), Theme::panel, 0.0f, b.getBottom(), false));
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (Theme::panelEdge);
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (Theme::green);
        g.fillRoundedRectangle (b.getX() + 10.0f, b.getY() + 10.0f, 3.0f, 12.0f, 1.5f);
        g.setColour (Theme::text);
        g.setFont (makeFont (12.0f, true));
        g.drawText (p.title, (int) b.getX() + 20, (int) b.getY() + 7, (int) b.getWidth() - 30, 18,
                    juce::Justification::left);
    }
}
