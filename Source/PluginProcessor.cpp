#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace s4;

Sheffield4x4Processor::Sheffield4x4Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createParameterLayout())
{
}

void Sheffield4x4Processor::prepareToPlay (double sampleRate, int)
{
    sampleRateHz = sampleRate;
    synth.prepare (sampleRate);

    reverb.setSampleRate (sampleRate);
    reverb.reset();

    const int delaySize = (int) (sampleRate * 1.1) + 8;
    delayL.init (delaySize);
    delayR.init (delaySize);
    delaySmooth = (float) (0.3 * sampleRate);

    heldNotes.clear();
    heldNotes.reserve (64);
    seqSounding = -1;
    lastStepIndex = -1;
    lastSeqOn = false;
    lastMono = true;
}

bool Sheffield4x4Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Sheffield4x4Processor::readParameters (SynthParams& sp)
{
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    sp.osc1Wave = (int) f ("osc1_wave");  sp.osc1Oct = (int) f ("osc1_oct");
    sp.osc1Fine = f ("osc1_fine");        sp.osc1Level = f ("osc1_level");
    sp.osc2Wave = (int) f ("osc2_wave");  sp.osc2Oct = (int) f ("osc2_oct");
    sp.osc2Fine = f ("osc2_fine");        sp.osc2Level = f ("osc2_level");
    sp.subWave  = (int) f ("sub_wave");   sp.subOct = (int) f ("sub_oct");
    sp.subLevel = f ("sub_level");

    sp.ampA = f ("amp_a"); sp.ampD = f ("amp_d"); sp.ampS = f ("amp_s"); sp.ampR = f ("amp_r");
    sp.fltA = f ("flt_a"); sp.fltD = f ("flt_d"); sp.fltS = f ("flt_s"); sp.fltR = f ("flt_r");
    sp.fltAmt = f ("flt_amt");
    sp.cutoff = f ("cutoff");  sp.res = f ("res");

    sp.lfoShape = (int) f ("lfo_shape"); sp.lfoSync = (int) f ("lfo_sync");
    sp.lfoRate = f ("lfo_rate");         sp.lfoDepth = f ("lfo_depth");
    sp.lfoDest = (int) f ("lfo_dest");

    sp.mono  = f ("mono") > 0.5f;
    sp.glide = f ("glide");
}

void Sheffield4x4Processor::handleMidiMessage (const juce::MidiMessage& m, bool seqOn)
{
    if (m.isNoteOn())
    {
        const int n = m.getNoteNumber();
        if (seqOn)
        {
            if (std::find (heldNotes.begin(), heldNotes.end(), n) == heldNotes.end())
                heldNotes.push_back (n);
        }
        else
            synth.noteOn (n, m.getFloatVelocity());
    }
    else if (m.isNoteOff())
    {
        const int n = m.getNoteNumber();
        if (seqOn) heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), n), heldNotes.end());
        else       synth.noteOff (n);
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        synth.allNotesOff();
        heldNotes.clear();
        seqSounding = -1;
    }
    else if (m.isPitchWheel())
    {
        synth.setPitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    }
}

