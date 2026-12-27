#pragma once
#include "Common.h"
namespace adm
{
struct EqSettings { float f[4], g[4], q[4], hp, lp; };
// HPF, LPF (12 dB/oct), Low/Mid/High (campana) y Air (shelf)
class Equalizer
{
public:
    static constexpr int kStages = 6;
    using Coefs = juce::dsp::IIR::ArrayCoefficients<float>;
    static std::array<float, 6> design (int i, const EqSettings& s, double sr)
    {
        auto lim = [sr] (float f) { return juce::jlimit (10.f, (float) (sr * 0.45), f); };
        if (i == 0) return Coefs::makeHighPass (sr, lim (s.hp), 0.7071f);
        if (i == 1) return Coefs::makeLowPass (sr, lim (s.lp), 0.7071f);
        const int b = i - 2; const float gain = juce::Decibels::decibelsToGain (s.g[b]);
        return b == 3 ? Coefs::makeHighShelf (sr, lim (s.f[b]), s.q[b], gain) : Coefs::makePeakFilter (sr, lim (s.f[b]), s.q[b], gain);
    }
    void prepare (double s, const EqSettings& init)
    {
        sr = s; cur = init;
        for (int i = 0; i < kStages; ++i)
            for (int c = 0; c < 2; ++c) { *filt[i][c].coefficients = design (i, cur, sr); filt[i][c].reset(); }
    }
    void process (juce::AudioBuffer<float>& b, const EqSettings& t)
    {
        const float a = 0.15f;   // suavizado por trozo para evitar ruido al girar perillas
        auto glide = [a] (float& x, float y) { x += a * (y - x); };
        for (int i = 0; i < 4; ++i) { glide (cur.f[i], t.f[i]); glide (cur.g[i], t.g[i]); glide (cur.q[i], t.q[i]); }
        glide (cur.hp, t.hp); glide (cur.lp, t.lp);
        for (int i = 0; i < kStages; ++i)
        {
            const auto co = design (i, cur, sr);
            for (int c = 0; c < 2; ++c)
            {
                *filt[i][c].coefficients = co;
                auto* d = b.getWritePointer (c);
                for (int n = 0; n < b.getNumSamples(); ++n) d[n] = filt[i][c].processSample (d[n]);
            }
        }
    }
private:
    double sr = 44100; EqSettings cur {};
    juce::dsp::IIR::Filter<float> filt[kStages][2];
};
}
