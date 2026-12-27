#pragma once
#include "../Params.h"
namespace adm
{
// PRESET ADRIANMUISC FACTORY PRESETS: cada preset = valores por defecto + estos cambios
struct Factory { const char* name; const char* values; };
inline const Factory factory[] = {
 {"VOCAL RAP",        "speed=60 hp=90 g1=1 g2=-2 g3=3 g4=2 thr=-22 ratio=5 att=5 rel=80 makeup=4 rvType=0 rvMix=0.1 dlMix=0.08 dlDiv=1"},
 {"TRAP VOCAL",       "speed=0 human=0 hp=110 g2=-2 g3=2 g4=4 thr=-24 ratio=6 makeup=5 exMode=1 rvMix=0.3 rvDecay=2.4 dlMode=1 dlMix=0.2"},
 {"REGGAETON",        "speed=8 human=0.05 hp=100 g1=2 g3=3 g4=3 thr=-21 ratio=4.5 makeup=4 rvType=2 rvMix=0.2 dlDiv=1 dlMix=0.15"},
 {"VOCAL POP",        "speed=30 hp=90 g2=-1.5 g3=2 g4=4 thr=-20 ratio=3 makeup=3 exMode=2 rvType=2 rvMix=0.22"},
 {"VOZ PROFESIONAL",  "speed=80 human=0.4 hp=80 g2=-1 g3=1.5 g4=2 thr=-18 ratio=3 makeup=2 rvMix=0.12 dlMix=0.05"},
 {"VOCAL BRILLANTE",  "hp=110 g2=-2 g3=3 g4=6 deThr=-32 exMode=1 exAmt=0.6 rvType=2"},
 {"VOCAL GRAVE",      "hp=50 g1=4 f1=110 g2=-1 g3=2 exMode=0 exAmt=0.55 rvType=0 rvMix=0.15 dlMix=0.05"},
 {"VOCAL SUAVE",      "speed=120 human=0.5 g3=-2 g4=1 thr=-16 ratio=2.5 att=20 rel=200 knee=12 deThr=-32 exAmt=0.2 rvMix=0.3 dlMix=0.1"},
 {"VOCAL CRISTALINA", "hp=120 g2=-3 g4=5 f4=12000 exMode=2 exAmt=0.6 deThr=-30 rvType=2 rvMix=0.25 rvHi=12000"},
 {"RADIO VOICE",      "tunerOn=0 hp=300 lp=4500 g2=4 f2=1200 thr=-28 ratio=8 att=2 makeup=8 exOn=1 exMode=0 exAmt=0.7 rvOn=0 dlOn=0"} };

struct Presets
{
    using APVTS = juce::AudioProcessorValueTreeState;
    static juce::File folder()
    {
        auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("PRESET ADRIANMUISC/Presets");
        f.createDirectory(); return f;
    }
    static void set (APVTS& s, const juce::String& id, float value)
    {
        if (auto* p = s.getParameter (id))
        {
            p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (value)); p->endChangeGesture();
        }
    }
    static void reset (APVTS& s) { for (const auto& p : params()) set (s, p.id, p.def); }
    static void loadFactory (APVTS& s, int index)
    {
        reset (s);
        for (auto& kv : juce::StringArray::fromTokens (factory[index].values, " ", ""))
            set (s, kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
    }
    static bool save (APVTS& s, const juce::File& f)
    {
        juce::XmlElement x ("ADMPRESET");
        for (const auto& p : params())
            x.setAttribute (p.id, (double) s.getRawParameterValue (p.id)->load());
        return x.writeTo (f);
    }
    static bool load (APVTS& s, const juce::File& f)
    {
        auto x = juce::parseXML (f);
        if (x == nullptr || ! x->hasTagName ("ADMPRESET")) return false;
        for (const auto& p : params()) set (s, p.id, (float) x->getDoubleAttribute (p.id, p.def));
        return true;
    }
};
}
