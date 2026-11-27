#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"
#include "../Params.h"

namespace xp::ui
{
// Rotary knob bound to a host parameter. Drag up/right = more (Shift = fine), double-click = default, wheel works.
class Knob : public juce::Component, public juce::SettableTooltipClient
{
public:
    Knob (juce::RangedAudioParameter& p, const juce::String& label, juce::Colour accentCol = col::amber)
        : param (p), text (label), accent (accentCol), attach (p, [this] (float) { repaint(); }, nullptr)
    {
        def = findDef (p.paramID);
        bipolar = def && def->min < 0.0f && def->max > 0.0f;
        attach.sendInitialUpdate();
        setRepaintsOnMouseActivity (true);
    }
    float norm() const { return param.getValue(); }
    float maxD = 54.0f;

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const float labelH = 16.0f;
        auto ka = b.withTrimmedBottom (labelH);
        const float d = juce::jmin (maxD, juce::jmin (ka.getWidth(), ka.getHeight()) - 12.0f);
        const auto c = ka.getCentre();
        const float rad = d * 0.5f;
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
        const float v = norm(), av = a0 + v * (a1 - a0);
        const bool active = dragging || isMouseOverOrDragging();

        juce::Path track;
        track.addCentredArc (c.x, c.y, rad, rad, 0.0f, a0, a1, true);
        g.setColour (col::track);
        g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float from = bipolar ? a0 + (a1 - a0) * param.convertTo0to1 (0.0f) : a0;
        juce::Path val;
        val.addCentredArc (c.x, c.y, rad, rad, 0.0f, juce::jmin (from, av), juce::jmax (from, av), true);
        g.setColour (accent.withAlpha (active ? 0.30f : 0.16f));
        g.strokePath (val, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col::coral, c.x - rad, c.y + rad, accent == col::amber ? col::gold : accent, c.x + rad, c.y - rad, false));
        g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float br = rad * 0.72f;
        auto cap = juce::Rectangle<float> (br * 2, br * 2).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3140), cap.getX(), cap.getY(), juce::Colour (0xff141017), cap.getRight(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (active ? 0.22f : 0.12f));
        g.drawEllipse (cap, 1.0f);
        const juce::Point<float> p1 (c.x + std::sin (av) * br * 0.25f, c.y - std::cos (av) * br * 0.25f);
        const juce::Point<float> p2 (c.x + std::sin (av) * br * 0.85f, c.y - std::cos (av) * br * 0.85f);
        g.setColour (col::gold);
        g.drawLine ({ p1, p2 }, 2.2f);
        g.setColour (accent.withAlpha (0.9f));
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ c.x + std::sin (av) * rad, c.y - std::cos (av) * rad }));

        auto lr = b.removeFromBottom (labelH);
        g.setFont (font (10.5f, true));
        if (active)
        {
            g.setColour (col::gold);
            g.drawText (param.getCurrentValueAsText(), lr.expanded (8, 0), juce::Justification::centred, false);
        }
        else
        {
            g.setColour (col::dim);
            g.drawText (text.toUpperCase(), lr.expanded (8, 0), juce::Justification::centred, false);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isAltDown() || e.mods.isCommandDown()) { resetToDefault(); return; }
        dragging = true; accum = norm(); lastPos = e.position;
        attach.beginGesture();
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        const auto delta = e.position - lastPos;
        const float px = delta.x - delta.y;
        const float sens = e.mods.isShiftDown() ? 1.0f / 900.0f : 1.0f / 200.0f;
        accum = juce::jlimit (0.0f, 1.0f, accum + px * sens);
        attach.setValueAsPartOfGesture (param.convertFrom0to1 (accum));
        lastPos = e.position;
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragging) attach.endGesture();
        dragging = false;
        repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override { resetToDefault(); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const float dir = (std::abs (w.deltaY) > 0.0f ? w.deltaY : -w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
        const float step = e.mods.isShiftDown() ? 0.004f : 0.025f;
        attach.setValueAsCompleteGesture (param.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, norm() + (dir > 0 ? step : -step))));
    }

