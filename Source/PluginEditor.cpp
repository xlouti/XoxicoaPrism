#include "PluginEditor.h"

using namespace xp::ui;

XoxicoaPrismEditor::XoxicoaPrismEditor (XoxicoaPrismProcessor& p)
    : AudioProcessorEditor (&p), proc (p), grainView (p.viz), specView (p.viz),
      size (prm ("g_size"), "Size"), density (prm ("g_density"), "Density"), pos (prm ("g_pos"), "Position"), spray (prm ("g_spray"), "Spray"),
      pitch (prm ("g_pitch"), "Pitch"), spread (prm ("g_spread"), "Spread"), scan (prm ("g_scan"), "Scan"),
      reverse (prm ("g_reverse"), "Reverse"), shape (prm ("g_shape"), "Shape"), width (prm ("g_width"), "Width"), feedback (prm ("g_feedback"), "Feedback"),
      blur (prm ("s_blur"), "Blur"), shift (prm ("s_shift"), "Shift"), harm (prm ("s_harm"), "Harmony"),
      formant (prm ("s_formant"), "Formant"), stretch (prm ("s_stretch"), "Stretch"), thin (prm ("s_thin"), "Thin"),
      morph (prm ("morph"), "Morph"), mix (prm ("mix"), "Mix"), output (prm ("output"), "Output"), wild (prm ("gen_wild"), "Wild"),
      grid (prm ("g_grid"), "Grid"), scale (prm ("scale"), "Scale"), style (prm ("gen_style"), "Style"),
      route (prm ("route"), "Route"), freeze (prm ("g_freeze"), "FREEZE")
{
    setOpaque (true);
    grainView.bpm = [this] { return proc.hostBpm(); };
    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &grainView, &specView, &size, &density, &pos, &spray, &pitch, &spread, &scan, &reverse, &shape, &width, &feedback,
             &blur, &shift, &harm, &formant, &stretch, &thin, &morph, &mix, &output, &wild, &grid, &scale, &style, &route, &freeze,
             &genBtn, &prevBtn, &nextBtn })
        addAndMakeVisible (c);

    size.setTooltip ("Grain length. Short = buzzy, glitchy grains. Long = smooth, smeared copies of the melody");
    density.setTooltip ("Grid Free: grains per second (thin sprinkle to thick cloud). Grid on: grains fired on every grid hit (1 to 8, a chord stab)");
    pos.setTooltip ("How far back in the capture buffer the grains read (0 = right now). The READ line in the cloud");
    spray.setTooltip ("Random extra distance back for each grain, so grains come from different moments of the melody");
    pitch.setTooltip ("Pitch of every grain, locked to the Scale (try +12 or -12)");
    spread.setTooltip ("Random pitch per grain, up and down by this much, snapped to the Scale's notes. Turns one note into a chord cloud");
    scan.setTooltip ("Speed the read point moves through each bar: 1 = live, 0.5 = half-speed slow motion (pitch stays), 0 = hold, -1 = melody backwards. Re-syncs on every bar");
    reverse.setTooltip ("Chance that a grain plays backwards");
    shape.setTooltip ("Grain envelope: left = plucky, clicky grains; middle = smooth; right = reversed-swell grains");
    width.setTooltip ("Random stereo position per grain");
    feedback.setTooltip ("Feeds the grain cloud back into the buffer. With Pitch +12 it climbs into shimmer ladders");
    grid.setTooltip ("Free = grains at a steady rate. 1/4 to 1/32 = grains fire locked to FL's tempo (rhythmic stutters and stabs)");
    scale.setTooltip ("Which intervals Pitch, Spread and Shift snap to (relative to the incoming notes). Free = unsnapped / detuned");
    freeze.setTooltip ("Stops recording and loops the last bar in the buffer. Grains keep playing the held moment; Scan moves through it");
    blur.setTooltip ("Smears the spectrum over time (30 ms to 4 s) into a washed, reverb-like haze");
    shift.setTooltip ("Spectral pitch shift of the harmonics, -12 to +12, snapped to the Scale. Keeps the original formants");
    harm.setTooltip ("Balance of the original and the shifted layer (0 = original only, 50 = both = harmony, 100 = shifted only)");
    formant.setTooltip ("Moves the vowel / body of the sound without changing the notes (down = huge / dark, up = small / chipmunk)");
    stretch.setTooltip ("Pulls the harmonics apart (bell, metallic) or squeezes them together (hollow, tight)");
    thin.setTooltip ("Keeps only the strongest partials and drops the rest: glassy, sparse, whistle-like (the dashed THIN line)");
    morph.setTooltip ("Wet sound from the grain engine (left) to the spectral engine (right)");
    mix.setTooltip ("Dry / wet");
    output.setTooltip ("Output level");
    route.setTooltip ("Parallel = grains and spectral both on the input. Grain > Spec = spectral tools process the grain cloud. Spec > Grain = grains capture the spectral sound");
    style.setTooltip ("GENERATE style");
    wild.setTooltip ("How far GENERATE strays from the style (0 = safe, 100 = wild)");
    genBtn.setTooltip ("Rolls a new musical setting in the chosen style");
    genBtn.onClick = [this] { proc.generate(); genBtn.flash = 1.0f; };
    prevBtn.onClick = [this] { proc.stepPreset (-1); };
    nextBtn.onClick = [this] { proc.stepPreset (1); };
    proc.onPresetChanged = [this] { juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<XoxicoaPrismEditor> (this)] { if (sp) sp->repaint (sp->presetBox.expanded (4)); }); };
    setSize (kW, kH);
    startTimerHz (30);
}

