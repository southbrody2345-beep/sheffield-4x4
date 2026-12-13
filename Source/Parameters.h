#pragma once
// =====================================================================
//  Parameters.h
//  Every knob / button / menu on the synth is a "parameter".
//  This file creates the full list. Ableton can automate all of them.
// =====================================================================
#include <juce_audio_processors/juce_audio_processors.h>

namespace s4
{
constexpr int kNumSteps = 16;   // 4 x 4 sequencer

inline juce::String stepOnId   (int i) { return "step" + juce::String (i + 1) + "_on"; }
inline juce::String stepPitchId(int i) { return "step" + juce::String (i + 1) + "_pitch"; }

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // ---- small helper functions to keep the list short ---------------
    auto addPercent = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
            NormalisableRange<float> (lo, hi), def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; })
                .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() * 0.01f; })));
    };

    auto addTime = [&] (const char* id, const char* name, float lo, float hi, float def, float centre)
    {
        NormalisableRange<float> range (lo, hi);
        range.setSkewForCentre (centre);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int)
                {
                    return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s";
                })
                .withValueFromStringFunction ([] (const String& t)
                {
                    const float v = t.getFloatValue();
                    const bool ms = t.containsIgnoreCase ("ms") || (! t.containsIgnoreCase ("s") && v > 10.0f);
                    return ms ? v * 0.001f : v;
                })));
    };

    auto addPlain = [&] (const char* id, const char* name, float lo, float hi, float def, float centre, const char* unit)
    {
        NormalisableRange<float> range (lo, hi);
        if (centre > 0.0f) range.setSkewForCentre (centre);
        const String u (unit);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([u] (float v, int) { return String (v, 2) + u; })));
    };

    auto addChoice = [&] (const char* id, const char* name, StringArray items, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };

    auto addSigned = [&] (const char* id, const char* name, int lo, int hi, int def)
    {
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def,
            AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int)
            {
                return (v > 0 ? "+" : "") + String (v);
            })));
    };

    auto addBool = [&] (const char* id, const char* name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };

    const StringArray waves { "Saw", "Square", "Triangle", "Sine" };

    // ---- Oscillator 1 -------------------------------------------------
    addChoice ("osc1_wave", "Osc1 Wave", waves, 0);
    addSigned ("osc1_oct",  "Osc1 Octave", -2, 2, 0);
    addPlain  ("osc1_fine", "Osc1 Fine",  -50.0f, 50.0f, 0.0f, 0.0f, " ct");
    addPercent("osc1_level","Osc1 Level", 0.0f, 1.0f, 0.8f);

    // ---- Oscillator 2 -------------------------------------------------
    addChoice ("osc2_wave", "Osc2 Wave", waves, 0);
    addSigned ("osc2_oct",  "Osc2 Octave", -2, 2, 0);
    addPlain  ("osc2_fine", "Osc2 Fine",  -50.0f, 50.0f, 8.0f, 0.0f, " ct");
    addPercent("osc2_level","Osc2 Level", 0.0f, 1.0f, 0.6f);

    // ---- Sub oscillator -----------------------------------------------
    addChoice ("sub_wave",  "Sub Wave", { "Sine", "Square" }, 0);
    addSigned ("sub_oct",   "Sub Octave", -2, 0, 0);
    addPercent("sub_level", "Sub Level", 0.0f, 1.0f, 0.6f);

    // ---- Amp envelope -------------------------------------------------
    addTime   ("amp_a", "Amp Attack",  0.001f, 5.0f, 0.003f, 0.15f);
    addTime   ("amp_d", "Amp Decay",   0.005f, 5.0f, 0.30f,  0.4f);
    addPercent("amp_s", "Amp Sustain", 0.0f, 1.0f, 0.8f);
    addTime   ("amp_r", "Amp Release", 0.005f, 5.0f, 0.15f,  0.4f);

    // ---- Filter envelope ----------------------------------------------
    addTime   ("flt_a", "Flt Attack",  0.001f, 5.0f, 0.001f, 0.15f);
    addTime   ("flt_d", "Flt Decay",   0.005f, 5.0f, 0.25f,  0.4f);
    addPercent("flt_s", "Flt Sustain", 0.0f, 1.0f, 0.0f);
    addTime   ("flt_r", "Flt Release", 0.005f, 5.0f, 0.20f,  0.4f);
    addPercent("flt_amt","Flt Env Amount", -1.0f, 1.0f, 0.4f);

    // ---- Filter ---------------------------------------------------------
    {
        NormalisableRange<float> range (20.0f, 20000.0f);
        range.setSkewForCentre (1000.0f);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Cutoff", range, 900.0f,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int)
                {
                    return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz";
                })
                .withValueFromStringFunction ([] (const String& t)
                {
                    const float v = t.getFloatValue();
                    return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
                })));
    }
    addPercent("res", "Resonance", 0.0f, 1.0f, 0.25f);

    // ---- Distortion -----------------------------------------------------
    addPercent("drive",     "Drive",     0.0f, 1.0f, 0.2f);
    addPercent("drive_mix", "Drive Mix", 0.0f, 1.0f, 1.0f);

    // ---- LFO ------------------------------------------------------------
    addChoice ("lfo_shape", "LFO Shape", { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0);
    addChoice ("lfo_sync",  "LFO Sync",  { "Free", "1 Bar", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T" }, 0);
    addPlain  ("lfo_rate",  "LFO Rate",  0.05f, 30.0f, 3.0f, 3.0f, " Hz");
    addPercent("lfo_depth", "LFO Depth", 0.0f, 1.0f, 0.0f);
    addChoice ("lfo_dest",  "LFO Target", { "Cutoff", "Pitch", "Volume" }, 0);

    // ---- Delay ----------------------------------------------------------
    addPlain  ("dly_time", "Delay Time", 10.0f, 1000.0f, 300.0f, 250.0f, " ms");
    addPercent("dly_fb",   "Delay Feedback", 0.0f, 0.9f, 0.35f);
    addPercent("dly_mix",  "Delay Mix",  0.0f, 1.0f, 0.0f);

    // ---- Reverb ---------------------------------------------------------
    addPercent("rev_size", "Reverb Size", 0.0f, 1.0f, 0.5f);
    addPercent("rev_damp", "Reverb Damp", 0.0f, 1.0f, 0.5f);
    addPercent("rev_mix",  "Reverb Mix",  0.0f, 1.0f, 0.0f);

    // ---- Voice / master -------------------------------------------------
    addBool   ("mono",   "Mono", true);
    addTime   ("glide",  "Glide", 0.0f, 1.0f, 0.0f, 0.15f);
    addPercent("master", "Master", 0.0f, 1.0f, 0.7f);

    // ---- Step sequencer (4 x 4 = 16 steps) --------------------------------
    addBool   ("seq_on",   "Sequencer On", false);
    addPercent("seq_gate", "Seq Gate", 0.1f, 1.0f, 0.6f);

    // Default pattern:  x . . x . . x . x . . x . . x .
    const bool defaultOn[kNumSteps] = { 1,0,0,1, 0,0,1,0, 1,0,0,1, 0,0,1,0 };
    for (int i = 0; i < kNumSteps; ++i)
    {
        addBool (stepOnId (i).toRawUTF8(), ("Step " + String (i + 1)).toRawUTF8(), defaultOn[i] != 0);
        addSigned (stepPitchId (i).toRawUTF8(), ("Step " + String (i + 1) + " Pitch").toRawUTF8(), -24, 24, 0);
    }

    return layout;
}
} // namespace s4