private:
    juce::RangedAudioParameter& param;
    juce::String text;
    juce::Colour accent;
    bool bipolar = false, dragging = false;
    const ParamDef* def = nullptr;
    juce::ParameterAttachment attach;
    float accum = 0.0f;
    juce::Point<float> lastPos;
    void resetToDefault() { attach.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue())); }
};

// Choice parameter as a pill: click opens a menu, the arrows step through the list.
class Selector : public juce::Component, public juce::SettableTooltipClient
{
public:
    Selector (juce::RangedAudioParameter& p, const juce::String& label)
        : param (p), text (label), attach (p, [this] (float) { repaint(); }, nullptr)
    {
        attach.sendInitialUpdate();
        setRepaintsOnMouseActivity (true);
    }
    int count() const { return juce::jmax (2, param.getNumSteps()); }
    int index() const { return juce::roundToInt (param.getValue() * (float) (count() - 1)); }
    void setIndex (int i) { attach.setValueAsCompleteGesture ((float) juce::jlimit (0, count() - 1, i)); }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const bool hasLabel = text.isNotEmpty();
        auto lr = hasLabel ? b.removeFromTop (13.0f) : juce::Rectangle<float>();
        auto r = b.reduced (1.0f);
        g.setColour (isMouseOver() ? col::panelHi.brighter (0.15f) : col::panelHi);
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (col::amber.withAlpha (0.45f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        g.setColour (col::fg);
        g.setFont (font (11.5f, true));
        g.drawText (param.getCurrentValueAsText(), r.reduced (16, 0), juce::Justification::centred, true);
        g.setColour (col::amber);
        auto arrow = [&] (float x, bool left)
        {
            juce::Path t;
            const float cy = r.getCentreY();
            if (left) t.addTriangle (x + 4, cy - 4, x + 4, cy + 4, x, cy);
            else      t.addTriangle (x, cy - 4, x, cy + 4, x + 4, cy);
            g.fillPath (t);
        };
        arrow (r.getX() + 7, true);
        arrow (r.getRight() - 11, false);
        if (hasLabel)
        {
            g.setColour (col::dim);
            g.setFont (font (9.5f, true));
            g.drawText (text.toUpperCase(), lr, juce::Justification::centred);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const float y0 = text.isNotEmpty() ? 13.0f : 0.0f;
        if (e.position.y < y0) return;
        if (e.position.x < 18.0f) { setIndex ((index() - 1 + count()) % count()); return; }
        if (e.position.x > (float) getWidth() - 18.0f) { setIndex ((index() + 1) % count()); return; }
        juce::PopupMenu m;
        for (int i = 0; i < count(); ++i)
            m.addItem (i + 1, param.getText ((float) i / (float) (count() - 1), 32), true, i == index());
        juce::Component::SafePointer<Selector> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp] (int r) { if (sp && r > 0) sp->setIndex (r - 1); });
    }

private:
    juce::RangedAudioParameter& param;
    juce::String text;
    juce::ParameterAttachment attach;
};