XoxicoaPrismEditor::~XoxicoaPrismEditor()
{
    proc.onPresetChanged = nullptr;
}

void XoxicoaPrismEditor::resized()
{
    // header
    style.setBounds (292, 12, 118, 40);
    genBtn.setBounds (418, 14, 136, 36);
    wild.setBounds (558, 6, 52, 52);
    prevBtn.setBounds (626, 19, 26, 26);
    presetBox = { 658, 19, 192, 26 };
    nextBtn.setBounds (856, 19, 26, 26);
    // visuals
    grainView.setBounds (14, 64, 534, 222);
    specView.setBounds (556, 64, 330, 222);
    // panels
    panels.clear();
    panels.push_back ({ "GRAIN ENGINE", { 14, 294, 490, 256 } });
    panels.push_back ({ "SPECTRAL", { 512, 294, 210, 256 } });
    panels.push_back ({ "MIX", { 730, 294, 156, 256 } });
    const int r1 = 328, r2 = 440, kh = 94, kw = 66;
    int x = 28;
    for (auto* k : { &size, &density, &pos, &spray, &pitch, &spread, &scan }) { k->setBounds (x, r1, kw, kh); x += kw; }
    x = 28;
    for (auto* k : { &reverse, &shape, &width, &feedback }) { k->setBounds (x, r2, kw, kh); x += kw; }
    grid.setBounds (300, r2 + 2, 100, 42);
    scale.setBounds (300, r2 + 52, 100, 42);
    freeze.setBounds (408, r2 + 8, 84, 80);
    x = 515;
    for (auto* k : { &blur, &shift, &harm }) { k->setBounds (x, r1, 68, kh); x += 68; }
    x = 515;
    for (auto* k : { &formant, &stretch, &thin }) { k->setBounds (x, r2, 68, kh); x += 68; }
    morph.setBounds (738, r1, 70, kh);
    mix.setBounds (808, r1, 70, kh);
    route.setBounds (736, r2 + 2, 84, kh);
    output.setBounds (820, r2, 64, kh);
    buildStaticLayer();
}

void XoxicoaPrismEditor::buildStaticLayer()
{
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;
    staticLayer = juce::Image (juce::Image::RGB, w, h, false);
    juce::Graphics g (staticLayer);
    g.setGradientFill (juce::ColourGradient (col::bg1, 0, 0, col::bg0, 0, (float) h, false));
    g.fillAll();
    // warm glow behind the header and a few faint refracted rays
    g.setGradientFill (juce::ColourGradient (col::amber.withAlpha (0.10f), 150, 30, col::amber.withAlpha (0.0f), 520, 260, true));
    g.fillRect (0, 0, w, h);
    for (int i = 0; i < 3; ++i)
    {
        const juce::Colour c = i == 0 ? col::coral : i == 1 ? col::amber : col::gold;
        juce::Path ray;
        ray.startNewSubPath (226.0f, 32.0f);
        ray.lineTo ((float) w, 40.0f + 90.0f * (float) i);
        ray.lineTo ((float) w, 52.0f + 90.0f * (float) i);
        ray.closeSubPath();
        g.setColour (c.withAlpha (0.035f));
        g.fillPath (ray);
    }
    for (auto& pn : panels) drawPanel (g, pn.r.toFloat(), pn.title);
    // title + prism mark
    g.setFont (font (23.0f, true));
    g.setColour (col::fg);
    g.drawText ("XOXICOA", 22, 11, 120, 28, juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient (col::coral, 136, 0, col::gold, 220, 0, false));
    g.drawText ("PRISM", 134, 11, 90, 28, juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (font (10.5f));
    g.drawText ("granular + spectral", 23, 37, 200, 14, juce::Justification::centredLeft);
    {
        juce::Path tri;
        tri.addTriangle (238.0f, 14.0f, 226.0f, 44.0f, 250.0f, 44.0f);
        g.setColour (col::fg.withAlpha (0.85f));
        g.strokePath (tri, juce::PathStrokeType (1.6f));
        g.setColour (col::fg.withAlpha (0.6f));
        g.drawLine (212.0f, 34.0f, 233.0f, 30.0f, 1.4f);
        const juce::Colour rc[] { col::coral, col::amber, col::gold };
        for (int i = 0; i < 3; ++i) { g.setColour (rc[i]); g.drawLine (244.0f, 31.0f + 2.0f * (float) i, 270.0f, 26.0f + 7.0f * (float) i, 1.6f); }
    }
    g.setColour (col::dim);
    g.setFont (font (9.5f, true));
    g.drawText ("PRESET", presetBox.getX(), 6, presetBox.getWidth(), 12, juce::Justification::centred);
}

void XoxicoaPrismEditor::paint (juce::Graphics& g)
{
    if (staticLayer.isValid()) g.drawImageAt (staticLayer, 0, 0);
    else g.fillAll (col::bg0);
    auto pb = presetBox.toFloat();
    g.setColour (col::panelHi);
    g.fillRoundedRectangle (pb, 13.0f);
    g.setColour (col::amber.withAlpha (0.45f));
    g.drawRoundedRectangle (pb, 13.0f, 1.0f);
    g.setColour (col::fg);
    g.setFont (font (12.5f, true));
    g.drawText (proc.presetName, presetBox.reduced (10, 0), juce::Justification::centred, true);
}

void XoxicoaPrismEditor::timerCallback()
{
    tickViews();
    if (genBtn.flash > 0.0f) { genBtn.flash = juce::jmax (0.0f, genBtn.flash - 0.08f); genBtn.repaint(); }
}
