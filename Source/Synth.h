#pragma once
// =====================================================================
//  Synth.h  -  the sound engine (no user-interface code in here)
//
//  Signal path of each voice:
//     Osc1 + Osc2 + Sub  ->  24 dB low-pass filter  ->  amp envelope
//  Global: one LFO (can modulate cutoff, pitch or volume).
// =====================================================================
#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace s4
{
constexpr float kPi = 3.14159265358979323846f;

// All sound settings, copied from the knobs once per audio block.
struct SynthParams
{
    int   osc1Wave = 0, osc1Oct = 0;  float osc1Fine = 0.0f, osc1Level = 0.8f;
    int   osc2Wave = 0, osc2Oct = 0;  float osc2Fine = 0.0f, osc2Level = 0.6f;
    int   subWave  = 0, subOct  = 0;  float subLevel = 0.6f;

    float ampA = 0.003f, ampD = 0.3f, ampS = 0.8f, ampR = 0.15f;
    float fltA = 0.001f, fltD = 0.25f, fltS = 0.0f, fltR = 0.2f, fltAmt = 0.4f;
    float cutoff = 900.0f, res = 0.25f;

    int   lfoShape = 0, lfoSync = 0, lfoDest = 0;
    float lfoRate = 3.0f, lfoDepth = 0.0f;

    bool  mono = true;
    float glide = 0.0f;
};

inline float midiToHz (float note) { return 440.0f * std::exp2 ((note - 69.0f) / 12.0f); }

// ---------------------------------------------------------------------
//  ADSR envelope
// ---------------------------------------------------------------------
class Adsr
{
public:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    void setSampleRate (double sr) { sampleRate = (float) sr; }
    void noteOn()   { stage = Stage::Attack; }
    void noteOff()  { if (stage != Stage::Idle) stage = Stage::Release; }
    void kill()     { stage = Stage::Idle; level = 0.0f; }
    bool isActive() const { return stage != Stage::Idle; }

    float process (float a, float d, float s, float r)
    {
        switch (stage)
        {
            case Stage::Idle:    break;
            case Stage::Attack:
                level += 1.0f / (std::max (a, 0.0005f) * sampleRate);
                if (level >= 1.0f) { level = 1.0f; stage = Stage::Decay; }
                break;
            case Stage::Decay:
                level += (s - level) * coef (d);
                if (std::abs (level - s) < 0.0005f) { level = s; stage = Stage::Sustain; }
                break;
            case Stage::Sustain:
                level = s;
                break;
            case Stage::Release:
                level -= level * coef (r);
                if (level < 0.0005f) { level = 0.0f; stage = Stage::Idle; }
                break;
        }
        return level;
    }

private:
    float coef (float seconds) const
    {
        return 1.0f - std::exp (-4.6f / (std::max (seconds, 0.001f) * sampleRate));
    }

    Stage stage = Stage::Idle;
    float level = 0.0f;
    float sampleRate = 44100.0f;
};

// ---------------------------------------------------------------------
//  Anti-aliased oscillator (PolyBLEP).  0 Saw, 1 Square, 2 Triangle, 3 Sine
// ---------------------------------------------------------------------
class Oscillator
{
public:
    float phase = 0.0f;

    float process (int wave, float freq, float sampleRate)
    {
        const float dt = std::min (freq / sampleRate, 0.45f);
        float out = 0.0f;

        switch (wave)
        {
            case 0:  out = 2.0f * phase - 1.0f;  out -= polyBlep (phase, dt); break;
            case 1:
            {
                out = phase < 0.5f ? 1.0f : -1.0f;
                out += polyBlep (phase, dt);
                float p2 = phase + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
                out -= polyBlep (p2, dt);
                break;
            }
            case 2:  out = 1.0f - 4.0f * std::abs (phase - 0.5f); break;
            default: out = std::sin (2.0f * kPi * phase); break;
        }

        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }

private:
    static float polyBlep (float t, float dt)
    {
        if (t < dt)         { t /= dt;          return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt)  { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
};

// ---------------------------------------------------------------------
//  One low-pass stage (zero-delay-feedback state variable filter)
// ---------------------------------------------------------------------
class LowPassStage
{
public:
    void reset() { ic1 = ic2 = 0.0f; }

    float process (float x, float g, float k)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v2;
    }

private:
    float ic1 = 0.0f, ic2 = 0.0f;
};

// Things every voice needs to know for the current sample.
struct RenderContext
{
    const SynthParams* p = nullptr;
    float lfo = 0.0f;         // -1 .. +1
    float bend = 0.0f;        // -1 .. +1
    float glideCoef = 1.0f;
    float cutoff = 900.0f;    // smoothed base cutoff in Hz
    float sampleRate = 44100.0f;
};

// ---------------------------------------------------------------------
//  One voice
// ---------------------------------------------------------------------
class Voice
{
public:
    uint64_t age = 0;

    void prepare (double sr)
    {
        ampEnv.setSampleRate (sr);
        fltEnv.setSampleRate (sr);
    }

    bool isActive() const { return ampEnv.isActive(); }
    bool isHeld()   const { return held; }
    int  getNote()  const { return note; }

    void trigger (int newNote, float vel, bool glideFromCurrent)
    {
        const bool wasActive = isActive();
        note = newNote;
        target = (float) newNote;
        if (! wasActive || ! glideFromCurrent) current = target;
        velocity = vel;
        held = true;

        if (! wasActive)
        {
            osc1.phase = osc2.phase = sub.phase = 0.0f;
            lp1.reset(); lp2.reset();
            fltEnv.kill();
        }
        ampEnv.noteOn();
        fltEnv.noteOn();
    }

    void legato (int newNote) { note = newNote; target = (float) newNote; held = true; }

    void release()
    {
        held = false;
        ampEnv.noteOff();
        fltEnv.noteOff();
    }

    float render (const RenderContext& c)
    {
        if (! ampEnv.isActive()) return 0.0f;
        const SynthParams& p = *c.p;

        if (c.glideCoef >= 1.0f) current = target;
        else                     current += (target - current) * c.glideCoef;

        const float lfoPitch = (p.lfoDest == 1) ? c.lfo * p.lfoDepth * 3.0f : 0.0f;
        const float base = current + c.bend * 2.0f + lfoPitch;

        const float f1 = midiToHz (base + (float) p.osc1Oct * 12.0f + p.osc1Fine * 0.01f);
        const float f2 = midiToHz (base + (float) p.osc2Oct * 12.0f + p.osc2Fine * 0.01f);
        const float fs = midiToHz (base + (float) p.subOct  * 12.0f);

        float s = osc1.process (p.osc1Wave, f1, c.sampleRate) * p.osc1Level
                + osc2.process (p.osc2Wave, f2, c.sampleRate) * p.osc2Level
                + sub.process  (p.subWave == 0 ? 3 : 1, fs, c.sampleRate) * p.subLevel;
        s *= 0.45f;

        const float ae = ampEnv.process (p.ampA, p.ampD, p.ampS, p.ampR);
        const float fe = fltEnv.process (p.fltA, p.fltD, p.fltS, p.fltR);

        float octaves = p.fltAmt * fe * 5.0f;
        if (p.lfoDest == 0) octaves += c.lfo * p.lfoDepth * 3.0f;

        const float maxCut = std::min (18000.0f, 0.45f * c.sampleRate);
        const float fc = juce::jlimit (20.0f, maxCut, c.cutoff * std::exp2 (octaves));
        const float g  = std::tan (kPi * fc / c.sampleRate);
        const float k1 = 1.9f - 1.75f * p.res;       // resonance (smaller k = more resonance)

        float y = lp1.process (s, g, k1);
        y = lp2.process (y, g, 1.414f);

        float out = y * ae * (0.35f + 0.65f * velocity);
        if (p.lfoDest == 2) out *= 1.0f - p.lfoDepth * (0.5f - 0.5f * c.lfo);

        if (! ampEnv.isActive()) { lp1.reset(); lp2.reset(); }
        return out;
    }

private:
    Oscillator osc1, osc2, sub;
    LowPassStage lp1, lp2;
    Adsr ampEnv, fltEnv;
    int note = 60;
    float target = 60.0f, current = 60.0f, velocity = 1.0f;
    bool held = false;
};

// ---------------------------------------------------------------------
//  The synth: 8 voices (or 1 voice in Mono mode), plus the LFO
// ---------------------------------------------------------------------
class Synth
{
public:
    static constexpr int kNumVoices = 8;

    void prepare (double sr)
    {
        sampleRate = sr;
        noteStack.reserve (64);
        for (auto& v : voices) v.prepare (sr);
        cutoffCoef  = 1.0f - std::exp (-1.0f / (0.01f  * (float) sr));
        lfoCoef     = 1.0f - std::exp (-1.0f / (0.002f * (float) sr));
        allNotesOff();
        cutoffInit = false;
        lfoPhase = 0.0f;
    }

    void setParams (const SynthParams& np, double bpm)
    {
        params = np;
        hostBpm = (float) std::max (bpm, 20.0);
        glideCoef = params.glide <= 0.001f ? 1.0f
                  : 1.0f - std::exp (-1.0f / (params.glide * 0.3f * (float) sampleRate));
        if (! cutoffInit) { cutoffSmooth = params.cutoff; cutoffInit = true; }
    }

    void setPitchBend (float v) { bend = v; }

    void noteOn (int note, float vel)
    {
        if (params.mono)
        {
            noteStack.erase (std::remove (noteStack.begin(), noteStack.end(), note), noteStack.end());
            const bool legato = ! noteStack.empty() && voices[0].isHeld();
            noteStack.push_back (note);
            if (legato) voices[0].legato (note);
            else        voices[0].trigger (note, vel, true);
            voices[0].age = ++counter;
            return;
        }

        Voice* v = nullptr;
        for (auto& x : voices) if (x.isActive() && x.isHeld() && x.getNote() == note) { v = &x; break; }
        if (v == nullptr) for (auto& x : voices) if (! x.isActive()) { v = &x; break; }
        if (v == nullptr)   // steal: oldest releasing voice, else oldest voice
        {
            for (auto& x : voices) if (! x.isHeld() && (v == nullptr || x.age < v->age)) v = &x;
            if (v == nullptr) for (auto& x : voices) if (v == nullptr || x.age < v->age) v = &x;
        }
        v->age = ++counter;
        v->trigger (note, vel, false);
    }

    void noteOff (int note)
    {
        if (params.mono)
        {
            noteStack.erase (std::remove (noteStack.begin(), noteStack.end(), note), noteStack.end());
            if (noteStack.empty()) voices[0].release();
            else                   voices[0].legato (noteStack.back());
            return;
        }
        for (auto& x : voices) if (x.isHeld() && x.getNote() == note) x.release();
    }

    void allNotesOff()
    {
        noteStack.clear();
        for (auto& v : voices) if (v.isActive()) v.release();
    }

    float renderSample()
    {
        cutoffSmooth += (params.cutoff - cutoffSmooth) * cutoffCoef;

        RenderContext c;
        c.p = &params;
        c.lfo = nextLfo();
        c.bend = bend;
        c.glideCoef = glideCoef;
        c.cutoff = cutoffSmooth;
        c.sampleRate = (float) sampleRate;

        float sum = 0.0f;
        for (auto& v : voices) sum += v.render (c);
        return sum;
    }

private:
    float nextLfo()
    {
        static const float beats[] = { 1.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 1.0f / 3.0f, 1.0f / 6.0f };
        const int sync = juce::jlimit (0, 7, params.lfoSync);
        const float rateHz = sync == 0 ? params.lfoRate : (hostBpm / 60.0f) / beats[sync];

        lfoPhase += rateHz / (float) sampleRate;
        while (lfoPhase >= 1.0f) { lfoPhase -= 1.0f; shValue = random.nextFloat() * 2.0f - 1.0f; }

        float raw = 0.0f;
        switch (params.lfoShape)
        {
            case 0:  raw = std::sin (2.0f * kPi * lfoPhase); break;
            case 1:  raw = 4.0f * std::abs (lfoPhase - 0.5f) - 1.0f; break;
            case 2:  raw = 1.0f - 2.0f * lfoPhase; break;
            case 3:  raw = lfoPhase < 0.5f ? 1.0f : -1.0f; break;
            default: raw = shValue; break;
        }
        lfoSmooth += (raw - lfoSmooth) * lfoCoef;   // tiny smoothing = no clicks
        return lfoSmooth;
    }

    std::array<Voice, kNumVoices> voices;
    std::vector<int> noteStack { };
    SynthParams params;
    juce::Random random;
    double sampleRate = 44100.0;
    float hostBpm = 140.0f, bend = 0.0f, glideCoef = 1.0f;
    float cutoffSmooth = 900.0f, cutoffCoef = 0.01f; bool cutoffInit = false;
    float lfoPhase = 0.0f, lfoSmooth = 0.0f, lfoCoef = 0.01f, shValue = 0.0f;
    uint64_t counter = 0;
};
} // namespace s4
