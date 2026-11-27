#pragma once
#include "PluginProcessor.h"
#include "ui/Controls.h"
#include "ui/Views.h"

class XoxicoaPrismEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit XoxicoaPrismEditor (XoxicoaPrismProcessor&);
    ~XoxicoaPrismEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickViews() { grainView.tick(); specView.tick(); }
    static constexpr int kW = 900, kH = 560;

private:
    void timerCallback() override;
    void buildStaticLayer();
    juce::RangedAudioParameter& prm (const char* id) { return *proc.apvts.getParameter (id); }

    XoxicoaPrismProcessor& proc;
    juce::Image staticLayer;
    xp::ui::GrainView grainView;
    xp::ui::SpectrumView specView;
    xp::ui::Knob size, density, pos, spray, pitch, spread, scan, reverse, shape, width, feedback;
    xp::ui::Knob blur, shift, harm, formant, stretch, thin, morph, mix, output, wild;
    xp::ui::Selector grid, scale, style;
    xp::ui::Stack route;
    xp::ui::Latch freeze;
    xp::ui::Button genBtn { "GENERATE", true }, prevBtn { "<" }, nextBtn { ">" };
    juce::Rectangle<int> presetBox;
    struct Panel { juce::String title; juce::Rectangle<int> r; };
    std::vector<Panel> panels;
    juce::TooltipWindow tips { this, 600 };
};
