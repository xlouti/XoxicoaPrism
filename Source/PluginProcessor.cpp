#include "PluginProcessor.h"
#include "PluginEditor.h"

XoxicoaPrismProcessor::XoxicoaPrismProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", xp::createLayout())
{
    const auto& defs = xp::paramDefs();
    jassert ((int) defs.size() == xp::kNumParams);
    for (int i = 0; i < xp::kNumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (defs[(size_t) i].id);
    loadPreset (0);
    spec.prepare (48000.0);
    setLatencySamples (spec.latency());
}

bool XoxicoaPrismProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void XoxicoaPrismProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate;
    grain.prepare (sampleRate);
    spec.prepare (sampleRate);
    lat = spec.latency();
    setLatencySamples (lat);
    const int maxBlock = juce::jmax (512, samplesPerBlock);
    for (auto* b : { &inB, &dryB, &gB, &sB }) b->setSize (2, maxBlock, false, true, true);
    dryLine.setSize (2, juce::jmax (1, lat), false, true, true); dryLine.clear();
    aLine.setSize (2, juce::jmax (1, lat), false, true, true); aLine.clear();
    dryPos = aPos = 0;
    for (auto* s : { &morphSm, &mixSm, &outSm }) s->reset (sampleRate, 0.04);
    morphSm.setCurrentAndTargetValue (p (xp::morph));
    mixSm.setCurrentAndTargetValue (p (xp::mix));
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p (xp::output)));
    activeRoute = (int) p (xp::route);
    routeGain = 1.0f;
}

static inline void delayThrough (juce::AudioBuffer<float>& line, int& pos, float* const* io, int numCh, int n)
{
    const int L = line.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < numCh; ++c)
        {
            float* d = line.getWritePointer (c);
            const float o = d[pos];
            d[pos] = io[c][i];
            io[c][i] = o;
        }
        if (++pos >= L) pos = 0;
    }
}

void XoxicoaPrismProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();
    const int numCh = juce::jmin (2, buffer.getNumChannels(), getTotalNumInputChannels());
    const int n = buffer.getNumSamples();
    for (int c = numCh; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (numCh == 0 || n == 0) return;

    // tempo + song position
    double bpm = 150.0, beat0 = internalBeat;
    bool playing = false;
    if (! forceTempo)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (pos->getIsPlaying())
                    if (auto q = pos->getPpqPosition()) { beat0 = *q; playing = true; }
            }
    if (forceTempo) bpm = forcedBpm;
    bpm = juce::jlimit (40.0, 300.0, bpm);
    lastBpm = bpm;

    xp::GrainSettings gs;
    gs.sizeMs = p (xp::g_size); gs.density = p (xp::g_density); gs.posMs = p (xp::g_pos); gs.sprayMs = p (xp::g_spray);
    gs.pitch = p (xp::g_pitch); gs.spread = p (xp::g_spread); gs.scan = p (xp::g_scan); gs.reverse = p (xp::g_reverse);
    gs.shape = p (xp::g_shape); gs.width = p (xp::g_width); gs.feedback = p (xp::g_feedback); gs.grid = (int) p (xp::g_grid);
    gs.freeze = p (xp::g_freeze) > 0.5f; gs.scale = (int) p (xp::scale);
    xp::SpectralSettings ss;
    ss.blur = p (xp::s_blur); ss.shift = p (xp::s_shift); ss.harm = p (xp::s_harm); ss.formant = p (xp::s_formant);
    ss.stretch = p (xp::s_stretch); ss.thin = p (xp::s_thin); ss.scale = gs.scale;
    morphSm.setTargetValue (p (xp::morph));
    mixSm.setTargetValue (p (xp::mix));
    outSm.setTargetValue (juce::Decibels::decibelsToGain (p (xp::output)));
    const int wantRoute = (int) p (xp::route);
    const float fadeStep = 1.0f / (float) (0.012 * fs);

    for (int start = 0; start < n; start += inB.getNumSamples())
    {
        const int len = juce::jmin (inB.getNumSamples(), n - start);
        xp::Clock clk; clk.bpm = bpm; clk.fs = fs; clk.beat0 = beat0 + start * clk.beatsPerSample();
        float* io[2] {}; float* dry[2] {}; float* g[2] {}; float* s[2] {};
        for (int c = 0; c < numCh; ++c)
        {
            io[c] = buffer.getWritePointer (c, start);
            dry[c] = dryB.getWritePointer (c); g[c] = gB.getWritePointer (c); s[c] = sB.getWritePointer (c);
            dryB.copyFrom (c, 0, io[c], len);
        }
        delayThrough (dryLine, dryPos, dry, numCh, len);
        float* gR = numCh > 1 ? g[1] : nullptr;
        switch (activeRoute)
        {
            case 0:   // Parallel: grains on the (delayed) input, spectral on the input
                for (int c = 0; c < numCh; ++c) { gB.copyFrom (c, 0, dryB, c, 0, len); sB.copyFrom (c, 0, io[c], len); }
                grain.process (g[0], gR, len, gs, clk, &viz);
                spec.process (s, numCh, len, ss, &viz);
                break;
            case 2:   // Spectral -> Grain: the grains capture the spectral output
                for (int c = 0; c < numCh; ++c) sB.copyFrom (c, 0, io[c], len);
                spec.process (s, numCh, len, ss, &viz);
                for (int c = 0; c < numCh; ++c) gB.copyFrom (c, 0, sB, c, 0, len);
                grain.process (g[0], gR, len, gs, clk, &viz);
                break;
            default:  // Grain -> Spectral: the spectral tools process the grain cloud
                for (int c = 0; c < numCh; ++c) gB.copyFrom (c, 0, io[c], len);
                grain.process (g[0], gR, len, gs, clk, &viz);
                for (int c = 0; c < numCh; ++c) sB.copyFrom (c, 0, gB, c, 0, len);
                spec.process (s, numCh, len, ss, &viz);
                delayThrough (aLine, aPos, g, numCh, len);
                break;
        }
        for (int i = 0; i < len; ++i)
        {
            if (wantRoute != activeRoute)
            {
                routeGain -= fadeStep;
                if (routeGain <= 0.0f) { routeGain = 0.0f; activeRoute = wantRoute; }
            }
            else if (routeGain < 1.0f) routeGain = juce::jmin (1.0f, routeGain + fadeStep);
            const float m = morphSm.getNextValue(), mx = mixSm.getNextValue(), og = outSm.getNextValue();
            const float dg = std::cos (mx * 0.5f * xp::kPi), wg = std::sin (mx * 0.5f * xp::kPi) * routeGain;
            for (int c = 0; c < numCh; ++c)
            {
                const float wet = g[c][i] + (s[c][i] - g[c][i]) * m;
                float y = (dry[c][i] * dg + wet * wg) * og;
                const float a = std::abs (y);
                if (a > 0.95f) y = std::copysign (0.95f + 0.05f * std::tanh ((a - 0.95f) / 0.05f), y);   // safety ceiling at 0 dBFS
                if (! std::isfinite (y)) y = 0.0f;
                io[c][i] = y;
            }
        }
    }
    if (! playing) internalBeat = beat0 + n * bpm / (60.0 * fs);
    else internalBeat = beat0 + n * bpm / (60.0 * fs);
}

