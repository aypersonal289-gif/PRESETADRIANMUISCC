#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
namespace adm
{
const juce::Colour purple (0xff8b2cf5), blue (0xff1e90ff), cyan (0xff17e6d5), green (0xff25e07a), panelBg (0xff0e0c1a), line (0xff4a3a86), text (0xffe9e4ff), gold (0xffffd23a);
inline juce::Font font (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff121022)); setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::PopupMenu::backgroundColourId, panelBg); setColour (juce::PopupMenu::highlightedBackgroundColourId, purple);
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff15122a)); setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3a18c8));
        setColour (juce::TextButton::textColourOffId, text); setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override
    {
        const float r = (float) juce::jmin (w, h) * 0.5f - 4.f, cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
        const float a = a0 + pos * (a1 - a0), th = juce::jmax (3.5f, r * 0.11f);
        juce::Path back, val; back.addCentredArc (cx, cy, r, r, 0, a0, a1, true); val.addCentredArc (cx, cy, r, r, 0, a0, a, true);
        g.setColour (juce::Colour (0xff211d38)); g.strokePath (back, juce::PathStrokeType (th));
        g.setColour (purple.withAlpha (0.25f)); g.strokePath (val, juce::PathStrokeType (th * 2.2f));
        g.setGradientFill ({ purple, cx - r, cy + r, blue, cx + r, cy - r, false }); g.strokePath (val, juce::PathStrokeType (th));
        const float k = r * 0.76f;
        g.setGradientFill ({ juce::Colour (0xff3b384c), cx - k, cy - k, juce::Colour (0xff07060d), cx + k * 0.6f, cy + k, false });
        g.fillEllipse (cx - k, cy - k, k * 2, k * 2);
        g.setColour (juce::Colour (0xff55506e)); g.drawEllipse (cx - k, cy - k, k * 2, k * 2, 1.2f);
        g.setColour (text); g.drawLine ({ { cx + std::sin (a) * k * 0.55f, cy - std::cos (a) * k * 0.55f }, { cx + std::sin (a) * k * 0.9f, cy - std::cos (a) * k * 0.9f } }, 2.5f);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.5f);
        g.setColour (over ? bg.brighter (0.15f) : bg); g.fillRoundedRectangle (r, 9.f);
        g.setColour (b.getToggleState() ? purple.brighter (0.4f) : line); g.drawRoundedRectangle (r, 9.f, 1.5f);
    }
};
}