void Sheffield4x4Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    // ---- 1. read all the knobs -------------------------------------------
    SynthParams sp;
    readParameters (sp);

    double bpm = 140.0, hostPpq = 0.0;
    bool playing = false, havePpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())         bpm = *b;
            if (auto p = pos->getPpqPosition()) { hostPpq = *p; havePpq = true; }
            playing = pos->getIsPlaying();
        }

    synth.setParams (sp, bpm);

    const bool seqOn = f ("seq_on") > 0.5f;
    const float gate = f ("seq_gate");
    bool stepOn[kNumSteps]; int stepPitch[kNumSteps];
    for (int i = 0; i < kNumSteps; ++i)
    {
        stepOn[i]    = f (stepOnId (i).toRawUTF8()) > 0.5f;
        stepPitch[i] = (int) f (stepPitchId (i).toRawUTF8());
    }

    if (seqOn != lastSeqOn)
    {
        synth.allNotesOff();
        heldNotes.clear();
        seqSounding = -1;
        lastSeqOn = seqOn;
    }
    if (sp.mono != lastMono)
    {
        synth.allNotesOff();
        seqSounding = -1;
        lastMono = sp.mono;
    }

    // ---- 2. generate audio, sample by sample, with MIDI + sequencer --------
    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    const double ppqPerSample = bpm / 60.0 / sampleRateHz;
    const bool useHost = playing && havePpq;

    auto it = midi.begin();
    for (int i = 0; i < numSamples; ++i)
    {
        while (it != midi.end() && (*it).samplePosition <= i)
        {
            handleMidiMessage ((*it).getMessage(), seqOn);
            ++it;
        }

        // ---- 4x4 step sequencer: 16 steps of 1/16 note ----
        const double ppq = useHost ? hostPpq + i * ppqPerSample : internalPpq;
        if (! useHost) internalPpq += ppqPerSample;

        const double stepPos = ppq * 4.0;
        const long long stepIndex = (long long) std::floor (stepPos);
        const float frac = (float) (stepPos - (double) stepIndex);

        if (stepIndex != lastStepIndex)
        {
            lastStepIndex = stepIndex;
            const int idx = (int) (((stepIndex % kNumSteps) + kNumSteps) % kNumSteps);
            currentStep.store (idx);

            int newNote = -1;
            if (seqOn && ! heldNotes.empty() && stepOn[idx])
            {
                const int root = *std::min_element (heldNotes.begin(), heldNotes.end());
                newNote = juce::jlimit (0, 127, root + stepPitch[idx]);
            }

            if (gate >= 0.99f && newNote >= 0 && seqSounding >= 0)
            {
                // full-length gate = notes are tied together (slide in mono mode)
                if (newNote != seqSounding)
                {
                    synth.noteOn (newNote, 0.85f);
                    synth.noteOff (seqSounding);
                }
                seqSounding = newNote;
            }
            else
            {
                if (seqSounding >= 0) { synth.noteOff (seqSounding); seqSounding = -1; }
                if (newNote >= 0)     { synth.noteOn (newNote, 0.85f); seqSounding = newNote; }
            }
        }

        if (seqSounding >= 0 && (frac >= gate || heldNotes.empty()))
        {
            synth.noteOff (seqSounding);
            seqSounding = -1;
        }

        const float s = synth.renderSample();
        left[i] = s;
        if (right != nullptr) right[i] = s;
    }

    // ---- 3. effects: distortion -> delay -> reverb -> master ----------------
    const float drive    = f ("drive");
    const float driveMix = f ("drive_mix");
    const float pre      = 1.0f + drive * 24.0f;
    const float makeup   = 1.0f / (1.0f + 0.8f * drive);

    const float dlyTarget = juce::jlimit (10.0f, 1000.0f, f ("dly_time")) * 0.001f * (float) sampleRateHz;
    const float dlyFb     = f ("dly_fb");
    const float dlyMix    = f ("dly_mix");
    const float dlyCoef   = 1.0f - std::exp (-1.0f / (0.05f * (float) sampleRateHz));
    const float master    = f ("master");

    for (int i = 0; i < numSamples; ++i)
    {
        float x = left[i];
        const float shaped = std::tanh (x * pre) * makeup;
        x = shaped * driveMix + x * (1.0f - driveMix);

        delaySmooth += (dlyTarget - delaySmooth) * dlyCoef;
        const float dl = delayL.read (delaySmooth);
        const float dr = delayR.read (delaySmooth);
        delayL.write (x + dr * dlyFb);      // ping-pong: left feeds right, right feeds left
        delayR.write (dl);

        left[i] = x + dl * dlyMix;
        if (right != nullptr) right[i] = x + dr * dlyMix;
    }

    if (right != nullptr)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize   = f ("rev_size");
        rp.damping    = f ("rev_damp");
        rp.wetLevel   = f ("rev_mix") * 0.4f;
        rp.dryLevel   = 0.5f;           // 0.5 inside juce::Reverb = unity gain
        rp.width      = 1.0f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
        reverb.processStereo (left, right, numSamples);
    }

    // master volume + gentle safety limiter (transparent below 0.8)
    auto softLimit = [] (float v)
    {
        const float a = std::abs (v);
        if (a < 0.8f) return v;
        const float o = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
        return v < 0.0f ? -o : o;
    };

    for (int i = 0; i < numSamples; ++i)
    {
        left[i] = softLimit (left[i] * master);
        if (right != nullptr) right[i] = softLimit (right[i] * master);
    }
}

juce::AudioProcessorEditor* Sheffield4x4Processor::createEditor()
{
    return new Sheffield4x4Editor (*this);
}

int Sheffield4x4Processor::getNumPrograms() { return (int) getFactoryPresets().size(); }

const juce::String Sheffield4x4Processor::getProgramName (int index)
{
    auto& list = getFactoryPresets();
    return (index >= 0 && index < (int) list.size()) ? juce::String (list[(size_t) index].name) : juce::String();
}

void Sheffield4x4Processor::setCurrentProgram (int index)
{
    auto& list = getFactoryPresets();
    if (index < 0 || index >= (int) list.size()) return;
    currentProgram = index;
    applyPreset (apvts, list[(size_t) index]);
}

void Sheffield4x4Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Sheffield4x4Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, juce::jmax (0, getNumPrograms() - 1), (int) vt.getProperty ("preset", 0));
            apvts.replaceState (vt);
        }
}

// This creates the plugin when the host (Ableton) asks for it
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Sheffield4x4Processor();
}
