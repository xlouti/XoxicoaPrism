#pragma once
#include "Theme.h"
#include "../dsp/Common.h"

namespace xp::ui
{
// Live grain cloud: the capture buffer scrolls right-to-left (NOW = right edge), every grain is a glowing dot
// at the spot it reads from, its height = its pitch, its size = its envelope. Dots leave short trails.
class GrainView : public juce::Component
{
public:
    // Fisheye time axis: the last moments get most of the width (x = 1 - sqrt (age / window)).
    static float axis (float linearX) { return 1.0f - std::sqrt (juce::jlimit (0.0f, 1.0f, 1.0f - linearX)); }

    explicit GrainView (Viz& v) : viz (v) { setOpaque (false); }
    std::function<double()> bpm;

    void resized() override
    {
        trail = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
    }

    void tick()
    {
        if (! trail.isValid()) return;
        {
            juce::Image::BitmapData bd (trail, juce::Image::BitmapData::readWrite);
            for (int y = 0; y < bd.height; ++y)
            {
                auto* px = reinterpret_cast<juce::PixelARGB*> (bd.getLinePointer (y));
                for (int x = 0; x < bd.width; ++x) px[x].multiplyAlpha (0.86f);
            }
        }
        juce::Graphics g (trail);
        const float w = (float) getWidth(), h = (float) getHeight();
        const float mid = h * 0.5f;
        for (auto& gr : viz.grains)
        {
            const float x = gr.x.load (std::memory_order_relaxed);
            if (x < 0.0f || x > 1.0f) continue;
            const float semis = gr.pitch.load (std::memory_order_relaxed);
            const float e = juce::jlimit (0.0f, 1.0f, gr.env.load (std::memory_order_relaxed));
            const float sz = gr.size.load (std::memory_order_relaxed);
            const float px = axis (x) * w;
            const float py = mid - juce::jlimit (-1.0f, 1.0f, semis / 24.0f) * (h * 0.42f) + gr.pan.load() * 10.0f;
            const float r = 2.0f + e * (3.0f + juce::jlimit (0.0f, 1.0f, sz / 0.4f) * 6.0f);
            const auto c = pitchColour (semis);
            g.setColour (c.withAlpha (0.16f * (0.4f + e)));
            g.fillEllipse (juce::Rectangle<float> (r * 4.2f, r * 4.2f).withCentre ({ px, py }));
            g.setColour (c.withAlpha (0.35f + 0.6f * e));
            g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre ({ px, py }));
            g.setColour (juce::Colours::white.withAlpha (0.55f * e));
            g.fillEllipse (juce::Rectangle<float> (r * 0.8f, r * 0.8f).withCentre ({ px, py }));
            if (gr.rev.load() != 0)
            {
                g.setColour (c.withAlpha (0.5f * e));
                g.drawLine (px, py, px + r * 3.0f, py, 1.2f);
            }
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const float w = b.getWidth(), h = b.getHeight(), mid = h * 0.5f;
        g.setColour (juce::Colour (0xff100c13));
        g.fillRoundedRectangle (b, 10.0f);
        g.saveState();
        juce::Path clip; clip.addRoundedRectangle (b, 10.0f);
        g.reduceClipRegion (clip);
        const bool frozen = viz.frozen.load();
        // beat lines back from NOW
        const double secs = viz.windowSecs.load();
        const double beatSec = 60.0 / juce::jmax (40.0, bpm ? bpm() : 150.0);
        for (int k = 0; k * beatSec < secs; ++k)
        {
            const float x = w * axis ((float) (1.0 - k * beatSec / secs));
            g.setColour (juce::Colours::white.withAlpha (k % 4 == 0 ? 0.08f : 0.03f));
            g.drawVerticalLine ((int) x, 0, h);
        }
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawHorizontalLine ((int) mid, 0, w);
        // capture buffer waveform
        const int head = viz.waveHead.load (std::memory_order_acquire);
        juce::Path wave;
        const int n = Viz::kCols;
        for (int i = 0; i < n; ++i)
        {
            const float pk = juce::jmin (1.0f, viz.wave[(size_t) ((head + i) % n)].load (std::memory_order_relaxed));
            const float a = std::sqrt (pk) * h * 0.40f;
            const float x0 = axis ((float) i / (float) n) * w, x1 = axis ((float) (i + 1) / (float) n) * w;
            wave.addRectangle (x0, mid - a, juce::jmax (1.0f, x1 - x0 + 0.5f), juce::jmax (1.0f, 2.0f * a));
        }
        g.setColour ((frozen ? col::gold : col::amber).withAlpha (frozen ? 0.26f : 0.13f));
        g.fillPath (wave);
        // read point and NOW
        const float px = axis (viz.playX.load()) * w;
        g.setGradientFill (juce::ColourGradient (col::amber.withAlpha (0.0f), px - 26, 0, col::amber.withAlpha (0.18f), px, 0, false));
        g.fillRect (px - 26, 0.0f, 26.0f, h);
        g.setColour (col::amber.withAlpha (0.8f));
        g.drawVerticalLine ((int) px, 0, h);
        g.setColour (col::coral.withAlpha (0.8f));
        g.fillRect (w - 2.0f, 0.0f, 2.0f, h);
        g.drawImageAt (trail, 0, 0);
        g.restoreState();
        g.setFont (font (10.0f, true));
        g.setColour (col::dim);
        g.drawText ("GRAIN CLOUD", 10, 6, 120, 13, juce::Justification::centredLeft);
        g.drawText ("+24", 6, 20, 30, 12, juce::Justification::centredLeft);
        g.setColour (col::dim.withAlpha (0.7f));
        g.drawText ("6 s ago", 34, (int) h - 18, 60, 12, juce::Justification::centredLeft);
        g.drawText ("1 s", (int) (axis (1.0f - 1.0f / (float) secs) * w) - 15, 6, 30, 12, juce::Justification::centred);
        g.setColour (col::dim);
        g.drawText ("0", 6, (int) mid - 14, 30, 12, juce::Justification::centredLeft);
        g.drawText ("-24", 6, (int) h - 18, 30, 12, juce::Justification::centredLeft);
        g.setColour (col::coral);
        g.drawText ("NOW", (int) w - 40, 6, 34, 13, juce::Justification::centredRight);
        g.setColour (col::amber);
        g.drawText ("READ", juce::jlimit (30, (int) w - 80, (int) px - 40), (int) h - 18, 36, 13, juce::Justification::centredRight);
        g.setColour (col::fg.withAlpha (0.8f));
        g.drawText (juce::String (viz.grainCount.load()) + " grains", (int) w - 150, 6, 100, 13, juce::Justification::centredRight);
        if (frozen)
        {
            auto r = juce::Rectangle<float> (120, 6, 70, 15);
            g.setColour (col::gold); g.fillRoundedRectangle (r, 7.0f);
            g.setColour (col::bg0); g.drawText ("FROZEN", r, juce::Justification::centred);
        }
        g.setColour (col::amber.withAlpha (0.22f));
        g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.0f);
    }

private:
    Viz& viz;
    juce::Image trail;
};

