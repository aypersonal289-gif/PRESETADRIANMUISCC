#include "../Source/PluginProcessor.h"
#include "../Source/Presets/PresetManager.h"
#include <cstdio>
using adm::Presets;
static int fails = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8()); if (! ok) ++fails; }

// Procesa 2 s de seno con bloques variables; devuelve la salida (canal L)
static std::vector<float> run (AdmProcessor& p, double sr, float hz, float amp, bool& clean)
{
    p.prepareToPlay (sr, 2048);
    std::vector<float> out; juce::Random rnd (1); double ph = 0; juce::MidiBuffer midi;
    while (out.size() < (size_t) (sr * 2))
    {
        juce::AudioBuffer<float> b (2, 1 + rnd.nextInt (2048));
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = amp * (float) std::sin (ph); ph += juce::MathConstants<double>::twoPi * hz / sr;
            b.setSample (0, i, v); b.setSample (1, i, v);
        }
        p.processBlock (b, midi);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 1.0f) clean = false;
        out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples());
    }
    return out;
}
static double freqOf (const std::vector<float>& x, double sr)
{
    int first = -1, last = 0, n = 0;
    for (size_t i = x.size() / 2; i < x.size(); ++i)
        if (x[i - 1] <= 0 && x[i] > 0) { if (first < 0) first = (int) i; else ++n; last = (int) i; }
    return n > 0 ? n * sr / (last - first) : 0;
}
static float rms (const std::vector<float>& x) { double s = 0; for (size_t i = x.size() / 2; i < x.size(); ++i) s += x[i] * x[i]; return (float) std::sqrt (s / (double) (x.size() / 2)); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    AdmProcessor p; auto& s = p.state;
    auto set = [&s] (const char* id, float v) { Presets::set (s, id, v); };
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
        for (int i = 0; i < 10; ++i)
        {
            Presets::loadFactory (s, i); bool clean = true; run (p, sr, 220.f, 0.9f, clean);
            if (! clean || i == 9) check (clean, "presets sin NaN ni clipping @ " + juce::String (sr));
        }
    auto only = [&] (const char* id) { Presets::reset (s); for (auto m : { "tunerOn", "eqOn", "compOn", "deOn", "exOn", "rvOn", "dlOn" }) set (m, 0); if (id) set (id, 1); };
    bool clean = true;
    for (double sr : { 44100.0, 96000.0 })
    {
        only ("tunerOn"); set ("speed", 0); set ("human", 0);
        const double f = freqOf (run (p, sr, 450.f, 0.5f, clean), sr);
        check (std::abs (f - 440.0) < 2.0, "afinador 450 Hz -> " + juce::String (f, 2) + " Hz @ " + juce::String (sr));
    }
    only (nullptr); const float ref = rms (run (p, 48000, 1000.f, 0.25f, clean));
    auto differs = [&] (const char* on, const char* name, float hz)
    {
        only (nullptr); const float a = rms (run (p, 48000, hz, 0.25f, clean));
        set (on, 1); const float b = rms (run (p, 48000, hz, 0.25f, clean));
        check (std::abs (juce::Decibels::gainToDecibels (b / a)) > 0.2f, juce::String (name) + " cambia el audio: " + juce::String (juce::Decibels::gainToDecibels (b / a), 2) + " dB");
    };
    check (std::abs (ref - 0.25f * 0.7071f) < 0.005f, "todo apagado = señal transparente");
    differs ("compOn", "compresor", 1000); differs ("deOn", "de-esser", 7000); differs ("exOn", "excitador", 4000);
    differs ("rvOn", "reverb", 1000); differs ("dlOn", "delay", 437);
    only ("eqOn"); set ("g2", 6); set ("f2", 1000);
    const float eqDb = juce::Decibels::gainToDecibels (rms (run (p, 48000, 1000.f, 0.1f, clean)) / (0.1f * 0.7071f));
    check (std::abs (eqDb - 6.f) < 0.5f, "EQ +6 dB a 1 kHz mide " + juce::String (eqDb, 2) + " dB");
    Presets::loadFactory (s, 1); juce::MemoryBlock mb; p.getStateInformation (mb);
    AdmProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    check (std::abs (q.state.getRawParameterValue ("thr")->load() + 24.f) < 0.01f, "el estado del proyecto se guarda y recupera");
    auto file = juce::File::createTempFile ("admpreset");
    Presets::save (s, file); Presets::reset (s);
    check (Presets::load (s, file) && std::abs (s.getRawParameterValue ("makeup")->load() - 5.f) < 0.01f, "guardar y cargar preset");
    file.deleteFile();
    if (argc > 1)
    {
        Presets::reset (s); set ("g1", 5); set ("g2", 1); set ("g3", 2); set ("g4", 6); run (p, 48000, 440.f, 0.4f, clean);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->setSize (1536, 1024);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
        juce::File out (argv[1]); juce::FileOutputStream os (out); os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), os);
    }
    check (clean, "salida siempre finita y <= 0 dBFS");
    std::printf ("%d fallos\n", fails);
    return fails == 0 ? 0 : 1;
}
