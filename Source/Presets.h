#pragma once
// =====================================================================
//  Presets.h  -  the built-in UK bassline sound bank
//
//  A preset = a list of "parameter id, value" pairs. Anything you do not
//  mention goes back to its default value, so every preset starts clean.
//
//  Oscillator waves : 0 Saw, 1 Square, 2 Triangle, 3 Sine
//  LFO shape        : 0 Sine, 1 Triangle, 2 Saw, 3 Square, 4 S&H
//  LFO sync         : 0 Free, 1 "1 Bar", 2 "1/2", 3 "1/4", 4 "1/8", 5 "1/16", 6 "1/8T", 7 "1/16T"
//  LFO target       : 0 Cutoff, 1 Pitch, 2 Volume
//  Sequencer pattern: 16 numbers, one per step. 99 = step off, anything
//                     else = step on with that many semitones of transpose.
// =====================================================================
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <utility>
#include <vector>
#include "Parameters.h"

namespace s4
{
constexpr int kOff = 99;

struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
    bool hasPattern = false;
    std::array<int, kNumSteps> pattern {};
};

inline const std::vector<Preset>& getFactoryPresets()
{
    static const std::vector<Preset> presets =
    {
        { "Init", {} },

        { "Sheffield Reese",
          { { "osc1_wave", 0 }, { "osc1_fine", -14 }, { "osc1_level", 0.8f },
            { "osc2_wave", 0 }, { "osc2_fine", 14 },  { "osc2_level", 0.8f },
            { "sub_level", 0.7f },
            { "cutoff", 650 }, { "res", 0.25f }, { "flt_amt", 0.3f }, { "flt_d", 0.6f }, { "flt_s", 0.3f },
            { "amp_s", 1.0f }, { "amp_r", 0.2f },
            { "drive", 0.4f }, { "glide", 0.06f }, { "mono", 1 } } },

        { "Speakerbox Bounce",
          { { "osc1_wave", 1 }, { "osc1_level", 0.8f },
            { "osc2_wave", 0 }, { "osc2_fine", 7 }, { "osc2_level", 0.55f },
            { "sub_level", 0.5f },
            { "cutoff", 330 }, { "res", 0.5f }, { "flt_amt", 0.85f }, { "flt_d", 0.17f }, { "flt_s", 0.0f },
            { "amp_d", 0.22f }, { "amp_s", 0.7f }, { "amp_r", 0.1f },
            { "drive", 0.6f }, { "mono", 1 } } },

        { "Niche Wobble",
          { { "osc1_wave", 0 }, { "osc2_wave", 0 }, { "osc2_fine", 10 }, { "sub_level", 0.6f },
            { "cutoff", 520 }, { "res", 0.45f }, { "flt_amt", 0.0f },
            { "amp_s", 1.0f },
            { "lfo_shape", 1 }, { "lfo_sync", 4 }, { "lfo_depth", 0.75f }, { "lfo_dest", 0 },
            { "drive", 0.35f }, { "mono", 1 } } },

        { "Deep Sub Pressure",
          { { "osc1_wave", 3 }, { "osc1_oct", -1 }, { "osc1_level", 0.8f },
            { "osc2_level", 0.0f }, { "sub_wave", 0 }, { "sub_level", 0.7f },
            { "cutoff", 700 }, { "res", 0.05f }, { "flt_amt", 0.1f },
            { "amp_a", 0.004f }, { "amp_s", 1.0f }, { "amp_r", 0.12f },
            { "drive", 0.18f }, { "mono", 1 } } },

        { "Garage Skank Stab",
          { { "osc1_wave", 0 }, { "osc2_wave", 1 }, { "osc2_oct", 1 }, { "osc2_fine", 8 }, { "osc2_level", 0.5f },
            { "sub_level", 0.2f },
            { "cutoff", 1500 }, { "res", 0.2f }, { "flt_amt", 0.5f }, { "flt_d", 0.16f },
            { "amp_d", 0.26f }, { "amp_s", 0.0f }, { "amp_r", 0.14f },
            { "dly_mix", 0.22f }, { "dly_time", 215 }, { "dly_fb", 0.3f },
            { "rev_mix", 0.22f }, { "rev_size", 0.4f },
            { "drive", 0.2f }, { "mono", 0 } } },

        { "Warehouse Growl",
          { { "osc1_wave", 0 }, { "osc1_fine", -20 }, { "osc2_wave", 0 }, { "osc2_fine", 20 }, { "osc2_level", 0.8f },
            { "sub_level", 0.55f },
            { "cutoff", 480 }, { "res", 0.55f }, { "flt_amt", 0.2f },
            { "amp_s", 1.0f },
            { "lfo_shape", 1 }, { "lfo_rate", 6.5f }, { "lfo_depth", 0.45f }, { "lfo_dest", 0 },
            { "drive", 0.8f }, { "drive_mix", 1.0f }, { "mono", 1 } } },

        { "Talk Box Pluck",
          { { "osc1_wave", 0 }, { "osc2_level", 0.0f }, { "sub_level", 0.35f },
            { "cutoff", 280 }, { "res", 0.78f }, { "flt_amt", 0.9f }, { "flt_d", 0.13f }, { "flt_s", 0.0f },
            { "amp_d", 0.3f }, { "amp_s", 0.0f }, { "amp_r", 0.1f },
            { "drive", 0.35f }, { "mono", 1 } } },

        { "Donk",
          { { "osc1_wave", 1 }, { "osc1_oct", 1 }, { "osc1_level", 0.7f },
            { "osc2_wave", 2 }, { "osc2_oct", 1 }, { "osc2_fine", 6 }, { "osc2_level", 0.6f },
            { "sub_level", 0.0f },
            { "cutoff", 2400 }, { "res", 0.5f }, { "flt_amt", 0.3f }, { "flt_d", 0.1f },
            { "amp_d", 0.12f }, { "amp_s", 0.0f }, { "amp_r", 0.08f },
            { "dly_mix", 0.25f }, { "dly_time", 215 }, { "dly_fb", 0.4f },
            { "rev_mix", 0.15f }, { "mono", 1 } } },

        // ---- presets with the sequencer switched ON -----------------------
        // (hold a key: the lowest key you hold becomes the root note)
        { "4x4 Bounce [SEQ]",
          { { "osc1_wave", 0 }, { "osc2_wave", 1 }, { "osc2_fine", 6 }, { "osc2_level", 0.5f }, { "sub_level", 0.55f },
            { "cutoff", 420 }, { "res", 0.38f }, { "flt_amt", 0.75f }, { "flt_d", 0.2f },
            { "amp_d", 0.25f }, { "amp_s", 0.8f }, { "amp_r", 0.08f },
            { "drive", 0.5f }, { "seq_on", 1 }, { "seq_gate", 0.55f }, { "mono", 1 } },
          true, { 0, kOff, kOff, 0, kOff, kOff, 12, kOff, 0, kOff, kOff, 7, kOff, kOff, 10, kOff } },

        { "Wobble Machine [SEQ]",
          { { "osc1_wave", 0 }, { "osc2_wave", 0 }, { "osc2_fine", 12 }, { "sub_level", 0.6f },
            { "cutoff", 480 }, { "res", 0.42f }, { "flt_amt", 0.0f }, { "amp_s", 1.0f },
            { "lfo_shape", 1 }, { "lfo_sync", 6 }, { "lfo_depth", 0.6f },
            { "drive", 0.45f }, { "glide", 0.08f },
            { "seq_on", 1 }, { "seq_gate", 1.0f }, { "mono", 1 } },
          true, { 0, 0, kOff, 0, 7, kOff, 0, kOff, 12, kOff, 0, 10, kOff, 7, kOff, 5 } },

        { "Sub Walker [SEQ]",
          { { "osc1_wave", 3 }, { "osc1_oct", -1 }, { "osc2_level", 0.0f }, { "sub_level", 0.65f },
            { "cutoff", 600 }, { "res", 0.1f }, { "flt_amt", 0.2f },
            { "amp_s", 0.9f }, { "amp_r", 0.1f }, { "drive", 0.25f },
            { "seq_on", 1 }, { "seq_gate", 0.8f }, { "mono", 1 } },
          true, { 0, kOff, 0, kOff, 3, kOff, 0, kOff, 5, kOff, 3, kOff, 7, kOff, 5, kOff } },
    };
    return presets;
}

inline void applyPreset (juce::AudioProcessorValueTreeState& apvts, const Preset& preset)
{
    // 1) Everything back to default
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    // 2) The settings this preset cares about
    for (auto& kv : preset.values)
    {
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
        else
            jassertfalse;   // typo in a parameter id
    }

    // 3) Sequencer pattern
    if (preset.hasPattern)
    {
        for (int i = 0; i < kNumSteps; ++i)
        {
            const bool on = preset.pattern[(size_t) i] != kOff;
            if (auto* p = apvts.getParameter (stepOnId (i)))
                p->setValueNotifyingHost (on ? 1.0f : 0.0f);
            if (auto* p = apvts.getParameter (stepPitchId (i)))
                p->setValueNotifyingHost (p->convertTo0to1 (on ? (float) preset.pattern[(size_t) i] : 0.0f));
        }
    }
}
} // namespace s4
