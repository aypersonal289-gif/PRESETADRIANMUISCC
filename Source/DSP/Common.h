#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
namespace adm
{
constexpr int kChunk = 64;          // todo el DSP procesa en trozos de máx. 64 muestras

// Bypass sin clicks: mezcla suave entre la señal de entrada y la procesada
struct Switch
{
    juce::SmoothedValue<float> mix; float dry[2][kChunk];
    void prepare (double sr, bool on) { mix.reset (sr, 0.02); mix.setCurrentAndTargetValue (on ? 1.f : 0.f); }
    void save (const juce::AudioBuffer<float>& b) { for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::copy (dry[c], b.getReadPointer (c), b.getNumSamples()); }
    void apply (juce::AudioBuffer<float>& b, bool on)
    {
        mix.setTargetValue (on ? 1.f : 0.f);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float m = mix.getNextValue();
            for (int c = 0; c < 2; ++c) b.setSample (c, i, dry[c][i] + m * (b.getSample (c, i) - dry[c][i]));
        }
    }
};
inline float timeCoef (float ms, double sr) { return std::exp (-1.f / (float) (juce::jmax (0.01f, ms) * 0.001 * sr)); }
}
