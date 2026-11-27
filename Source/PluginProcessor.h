#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "Presets.h"
#include "Generate.h"
#include "dsp/GrainEngine.h"
#include "dsp/SpectralEngine.h"

class XoxicoaPrismProcessor : public juce::AudioProcessor
{
public:
    XoxicoaPrismProcessor();
    ~XoxicoaPrismProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return (int) xp::factoryPresets().size(); }
    int getCurrentProgram() override { return juce::jmax (0, presetIndex); }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPatch (const xp::Patch& patch);
    void loadPreset (int index);
    void stepPreset (int delta);
    void generate (uint32_t seed = 0);     // uses the Gen Style and Wild parameters

    juce::AudioProcessorValueTreeState apvts;
    xp::Viz viz;
    int presetIndex = 0;
    juce::String presetName { "Init" };
    std::function<void()> onPresetChanged;
    double hostBpm() const { return lastBpm.load(); }

    // test hooks
    bool forceTempo = false; double forcedBpm = 150.0;
    void setGrainSeed (uint32_t s) { grain.setSeed (s); }
    int spectralFftSize() const { return spec.fftSize(); }

private:
    float p (int i) const { return raw[(size_t) i]->load(); }

    std::array<std::atomic<float>*, xp::kNumParams> raw {};
    xp::GrainEngine grain;
    xp::SpectralEngine spec;
    juce::AudioBuffer<float> inB, dryB, gB, sB;
    juce::AudioBuffer<float> dryLine, aLine;     // latency-compensation delays
    int dryPos = 0, aPos = 0, lat = 0;
    juce::SmoothedValue<float> morphSm, mixSm, outSm;
    int activeRoute = 1;
    float routeGain = 1.0f;
    double fs = 48000.0, internalBeat = 0.0;
    std::atomic<double> lastBpm { 150.0 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XoxicoaPrismProcessor)
};
