#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"
namespace adm
{
// Curva real del EQ + espectro de salida. Arrastrar puntos = frecuencia/ganancia, rueda = Q
struct EqGraph : juce::Component
{
    AdmProcessor& p; juce::dsp::FFT fft { 11 }; float data[4096] {}; int drag = -1;
    explicit EqGraph (AdmProcessor& pr) : p (pr) {}
    float v (const juce::String& id) const { return p.state.getRawParameterValue (id)->load(); }
    float xFor (float f) const { return std::log (f / 20.f) / std::log (1000.f) * (float) getWidth(); }
    float fFor (float x) const { return 20.f * std::pow (1000.f, juce::jlimit (0.f, 1.f, x / (float) getWidth())); }
    float yFor (float db) const { return (float) getHeight() * (0.5f - db / 26.f); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff080812));
        g.setColour (juce::Colour (0xff28243f));
        for (int d = -12; d <= 12; d += 6) g.drawHorizontalLine ((int) yFor ((float) d), 0, (float) getWidth());
        for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f }) g.drawVerticalLine ((int) xFor (f), 0, (float) getHeight());
        const double sr = p.getSampleRate() > 0 ? p.getSampleRate() : 44100.0;

        const int start = p.scopePos.load();
        for (int i = 0; i < 2048; ++i)
            data[i] = p.scope[(start + i) % AdmProcessor::kScope].load() * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / 2047.f));
        std::fill (data + 2048, data + 4096, 0.f);
        fft.performFrequencyOnlyForwardTransform (data);
        juce::Path spec; spec.startNewSubPath (0, (float) getHeight());
        for (int x = 0; x <= getWidth(); x += 3)
        {
            const int bin = juce::jlimit (0, 1023, (int) (fFor ((float) x) * 2048.0 / sr));
            const float db = juce::Decibels::gainToDecibels (data[bin] / 512.f, -90.f);
            spec.lineTo ((float) x, juce::jmap (juce::jlimit (-90.f, 0.f, db), -90.f, 0.f, (float) getHeight(), 0.f));
        }
        spec.lineTo ((float) getWidth(), (float) getHeight()); spec.closeSubPath();
        g.setColour (cyan.withAlpha (0.13f)); g.fillPath (spec);

        const EqSettings s { { v ("f1"), v ("f2"), v ("f3"), v ("f4") }, { v ("g1"), v ("g2"), v ("g3"), v ("g4") },
                             { v ("q1"), v ("q2"), v ("q3"), v ("q4") }, v ("hp"), v ("lp") };
        juce::dsp::IIR::Coefficients<float>::Ptr c[Equalizer::kStages];
        for (int i = 0; i < Equalizer::kStages; ++i) c[i] = new juce::dsp::IIR::Coefficients<float> (Equalizer::design (i, s, sr));
        juce::Path curve;
        for (int x = 0; x <= getWidth(); x += 2)
        {
            double m = 1.0; for (auto& k : c) m *= k->getMagnitudeForFrequency (fFor ((float) x), sr);
            const float y = yFor (juce::jlimit (-13.f, 13.f, (float) juce::Decibels::gainToDecibels (m)));
            x == 0 ? curve.startNewSubPath (0, y) : curve.lineTo ((float) x, y);
        }
        const bool on = v ("eqOn") > 0.5f;
        juce::ColourGradient grad (purple.brighter(), 0, 0, gold, (float) getWidth(), 0, false); grad.addColour (0.5, blue);
        if (on) g.setGradientFill (grad); else g.setColour (juce::Colours::grey);
        g.strokePath (curve, juce::PathStrokeType (3.f));
        for (int b = 0; b < 4; ++b)
        {
            g.setColour (b == 3 ? gold : (b == 0 ? juce::Colour (0xff6a5cff) : blue));
            g.fillEllipse (xFor (s.f[b]) - 9, yFor (s.g[b]) - 9, 18, 18);
            g.setColour (juce::Colours::white); g.drawEllipse (xFor (s.f[b]) - 9, yFor (s.g[b]) - 9, 18, 18, 1.5f);
        }
    }
    int nearest (juce::Point<float> m) const
    {
        for (int b = 0; b < 4; ++b)
            if (m.getDistanceFrom ({ xFor (v ("f" + juce::String (b + 1))), yFor (v ("g" + juce::String (b + 1))) }) < 16) return b;
        return -1;
    }
    void set (const juce::String& id, float value)
    { if (auto* q = p.state.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (value)); }
    void gesture (bool begin)
    {
        for (auto id : { "f", "g" })
            if (auto* q = p.state.getParameter (id + juce::String (drag + 1))) begin ? q->beginChangeGesture() : q->endChangeGesture();
    }
    void mouseDown (const juce::MouseEvent& e) override { drag = nearest (e.position); if (drag >= 0) { p.undo.beginNewTransaction(); gesture (true); } }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag < 0) return;
        set ("f" + juce::String (drag + 1), fFor (e.position.x));
        set ("g" + juce::String (drag + 1), juce::jlimit (-12.f, 12.f, (0.5f - e.position.y / (float) getHeight()) * 26.f));
    }
    void mouseUp (const juce::MouseEvent&) override { if (drag >= 0) gesture (false); drag = -1; }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const int b = nearest (e.position);
        if (b >= 0) set ("q" + juce::String (b + 1), v ("q" + juce::String (b + 1)) * (1.f + w.deltaY * 0.5f));
    }
};
}
