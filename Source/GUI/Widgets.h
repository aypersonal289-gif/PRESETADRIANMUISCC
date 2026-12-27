#pragma once
#include "Theme.h"
#include "../Params.h"
namespace adm
{
using APVTS = juce::AudioProcessorValueTreeState;
struct Knob : juce::Component
{
    juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    juce::String title; bool inside; std::unique_ptr<APVTS::SliderAttachment> att;
    Knob (APVTS& st, const char* id, juce::String t, bool valueInside = false) : title (std::move (t)), inside (valueInside)
    {
        addAndMakeVisible (s); att = std::make_unique<APVTS::SliderAttachment> (st, id, s);
        if (auto* p = st.getParameter (id)) s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        s.onValueChange = [this] { repaint(); };
    }
    int textH() const { return inside ? 0 : (title.isEmpty() ? 18 : 36); }
    void resized() override { s.setBounds (0, 0, getWidth(), getHeight() - textH()); }
    void paintOverChildren (juce::Graphics& g) override
    {
        g.setColour (text);
        if (inside) { g.setFont (font (22.f)); g.drawText (s.getTextFromValue (s.getValue()), getLocalBounds(), juce::Justification::centred); return; }
        g.setFont (font (16.f));
        if (title.isNotEmpty()) g.drawText (title, 0, getHeight() - 37, getWidth(), 18, juce::Justification::centred);
        g.drawText (s.getTextFromValue (s.getValue()), 0, getHeight() - 19, getWidth(), 18, juce::Justification::centred);
    }
};
struct Toggle : juce::TextButton
{
    std::unique_ptr<APVTS::ButtonAttachment> att;
    Toggle (APVTS& st, const char* id, const juce::String& t) : juce::TextButton (t)
    { setClickingTogglesState (true); att = std::make_unique<APVTS::ButtonAttachment> (st, id, *this); }
};
struct Choice : juce::ComboBox
{
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
    Choice (APVTS& st, const char* id)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id))) addItemList (p->choices, 1);
        att = std::make_unique<APVTS::ComboBoxAttachment> (st, id, *this);
    }
};
// Ajustes avanzados de un módulo (lo que no cabe en el frontal)
struct Advanced : juce::Component
{
    juce::String title; juce::OwnedArray<juce::Component> items; juce::OwnedArray<juce::Label> labels; juce::TextButton close { "Cerrar" };
    Advanced (APVTS& st, juce::String t, const juce::StringArray& ids) : title (std::move (t))
    {
        for (const auto& id : ids)
            for (const auto& p : params())
                if (id == p.id)
                {
                    if (p.choices != nullptr) { items.add (new Choice (st, p.id)); auto* l = labels.add (new juce::Label ({}, p.name)); l->setJustificationType (juce::Justification::centred); addAndMakeVisible (l); }
                    else if (juce::String (p.unit) == "sw") { items.add (new Toggle (st, p.id, p.name)); labels.add (new juce::Label()); }
                    else { items.add (new Knob (st, p.id, p.name)); labels.add (new juce::Label()); }
                    addAndMakeVisible (items.getLast());
                }
        addAndMakeVisible (close); close.onClick = [this] { setVisible (false); };
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xee07060f)); g.setColour (purple); g.drawRect (getLocalBounds(), 2);
        g.setColour (text); g.setFont (font (28.f, true)); g.drawText (title, 0, 20, getWidth(), 34, juce::Justification::centred);
    }
    void resized() override
    {
        for (int i = 0; i < items.size(); ++i)
        {
            const int x = 40 + (i % 4) * 175, y = 80 + (i / 4) * 150;
            if (dynamic_cast<Knob*> (items[i]) != nullptr) items[i]->setBounds (x, y, 150, 135);
            else { items[i]->setBounds (x, y + 45, 150, 36); labels[i]->setBounds (x, y + 85, 150, 22); }
        }
        close.setBounds (getWidth() / 2 - 70, getHeight() - 56, 140, 36);
    }
};
}
