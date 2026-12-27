#pragma once
#include "Common.h"
namespace adm
{
struct Compressor
{
    double sr = 44100; float env = 0; std::atomic<float> gr { 0.f };
    void prepare (double s) { sr = s; env = 0; }
    void process (juce::AudioBuffer<float>& b, float thr, float ratio, float att, float rel, float knee, float makeup)
    {
        const float ca = timeCoef (att, sr), cr = timeCoef (rel, sr), mk = juce::Decibels::decibelsToGain (makeup);
        float worst = 0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float x = juce::jmax (std::abs (b.getSample (0, i)), std::abs (b.getSample (1, i)));
            const float over = juce::Decibels::gainToDecibels (x, -100.f) - thr, slope = 1.f - 1.f / ratio;
            float red = 0;
            if (knee > 0 && std::abs (over) <= knee * 0.5f) red = slope * juce::square (over + knee * 0.5f) / (2.f * knee);
            else if (over > 0) red = slope * over;
            env = red + (red > env ? ca : cr) * (env - red);
            const float g = juce::Decibels::decibelsToGain (-env) * mk;
            for (int c = 0; c < 2; ++c) b.setSample (c, i, b.getSample (c, i) * g);
            worst = juce::jmax (worst, env);
        }
        gr = worst;
    }
};
// Divide la señal con un cruce Linkwitz-Riley y reduce solo la banda de sibilancias
struct DeEsser
{
    double sr = 44100; float env = 0; std::atomic<float> gr { 0.f };
    juce::dsp::LinkwitzRileyFilter<float> xo;
    void prepare (double s) { sr = s; env = 0; xo.prepare ({ s, (juce::uint32) kChunk, 2 }); xo.reset(); }
    void process (juce::AudioBuffer<float>& b, float freq, float thr, float range, float amount, bool listen)
    {
        xo.setCutoffFrequency (juce::jmin (freq, (float) (sr * 0.45)));
        const float ca = timeCoef (0.5f, sr), cr = timeCoef (60.f, sr);
        float worst = 0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            float lo[2], hi[2];
            for (int c = 0; c < 2; ++c) xo.processSample (c, b.getSample (c, i), lo[c], hi[c]);
            const float x = juce::jmax (std::abs (hi[0]), std::abs (hi[1]));
            env = x + (x > env ? ca : cr) * (env - x);
            const float over = juce::Decibels::gainToDecibels (env, -100.f) - thr;
            const float red = juce::jlimit (0.f, std::abs (range), over * amount);
            const float g = juce::Decibels::decibelsToGain (-red);
            for (int c = 0; c < 2; ++c) b.setSample (c, i, listen ? hi[c] : lo[c] + hi[c] * g);
            worst = juce::jmax (worst, red);
        }
        gr = worst;
    }
};
// Limitador de pico con techo de -0.3 dBFS; el recorte final es solo red de seguridad
struct Limiter
{
    float gain = 1, rel = 0.999f;
    void prepare (double s) { gain = 1; rel = timeCoef (80.f, s); }
    void process (juce::AudioBuffer<float>& b, bool on)
    {
        const float ceil = juce::Decibels::decibelsToGain (-0.3f);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float x = juce::jmax (std::abs (b.getSample (0, i)), std::abs (b.getSample (1, i)));
            const float need = (on && x > ceil) ? ceil / x : 1.f;
            gain = need < gain ? need : need + rel * (gain - need);
            for (int c = 0; c < 2; ++c)
            {
                float y = b.getSample (c, i) * gain;
                if (! std::isfinite (y)) y = 0;
                b.setSample (c, i, on ? juce::jlimit (-ceil, ceil, y) : y);
            }
        }
    }
};
}