// Vertical stack of buttons for a small choice param (Route).
class Stack : public juce::Component, public juce::SettableTooltipClient
{
public:
    Stack (juce::RangedAudioParameter& p, const juce::String& label)
        : param (p), text (label), attach (p, [this] (float) { repaint(); }, nullptr)
    { attach.sendInitialUpdate(); }
    int count() const { return juce::jmax (2, param.getNumSteps()); }
    int index() const { return juce::roundToInt (param.getValue() * (float) (count() - 1)); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        auto lr = b.removeFromBottom (16.0f);
        const float rh = b.getHeight() / (float) count();
        for (int i = 0; i < count(); ++i)
        {
            auto cell = juce::Rectangle<float> (b.getX(), b.getY() + rh * (float) i, b.getWidth(), rh).reduced (1.0f, 2.0f);
            const bool on = i == index();
            g.setColour (on ? col::amber.withAlpha (0.22f) : col::panelHi);
            g.fillRoundedRectangle (cell, 8.0f);
            g.setColour (on ? col::amber : col::amber.withAlpha (0.25f));
            g.drawRoundedRectangle (cell, 8.0f, 1.0f);
            g.setColour (on ? col::gold : col::dim);
            g.setFont (font (10.5f, true));
            g.drawText (param.getText ((float) i / (float) (count() - 1), 24).toUpperCase(), cell, juce::Justification::centred);
        }
        g.setColour (col::dim);
        g.setFont (font (10.5f, true));
        g.drawText (text.toUpperCase(), lr, juce::Justification::centred);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const float h = (float) getHeight() - 16.0f;
        const int i = juce::jlimit (0, count() - 1, (int) (e.position.y / h * (float) count()));
        attach.setValueAsCompleteGesture ((float) i);
    }
private:
    juce::RangedAudioParameter& param;
    juce::String text;
    juce::ParameterAttachment attach;
};

// Big latching button for a bool param (FREEZE).
class Latch : public juce::Component, public juce::SettableTooltipClient
{
public:
    Latch (juce::RangedAudioParameter& p, const juce::String& label)
        : param (p), text (label), attach (p, [this] (float) { repaint(); }, nullptr)
    { attach.sendInitialUpdate(); setRepaintsOnMouseActivity (true); }
    bool on() const { return param.getValue() > 0.5f; }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (on())
        {
            g.setGradientFill (juce::ColourGradient (col::gold, r.getX(), r.getY(), col::amber, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 10.0f);
            g.setColour (col::bg0);
        }
        else
        {
            g.setColour (isMouseOver() ? col::panelHi.brighter (0.15f) : col::panelHi);
            g.fillRoundedRectangle (r, 10.0f);
            g.setColour (col::amber.withAlpha (0.6f));
            g.drawRoundedRectangle (r, 10.0f, 1.2f);
            g.setColour (col::amber);
        }
        g.setFont (font (13.0f, true));
        g.drawText (text, r, juce::Justification::centred);
    }
    void mouseDown (const juce::MouseEvent&) override { attach.setValueAsCompleteGesture (on() ? 0.0f : 1.0f); }
private:
    juce::RangedAudioParameter& param;
    juce::String text;
    juce::ParameterAttachment attach;
};

// Plain clickable button (GENERATE, preset arrows).
class Button : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Button (juce::String t, bool primaryStyle = false) : text (std::move (t)), primary (primaryStyle) { setRepaintsOnMouseActivity (true); }
    std::function<void()> onClick;
    float flash = 0.0f;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rr = r.getHeight() * 0.5f;
        if (primary)
        {
            g.setColour (col::amber.withAlpha (0.18f + 0.5f * flash));
            g.fillRoundedRectangle (r.expanded (1.0f), rr + 1);
            g.setGradientFill (juce::ColourGradient (col::coral, r.getX(), r.getCentreY(), col::amber, r.getRight(), r.getCentreY(), false));
            g.fillRoundedRectangle (r.reduced (2.0f), rr - 2);
            if (isMouseOver()) { g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (r.reduced (2.0f), rr - 2); }
            g.setColour (col::bg0);
            g.setFont (font (14.0f, true));
        }
        else
        {
            g.setColour (isMouseOver() ? col::panelHi.brighter (0.2f) : col::panelHi);
            g.fillRoundedRectangle (r, rr);
            g.setColour (col::amber.withAlpha (0.45f));
            g.drawRoundedRectangle (r, rr, 1.0f);
            g.setColour (col::amber);
            g.setFont (font (13.0f, true));
        }
        g.drawText (text, r, juce::Justification::centred);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
private:
    juce::String text;
    bool primary;
};
} // namespace xp::ui
