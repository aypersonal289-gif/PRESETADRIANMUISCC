#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* const switches[] = { "tunerOn", "eqOn", "compOn", "deOn", "exOn", "dlOn", "rvOn" };

AdmProcessor::AdmProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, &undo, "ADRIANMUISC", adm::layout()) {}

bool AdmProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}
adm::EqSettings AdmProcessor::eqSettings() const
{
    return { { get ("f1"), get ("f2"), get ("f3"), get ("f4") }, { get ("g1"), get ("g2"), get ("g3"), get ("g4") },
             { get ("q1"), get ("q2"), get ("q3"), get ("q4") }, get ("hp"), get ("lp") };
}
void AdmProcessor::prepareToPlay (double sr, int)
{
    tuner.prepare (sr); eq.prepare (sr, eqSettings()); comp.prepare (sr); deesser.prepare (sr);
    exciter.prepare (sr); reverb.prepare (sr); delay.prepare (sr); limiter.prepare (sr);
    for (int i = 0; i < 7; ++i) sw[i].prepare (sr, get (switches[i]) > 0.5f);
    global.prepare (sr, get ("bypass") < 0.5f);
    inGain.reset (sr, 0.02); outGain.reset (sr, 0.02);
    inGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (get ("inGain")));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (get ("output")));
}
void AdmProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || total == 0) return;
    if (getTotalNumInputChannels() == 1) buffer.copyFrom (1, 0, buffer, 0, 0, total);
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) lastBpm = *bpm;
    for (int start = 0; start < total; start += adm::kChunk)
    {
        juce::AudioBuffer<float> part (buffer.getArrayOfWritePointers(), 2, start, juce::jmin (adm::kChunk, total - start));
        chunk (part, lastBpm);
    }
}
void AdmProcessor::chunk (juce::AudioBuffer<float>& b, double bpm)
{
    const int n = b.getNumSamples();
    global.save (b);
    inGain.setTargetValue (juce::Decibels::decibelsToGain (get ("inGain")));
    inGain.applyGain (b, n);
    inPeak = juce::jmax (inPeak.load() * 0.97f, b.getMagnitude (0, n));

    auto module = [&] (int i, auto&& fn) { sw[i].save (b); fn(); sw[i].apply (b, get (switches[i]) > 0.5f); };
    module (0, [&] { tuner.process (b, (int) get ("key"), (int) get ("scale"), get ("speed"), get ("sens"), get ("human"), get ("ref")); });
    module (1, [&] { eq.process (b, eqSettings()); });
    module (2, [&] { comp.process (b, get ("thr"), get ("ratio"), get ("att"), get ("rel"), get ("knee"), get ("makeup")); });
    module (3, [&] { deesser.process (b, get ("deFreq"), get ("deThr"), get ("deRange"), get ("deAmt"), get ("deListen") > 0.5f); });
    module (4, [&] { exciter.process (b, (int) get ("exMode"), get ("exAmt"), get ("exInt"), get ("exFreq"), get ("exMix")); });
    module (5, [&] { delay.process (b, (int) get ("dlMode"), [&] {
                        static const double beats[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 4.0 };
                        return get ("dlSync") > 0.5f ? (float) (60000.0 / juce::jmax (20.0, bpm) * beats[(int) get ("dlDiv")]) : get ("dlTime"); }(),
                        get ("dlFb"), get ("dlMix"), get ("dlLo"), get ("dlHi")); });
    module (6, [&] { reverb.process (b, (int) get ("rvType"), get ("rvMix"), get ("rvPre"), get ("rvDecay"), get ("rvHi"), get ("rvLo")); });

    outGain.setTargetValue (juce::Decibels::decibelsToGain (get ("output")));
    outGain.applyGain (b, n);
    limiter.process (b, get ("limOn") > 0.5f);
    global.apply (b, get ("bypass") < 0.5f);
    outPeak = juce::jmax (outPeak.load() * 0.97f, b.getMagnitude (0, n));
    int p = scopePos.load();
    for (int i = 0; i < n; ++i) { scope[p].store (b.getSample (0, i), std::memory_order_relaxed); p = (p + 1) % kScope; }
    scopePos = p;
}
void AdmProcessor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto x = state.copyState().createXml()) copyXmlToBinary (*x, d);
}
void AdmProcessor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
        if (x->hasTagName (state.state.getType())) { state.replaceState (juce::ValueTree::fromXml (*x)); undo.clearUndoHistory(); }
}
juce::AudioProcessorEditor* AdmProcessor::createEditor() { return new AdmEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AdmProcessor(); }
