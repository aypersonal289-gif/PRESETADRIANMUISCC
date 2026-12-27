#pragma once
#include "PluginProcessor.h"
#include "GUI/Widgets.h"
#include "GUI/EqGraph.h"

struct Content : juce::Component, private juce::Timer
{
    explicit Content (AdmProcessor&);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    template <class T> T* add (T* c, juce::Rectangle<int> r) { owned.add (c); addAndMakeVisible (c); c->setBounds (r); return c; }
    juce::TextButton* button (const juce::String&, juce::Rectangle<int>, std::function<void()>);
    void advanced (const juce::String&, const juce::StringArray&);
    void presetMenu(); void saveDialog(); void loadDialog();
    AdmProcessor& p;
    juce::Image header;
    juce::OwnedArray<juce::Component> owned;
    std::unique_ptr<adm::Advanced> overlay;
    std::unique_ptr<juce::FileChooser> chooser;
    adm::EqGraph graph;
    adm::Knob *divKnob = nullptr, *timeKnob = nullptr;
    juce::TextButton* knee = nullptr;
    juce::String presetName { "PRESET ADRIANMUISC" };
    juce::TextButton* presetButton = nullptr;
};

class AdmEditor : public juce::AudioProcessorEditor
{
public:
    explicit AdmEditor (AdmProcessor&);
    ~AdmEditor() override;
    void resized() override;
private:
    adm::Look look;
    Content content;
};
