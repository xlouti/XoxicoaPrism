#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Xoxicoa Prism look: warm amber + coral light on a dark ink-plum background.
namespace xp::ui
{
namespace col
{
inline const juce::Colour bg0   { 0xff0b090e };
inline const juce::Colour bg1   { 0xff17121b };
inline const juce::Colour panel { 0xff1a151f };
inline const juce::Colour panelHi { 0xff221b28 };
inline const juce::Colour amber { 0xffffb020 };
inline const juce::Colour coral { 0xffff5a36 };
inline const juce::Colour gold  { 0xffffe29a };
inline const juce::Colour fg    { 0xfff4ede4 };
inline const juce::Colour dim   { 0xff8f8478 };
inline const juce::Colour track { 0xff2c2532 };
}

inline juce::Font font (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

// pitch (semitones) -> grain colour: low = coral, 0 = amber, high = pale gold
inline juce::Colour pitchColour (float semis)
{
    const float t = juce::jlimit (-1.0f, 1.0f, semis / 24.0f);
    return t < 0 ? col::amber.interpolatedWith (col::coral, -t * 1.6f > 1 ? 1.0f : -t * 1.6f)
                 : col::amber.interpolatedWith (col::gold, juce::jmin (1.0f, t * 1.6f));
}

inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent = col::amber)
{
    g.setGradientFill (juce::ColourGradient (col::panelHi, r.getX(), r.getY(), col::panel, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (accent.withAlpha (0.20f));
    g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);
    if (title.isNotEmpty())
    {
        g.setColour (accent);
        g.fillRoundedRectangle (r.getX() + 14.0f, r.getY() + 12.0f, 3.0f, 11.0f, 1.5f);
        g.setColour (col::fg);
        g.setFont (font (11.5f, true));
        g.drawText (title, (int) r.getX() + 22, (int) r.getY() + 9, 220, 17, juce::Justification::centredLeft);
    }
}
} // namespace xp::ui
