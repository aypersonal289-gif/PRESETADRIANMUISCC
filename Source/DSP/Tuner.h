#pragma once
#include "Common.h"
namespace adm
{
// Detector de tono YIN (voz monofónica) + desplazador de tono síncrono con el periodo
class Tuner
{
public:
    std::atomic<int> note { -1 };
    std::atomic<float> cents { 0.f }, hz { 0.f };

    void prepare (double s)
    {
        sr = s; dec = juce::jmax (1, (int) std::lround (sr / 22050.0)); asr = sr / dec;
        hist.assign (kWin + kMaxLag, 0.f); frame = hist; diff.assign (kMaxLag, 0.f);
        for (auto& d : delay) d.assign (kSize, 0.f);
        w = 0; count = 0; acc = 0; pos = 0; hop = 0; phase = 0; period = sr / 200.0; window = 2.0 * period;
        ratio = 1.0; target = 0.f; held = 0.f; lastNote = -1;
    }
    // scale: 0 cromática, 1 mayor, 2 menor natural
    void process (juce::AudioBuffer<float>& b, int key, int scale, float speedMs, float sens, float humanize, float ref)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float l = b.getSample (0, i), r = b.getSample (1, i);
            acc += 0.5f * (l + r);
            if (++count >= dec)
            {
                hist[(size_t) pos] = acc / (float) dec; pos = (pos + 1) % (int) hist.size(); acc = 0; count = 0;
                if (++hop >= 256) { hop = 0; analyse (key, scale, sens, ref); }
            }
            // suavizado de la corrección; Humanize relaja las notas sostenidas
            held = juce::jmin (1.f, held + 1.f / (float) (0.4 * sr));
            const float ms = speedMs + humanize * 300.f * held;
            const double k = 1.0 - (double) timeCoef (ms, sr);
            ratio += k * (std::pow (2.0, target / 12.0) - ratio);
            window += 0.002 * (2.0 * period - window);

            delay[0][(size_t) w] = l; delay[1][(size_t) w] = r;
            phase += (1.0 - ratio) / window; phase -= std::floor (phase);
            const double p2 = phase < 0.5 ? phase + 0.5 : phase - 0.5;
            const float g1 = (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * phase));
            for (int c = 0; c < 2; ++c)
                b.setSample (c, i, g1 * read (c, phase * window + 2.0) + (1.f - g1) * read (c, p2 * window + 2.0));
            w = (w + 1) & (kSize - 1);
        }
    }
private:
    static constexpr int kWin = 1024, kMaxLag = 400, kSize = 16384;
    float read (int c, double d) const
    {
        double x = (double) w - d; if (x < 0) x += kSize;
        const int i = (int) x; const float f = (float) (x - i);
        const auto& v = delay[c];
        return v[(size_t) (i & (kSize - 1))] * (1.f - f) + v[(size_t) ((i + 1) & (kSize - 1))] * f;
    }
    void unvoiced() { target = 0.f; note = -1; hz = 0.f; cents = 0.f; lastNote = -1; }
    void analyse (int key, int scale, float sens, float ref)
    {
        const int n = (int) hist.size();
        for (int i = 0; i < n; ++i) frame[(size_t) i] = hist[(size_t) ((pos + i) % n)];
        float energy = 0; for (int i = 0; i < kWin; ++i) energy += frame[(size_t) i] * frame[(size_t) i];
        if (energy / kWin < 1.0e-5f) return unvoiced();
        const int minLag = juce::jmax (2, (int) (asr / 1100.0)), maxLag = juce::jmin (kMaxLag - 1, (int) (asr / 65.0));
        float sum = 0; diff[0] = 1.f;
        for (int t = 1; t <= maxLag; ++t)
        {
            float d = 0; for (int i = 0; i < kWin; ++i) { const float e = frame[(size_t) i] - frame[(size_t) (i + t)]; d += e * e; }
            sum += d; diff[(size_t) t] = sum > 0 ? d * (float) t / sum : 1.f;
        }
        const float thr = 0.05f + 0.3f * sens;
        int t = minLag; while (t < maxLag && diff[(size_t) t] >= thr) ++t;
        if (t >= maxLag) return unvoiced();
        while (t + 1 < maxLag && diff[(size_t) (t + 1)] < diff[(size_t) t]) ++t;
        const float a = diff[(size_t) (t - 1)], bb = diff[(size_t) t], c = diff[(size_t) (t + 1)], den = a - 2 * bb + c;
        const double lag = t + (std::abs (den) > 1e-9f ? 0.5 * (a - c) / den : 0.0);
        const double f = asr / lag;
        period = sr / f; hz = (float) f;

        static const int major[] = { 0, 2, 4, 5, 7, 9, 11 }, minor[] = { 0, 2, 3, 5, 7, 8, 10 };
        const double midi = 69.0 + 12.0 * std::log2 (f / ref);
        int best = (int) std::lround (midi); double bestDist = 100;
        for (int m = (int) midi - 3; m <= (int) midi + 3; ++m)
        {
            const int deg = ((m - key) % 12 + 12) % 12;
            const bool ok = scale == 0 || std::find (scale == 1 ? major : minor, (scale == 1 ? major : minor) + 7, deg) != (scale == 1 ? major : minor) + 7;
            if (ok && std::abs (midi - m) < bestDist) { bestDist = std::abs (midi - m); best = m; }
        }
        if (best != lastNote) { held = 0.f; lastNote = best; }
        target = (float) (best - midi);
        note = ((best % 12) + 12) % 12; cents = (float) ((midi - best) * 100.0);
    }
    double sr = 44100, asr = 22050, period = 200, window = 400, ratio = 1, phase = 0;
    int dec = 2, w = 0, count = 0, pos = 0, hop = 0, lastNote = -1;
    float acc = 0, target = 0, held = 0;
    std::vector<float> hist, frame, diff, delay[2];
};
}
