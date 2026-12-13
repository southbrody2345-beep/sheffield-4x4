#pragma once
// =====================================================================
//  PluginProcessor.h  -  the "brain" of the plugin (audio + MIDI)
// =====================================================================
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>
#include "Parameters.h"
#include "Synth.h"

class Sheffield4x4Processor : public juce::AudioProcessor
{
public:
    Sheffield4x4Processor();
    ~Sheffield4x4Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SHEFFIELD 4X4"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    // Presets are exposed as "programs" so Ableton can see them too
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> currentStep { -1 };   // read by the editor to light up the step

private:
    // ---- helpers ----
    void readParameters (s4::SynthParams& sp);
    void handleMidiMessage (const juce::MidiMessage& m, bool seqOn);

    struct DelayLine
    {
        std::vector<float> buf;
        int w = 0;
        void init (int size) { buf.assign ((size_t) size, 0.0f); w = 0; }
        void write (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
        float read (float d) const
        {
            const int size = (int) buf.size();
            float rp = (float) w - d;
            while (rp < 0.0f) rp += (float) size;
            const int i0 = (int) rp % size;
            const int i1 = (i0 + 1) % size;
            const float fr = rp - std::floor (rp);
            return buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
        }
    };

    s4::Synth synth;
    juce::Reverb reverb;
    DelayLine delayL, delayR;
    float delaySmooth = 13230.0f;

    // sequencer state
    std::vector<int> heldNotes;
    int seqSounding = -1;
    long long lastStepIndex = -1;
    double internalPpq = 0.0;
    bool lastSeqOn = false, lastMono = true;
    int currentProgram = 0;
    double sampleRateHz = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Sheffield4x4Processor)
};
