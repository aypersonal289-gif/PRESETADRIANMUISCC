#pragma once
#include "Common.h"
namespace adm
{
using SVF = juce::dsp::StateVariableTPTFilter<float>;
inline void initFilter (SVF& f, double sr, juce::dsp::StateVariableTPTFilterType t)
{ f.prepare ({ sr, 4096u, 2 }); f.setType (t); f.reset(); }
using LineT = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>;

struct Exciter   // saturación armónica en paralelo, con sobremuestreo x2
{
    juce::dsp::Oversampling<float> os { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR };
    SVF hp; double sr = 44100;
    void prepare (double s) { sr = s; os.initProcessing (kChunk); os.reset(); initFilter (hp, s * 2, juce::dsp::StateVariableTPTFilterType::highpass); }
    // mode: 0 Warm (armónicos pares), 1 Bright, 2 Air
    void process (juce::AudioBuffer<float>& b, int mode, float amount, float intensity, float freq, float mix)
    {
        static const float scale[] = { 0.25f, 1.f, 2.f };
        hp.setCutoffFrequency (juce::jlimit (50.f, (float) (sr * 0.45), freq * scale[mode]));
        const float drive = 1.f + intensity * 9.f;
        juce::dsp::AudioBlock<float> block (b);
        auto up = os.processSamplesUp (block);
        for (size_t c = 0; c < 2; ++c)
        {
            auto* d = up.getChannelPointer (c);
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float h = hp.processSample ((int) c, d[i]) * drive;
                float y = std::tanh (h);
                if (mode == 0) y = std::tanh (h + 0.35f * h * h) - 0.1f * std::tanh (h * h);
                d[i] += y / std::sqrt (drive) * amount * mix;
            }
        }
        os.processSamplesDown (block);
    }
};

struct Reverb   // reverb algorítmica (Freeverb de JUCE) con 4 caracteres
{
    juce::dsp::Reverb rv; LineT pre; SVF lo, hi; double sr = 44100; int lastType = -1;
    void prepare (double s)
    {
        sr = s; rv.prepare ({ s, (juce::uint32) kChunk, 2 }); rv.reset();
        pre.prepare ({ s, (juce::uint32) kChunk, 2 }); pre.setMaximumDelayInSamples ((int) (s * 0.3)); pre.reset();
        initFilter (lo, s, juce::dsp::StateVariableTPTFilterType::highpass);
        initFilter (hi, s, juce::dsp::StateVariableTPTFilterType::lowpass);
    }
    // type: 0 Room, 1 Hall, 2 Plate, 3 Cathedral
    void process (juce::AudioBuffer<float>& b, int type, float mix, float preMs, float decay, float highCut, float lowCut)
    {
        static const float damp[] = { 0.6f, 0.4f, 0.1f, 0.3f }, width[] = { 0.6f, 1.f, 1.f, 1.f },
                           stretch[] = { 0.6f, 1.f, 0.9f, 2.f }, extra[] = { 0.f, 8.f, 0.f, 25.f };
        const float g = std::pow (10.f, -0.09f / juce::jmax (0.1f, decay * stretch[type]));
        rv.setParameters ({ juce::jlimit (0.f, 1.f, (g - 0.7f) / 0.28f), damp[type], 0.33f, 0.f, width[type], 0.f });
        lo.setCutoffFrequency (lowCut); hi.setCutoffFrequency (juce::jmin (highCut, (float) (sr * 0.45)));
        const float d = (float) ((preMs + extra[type]) * 0.001 * sr);
        juce::AudioBuffer<float> wet (tmp, 2, b.getNumSamples());
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
            { pre.pushSample (c, b.getSample (c, i)); wet.setSample (c, i, pre.popSample (c, d)); }
        juce::dsp::AudioBlock<float> block (wet);
        rv.process (juce::dsp::ProcessContextReplacing<float> (block));
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float w = hi.processSample (c, lo.processSample (c, wet.getSample (c, i)));
                b.setSample (c, i, b.getSample (c, i) * (1.f - 0.5f * mix) + w * mix);
            }
    }
    float a[kChunk] {}, c2[kChunk] {}; float* tmp[2] { a, c2 };
};

struct Delay
{
    LineT line; SVF lo, hi; double sr = 44100; juce::SmoothedValue<float> time;
    void prepare (double s)
    {
        sr = s; line.prepare ({ s, (juce::uint32) kChunk, 2 }); line.setMaximumDelayInSamples ((int) (s * 4.0) + 8); line.reset();
        initFilter (lo, s, juce::dsp::StateVariableTPTFilterType::highpass);
        initFilter (hi, s, juce::dsp::StateVariableTPTFilterType::lowpass);
        time.reset (s, 0.15); time.setCurrentAndTargetValue ((float) (0.3 * s));
    }
    // mode: 0 Stereo, 1 Ping Pong, 2 Slapback
    void process (juce::AudioBuffer<float>& b, int mode, float ms, float fb, float mix, float lowCut, float highCut)
    {
        if (mode == 2) { ms = juce::jlimit (50.f, 180.f, ms); fb = 0.f; }
        time.setTargetValue ((float) (juce::jlimit (1.f, 4000.f, ms) * 0.001 * sr));
        lo.setCutoffFrequency (lowCut); hi.setCutoffFrequency (juce::jmin (highCut, (float) (sr * 0.45)));
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float t = time.getNextValue(); float out[2];
            for (int c = 0; c < 2; ++c) out[c] = hi.processSample (c, lo.processSample (c, line.popSample (c, t)));
            const float l = b.getSample (0, i), r = b.getSample (1, i);
            if (mode == 1) { line.pushSample (0, 0.5f * (l + r) + out[1] * fb); line.pushSample (1, out[0] * fb); }
            else           { line.pushSample (0, l + out[0] * fb);              line.pushSample (1, r + out[1] * fb); }
            b.setSample (0, i, l + out[0] * mix); b.setSample (1, i, r + out[1] * mix);
        }
    }
};
}
