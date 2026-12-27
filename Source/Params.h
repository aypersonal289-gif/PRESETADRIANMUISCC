#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
namespace adm
{
struct P { const char* id; const char* name; float lo, hi, def, mid; const char* unit; const char* choices; };
// choices != nullptr -> lista; unit "sw" -> interruptor
inline const std::vector<P>& params()
{
    static const std::vector<P> v = {
    {"tunerOn","Afinador",0,1,1,0,"sw"}, {"key","Tonalidad",0,11,0,0,"","C|C#|D|D#|E|F|F#|G|G#|A|A#|B"},
    {"scale","Escala",0,2,0,0,"","Chromatic|Major|Minor"}, {"speed","Velocidad",0,400,25,80,"ms"},
    {"sens","Sensibilidad",0,1,0.5f,0,"%"}, {"human","Humanize",0,1,0.2f,0,"%"}, {"ref","Referencia A4",415,466,440,0,"Hz"},
    {"eqOn","Ecualizador",0,1,1,0,"sw"}, {"hp","High Pass",20,1000,20,120,"Hz"}, {"lp","Low Pass",1000,20000,20000,6000,"Hz"},
    {"f1","Low Freq",30,500,65,120,"Hz"}, {"g1","Low",-12,12,0,0,"dB"}, {"q1","Low Q",0.2f,8,1,1,""},
    {"f2","Mid Freq",150,2000,350,500,"Hz"}, {"g2","Mid",-12,12,0,0,"dB"}, {"q2","Mid Q",0.2f,8,1,1,""},
    {"f3","High Freq",800,8000,2400,2500,"Hz"}, {"g3","High",-12,12,0,0,"dB"}, {"q3","High Q",0.2f,8,1,1,""},
    {"f4","Air Freq",5000,18000,10000,10000,"Hz"}, {"g4","Air",-12,12,0,0,"dB"}, {"q4","Air Q",0.3f,2,0.7f,0,""},
    {"compOn","Compresor",0,1,1,0,"sw"}, {"thr","Threshold",-60,0,-18,0,"dB"}, {"ratio","Ratio",1,20,4,4,":1"},
    {"att","Attack",0.1f,100,10,10,"ms"}, {"rel","Release",10,1000,100,150,"ms"}, {"knee","Knee",0,18,6,0,"dB"}, {"makeup","Makeup",0,24,2,0,"dB"},
    {"deOn","De-Esser",0,1,1,0,"sw"}, {"deThr","De-Ess Threshold",-60,0,-28,0,"dB"}, {"deFreq","De-Ess Freq",2000,12000,6500,0,"Hz"},
    {"deRange","Range",-24,0,-12,0,"dB"}, {"deAmt","Intensidad",0,1,0.8f,0,"%"}, {"deListen","Listen",0,1,0,0,"sw"},
    {"exOn","Excitador",0,1,1,0,"sw"}, {"exMode","Modo",0,2,0,0,"","Warm|Bright|Air"}, {"exAmt","Amount",0,1,0.4f,0,"%"},
    {"exInt","Intensity",0,1,0.3f,0,"%"}, {"exFreq","Exciter Freq",1000,8000,3000,0,"Hz"}, {"exMix","Exciter Mix",0,1,0.5f,0,"%"},
    {"rvOn","Reverb",0,1,1,0,"sw"}, {"rvType","Tipo",0,3,1,0,"","Room|Hall|Plate|Cathedral"}, {"rvMix","Reverb Mix",0,1,0.25f,0,"%"},
    {"rvPre","Pre-Delay",0,200,20,0,"ms"}, {"rvDecay","Decay",0.3f,8,1.8f,2,"s"}, {"rvHi","Rev High Cut",1000,20000,8000,6000,"Hz"}, {"rvLo","Rev Low Cut",20,1000,150,150,"Hz"},
    {"dlOn","Delay",0,1,1,0,"sw"}, {"dlMode","Modo Delay",0,2,0,0,"","Stereo|Ping Pong|Slapback"}, {"dlSync","Tempo Sync",0,1,1,0,"sw"},
    {"dlDiv","Division",0,6,3,0,"","1/16|1/8|1/8.|1/4|1/4.|1/2|1/1"}, {"dlTime","Time libre",1,2000,375,300,"ms"}, {"dlFb","Feedback",0,0.95f,0.35f,0,"%"},
    {"dlMix","Delay Mix",0,1,0.3f,0,"%"}, {"dlLo","Dly Low Cut",20,2000,200,200,"Hz"}, {"dlHi","Dly High Cut",1000,20000,8000,6000,"Hz"},
    {"inGain","Input Gain",-24,24,0,0,"dB"}, {"output","Output",-24,12,0,0,"dB"}, {"limOn","Limiter",0,1,1,0,"sw"}, {"bypass","Bypass General",0,1,0,0,"sw"} };
    return v;
}
inline juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& p : params())
    {
        const juce::ParameterID id { p.id, 1 };
        if (p.choices != nullptr)
            l.add (std::make_unique<juce::AudioParameterChoice> (id, p.name, juce::StringArray::fromTokens (p.choices, "|", ""), (int) p.def));
        else if (juce::String (p.unit) == "sw")
            l.add (std::make_unique<juce::AudioParameterBool> (id, p.name, p.def > 0.5f));
        else
        {
            juce::NormalisableRange<float> r (p.lo, p.hi);
            if (p.mid > p.lo && p.mid < p.hi) r.setSkewForCentre (p.mid);
            const juce::String u (p.unit);
            auto text = [u] (float v, int)
            {
                if (u == "%") return juce::String (juce::roundToInt (v * 100.f)) + "%";
                if (u.isEmpty()) return juce::String (v, 2);
                if (u == "Hz" && v >= 1000) return juce::String (v / 1000.f, 1) + " kHz";
                return juce::String (v, (u == "Hz" || u == "ms") ? 0 : 1) + (u == ":1" ? "" : " ") + u;
            };
            auto back = [u] (const juce::String& s) { return s.getFloatValue() * (u == "%" ? 0.01f : s.containsIgnoreCase ("k") ? 1000.f : 1.f); };
            l.add (std::make_unique<juce::AudioParameterFloat> (id, p.name, r, p.def,
                   juce::AudioParameterFloatAttributes().withStringFromValueFunction (text).withValueFromStringFunction (back)));
        }
    }
    return l;
}
}
