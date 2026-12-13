#pragma once
// =====================================================================
//  PluginEditor.h  -  the window you see inside Ableton
// =====================================================================
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include <memory>
#include <vector>
#include "LookAndFeel.h"
#include "PluginProcessor.h"

namespace s4
{
using APVTS = juce::AudioProcessorValueTreeState;

// A rotary knob with a name above it, linked to one parameter
class KnobControl : public juce::Component
{
public:
    KnobControl (APVTS& apvts, const juce::String& paramId, const juce::String& label);
    void resized() override;

private:
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label name;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

// A drop-down menu with a name above it
class ChoiceControl : public juce::Component
{
public:
    ChoiceControl (APVTS& apvts, const juce::String& paramId, const juce::String& label);
    void resized() override;

private:
    juce::ComboBox combo;
    juce::Label name;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

// A green display: oscillator / LFO wave shape, or the live filter curve
class ScopeDisplay : public juce::Component, private juce::Timer
{
public:
    enum class Kind { Osc, Sub, Lfo, Filter };
    ScopeDisplay (APVTS& apvts, Kind k, const char* idA, const char* idB);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    Kind kind;
    std::atomic<float>* a;   // wave/shape choice  (Filter: cutoff)
    std::atomic<float>* b;   // level / depth      (Filter: resonance)
    float lastA = -1.0f, lastB = -1.0f;
};

// An on/off button
class ToggleControl : public juce::Component
{
public:
    ToggleControl (APVTS& apvts, const juce::String& paramId, const juce::String& label);
    void resized() override;

private:
    juce::TextButton button;
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// One of the 16 sequencer steps: on/off button + pitch bar
class StepCell : public juce::Component
{
public:
    StepCell (APVTS& apvts, int index);
    void setActive (bool shouldBeActive);
    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;

private:
    juce::TextButton button;
    juce::Slider pitch { juce::Slider::LinearBar, juce::Slider::NoTextBox };
    std::unique_ptr<APVTS::ButtonAttachment> buttonAttachment;
    std::unique_ptr<APVTS::SliderAttachment> pitchAttachment;
    bool active = false;
};
} // namespace s4

class Sheffield4x4Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Sheffield4x4Editor (Sheffield4x4Processor&);
    ~Sheffield4x4Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectPreset (int index);
    void saveUserPreset();
    void loadUserPreset();

    template <typename T> void addControl (const char* id, const char* label);
    void addScope (const char* key, s4::ScopeDisplay::Kind kind, const char* idA, const char* idB);
    void layoutPanel (const juce::String& title, juce::Rectangle<int> area,
                      std::initializer_list<const char*> combos,
                      std::initializer_list<const char*> knobs,
                      const char* display = nullptr, int displayHeight = 0);

    Sheffield4x4Processor& processor;
    s4::SheffieldLookAndFeel laf;     // must stay first: destroyed last

    std::vector<std::unique_ptr<juce::Component>> controls;
    std::map<juce::String, juce::Component*> ctl;
    std::vector<std::unique_ptr<s4::StepCell>> cells;

    struct Panel { juce::String title; juce::Rectangle<int> bounds; };
    std::vector<Panel> panels;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, loadButton { "LOAD" };
    std::unique_ptr<juce::FileChooser> chooser;
    int lastShownStep = -2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Sheffield4x4Editor)
};