void XoxicoaPrismProcessor::generate (uint32_t seed)
{
    if (seed == 0) seed = (uint32_t) juce::Random::getSystemRandom().nextInt (999999) + 1u;
    const int style = (int) p (xp::gen_style);
    const float wild = p (xp::gen_wild);
    auto patch = xp::generatePatch (style, wild, seed);
    applyPatch (patch);
    presetIndex = -1;
    presetName = "Gen: " + xp::styleNames[style] + " " + juce::String ((int) (seed % 900u) + 100);
    if (onPresetChanged) onPresetChanged();
}

const juce::String XoxicoaPrismProcessor::getProgramName (int index)
{
    const auto& l = xp::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) l.size()) ? l[(size_t) index].name : juce::String();
}

void XoxicoaPrismProcessor::applyPatch (const xp::Patch& patch)
{
    for (auto& d : xp::paramDefs())
    {
        if (! d.affectsSound) continue;   // presets never change the GENERATE style / Wild
        if (auto* prm = apvts.getParameter (d.id))
        {
            auto it = patch.find (d.id);
            const float v = it != patch.end() ? it->second : d.def;
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            prm->endChangeGesture();
        }
    }
}

void XoxicoaPrismProcessor::loadPreset (int index)
{
    const auto& list = xp::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    presetIndex = index;
    presetName = list[(size_t) index].name;
    applyPatch (list[(size_t) index].values);
    if (onPresetChanged) onPresetChanged();
}

void XoxicoaPrismProcessor::stepPreset (int delta)
{
    const int n = (int) xp::factoryPresets().size();
    loadPreset (((juce::jmax (0, presetIndex) + delta) % n + n) % n);
}

void XoxicoaPrismProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", presetIndex, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void XoxicoaPrismProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            presetIndex = state.getProperty ("presetIndex", 0);
            presetName = state.getProperty ("presetName", "Init").toString();
            apvts.replaceState (state);
            if (onPresetChanged) onPresetChanged();
        }
}

juce::AudioProcessorEditor* XoxicoaPrismProcessor::createEditor() { return new XoxicoaPrismEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new XoxicoaPrismProcessor(); }
