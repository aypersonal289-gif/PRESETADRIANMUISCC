#pragma once
#include "Params.h"
#include "DSP/Tuner.h"
#include "DSP/Equalizer.h"
#include "DSP/Dynamics.h"
#include "DSP/Effects.h"

class AdmProcessor : public juce::AudioProcessor
{
public:
    AdmProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PRESET ADRIANMUISC"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter ("bypass"); }

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState state;
    adm::Tuner tuner; adm::Compressor comp; adm::DeEsser deesser;
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    static constexpr int kScope = 2048;
    std::atomic<float> scope[kScope] {}; std::atomic<int> scopePos { 0 };
private:
    float get (const char* id) const { return state.getRawParameterValue (id)->load(); }
    adm::EqSettings eqSettings() const;
    void chunk (juce::AudioBuffer<float>&, double bpm);
    adm::Equalizer eq; adm::Exciter exciter; adm::Reverb reverb; adm::Delay delay; adm::Limiter limiter;
    adm::Switch sw[7], global;
    juce::SmoothedValue<float> inGain, outGain;
    double lastBpm = 120.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdmProcessor)
};