// Spectrum: input (thin line) and output (filled, coral -> amber -> gold), plus the Thin gate line.
class SpectrumView : public juce::Component
{
public:
    explicit SpectrumView (Viz& v) : viz (v) { inS.fill (-120.0f); outS.fill (-120.0f); }

    void tick()
    {
        for (int b = 0; b < Viz::kBands; ++b)
        {
            const float i = viz.specIn[(size_t) b].load (std::memory_order_relaxed), o = viz.specOut[(size_t) b].load (std::memory_order_relaxed);
            inS[(size_t) b] = i > inS[(size_t) b] ? 0.5f * (inS[(size_t) b] + i) : juce::jmax (i, inS[(size_t) b] - 2.0f);
            outS[(size_t) b] = o > outS[(size_t) b] ? 0.5f * (outS[(size_t) b] + o) : juce::jmax (o, outS[(size_t) b] - 2.0f);
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const float w = b.getWidth(), h = b.getHeight();
        g.setColour (juce::Colour (0xff100c13));
        g.fillRoundedRectangle (b, 10.0f);
        const float top = 22.0f, bot = h - 16.0f;
        auto yOf = [&] (float db) { return juce::jmap (juce::jlimit (-96.0f, -6.0f, db), -96.0f, -6.0f, bot, top); };
        auto xOf = [&] (double f) { return (float) (w * std::log (f / 30.0) / std::log (20000.0 / 30.0)); };
        g.setFont (font (9.5f));
        for (double f : { 100.0, 1000.0, 10000.0 })
        {
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.drawVerticalLine ((int) xOf (f), top, bot);
            g.setColour (col::dim);
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) xOf (f) - 15, (int) bot + 2, 30, 12, juce::Justification::centred);
        }
        for (float db : { -72.0f, -48.0f, -24.0f })
        {
            g.setColour (juce::Colours::white.withAlpha (0.04f));
            g.drawHorizontalLine ((int) yOf (db), 0, w);
        }
        const int n = Viz::kBands;
        juce::Path outP, inP;
        outP.startNewSubPath (0, bot);
        for (int k = 0; k < n; ++k)
        {
            const float x = (float) (k + 0.5f) / (float) n * w;
            outP.lineTo (x, yOf (outS[(size_t) k]));
            if (k == 0) inP.startNewSubPath (x, yOf (inS[(size_t) k])); else inP.lineTo (x, yOf (inS[(size_t) k]));
        }
        outP.lineTo (w, bot);
        outP.closeSubPath();
        juce::ColourGradient grad (col::coral.withAlpha (0.75f), 0, 0, col::gold.withAlpha (0.75f), w, 0, false);
        grad.addColour (0.5, col::amber.withAlpha (0.75f));
        g.setGradientFill (grad);
        g.fillPath (outP);
        juce::ColourGradient grad2 (col::coral, 0, 0, col::gold, w, 0, false);
        grad2.addColour (0.5, col::amber);
        g.setGradientFill (grad2);
        juce::Path edge;
        for (int k = 0; k < n; ++k)
        {
            const float x = (float) (k + 0.5f) / (float) n * w;
            if (k == 0) edge.startNewSubPath (x, yOf (outS[(size_t) k])); else edge.lineTo (x, yOf (outS[(size_t) k]));
        }
        g.strokePath (edge, juce::PathStrokeType (1.4f));
        g.setColour (col::fg.withAlpha (0.45f));
        g.strokePath (inP, juce::PathStrokeType (1.0f));
        const float thin = viz.thinLine.load();
        if (thin > -150.0f)
        {
            const float y = yOf (thin);
            juce::Path dl; dl.startNewSubPath (0, y); dl.lineTo (w, y);
            juce::Path dashed;
            const float dashes[] { 5.0f, 4.0f };
            juce::PathStrokeType (1.0f).createDashedStroke (dashed, dl, dashes, 2);
            g.setColour (col::gold.withAlpha (0.7f));
            g.fillPath (dashed);
            g.setFont (font (9.5f, true));
            g.drawText ("THIN", (int) w - 40, (int) y - 13, 34, 12, juce::Justification::centredRight);
        }
        g.setFont (font (10.0f, true));
        g.setColour (col::dim);
        g.drawText ("SPECTRUM", 10, 6, 100, 13, juce::Justification::centredLeft);
        g.setColour (col::fg.withAlpha (0.6f));
        g.drawText ("IN", (int) w - 74, 6, 20, 13, juce::Justification::centredRight);
        g.setColour (col::amber);
        g.drawText ("OUT", (int) w - 46, 6, 36, 13, juce::Justification::centredRight);
        g.setColour (col::amber.withAlpha (0.22f));
        g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.0f);
    }

private:
    Viz& viz;
    std::array<float, Viz::kBands> inS {}, outS {};
};
} // namespace xp::ui
