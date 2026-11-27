// Offline tests for Xoxicoa Prism. usage:
//   XoxicoaPrismAudit knobs <report>      every sound control must audibly change a melody (3 points per knob)
//   XoxicoaPrismAudit safety <report>     latency / null tests, all presets x 2 melodies x 3 sample rates, mono, CPU
//   XoxicoaPrismAudit generate <report>   GENERATE: 7 styles x 2 Wild settings x 25 rolls: finite, level-safe, not silent
//   XoxicoaPrismAudit demos <dir>         BEFORE / AFTER WAVs on melody loops
#include "PluginProcessor.h"
#include "AuditCommon.h"
#include "Signals.h"
#include <functional>

using KV = std::vector<std::pair<juce::String, float>>;

static juce::AudioBuffer<float> run (PROC_CLASS& proc, const juce::AudioBuffer<float>& in, double fs, int block,
                                     std::function<void (PROC_CLASS&, int)> hook = nullptr, double* cpu = nullptr)
{
    const int nCh = in.getNumChannels();
    proc.setPlayConfigDetails (nCh, nCh, fs, block);
    proc.prepareToPlay (fs, block);
    const int lat = proc.getLatencySamples(), total = in.getNumSamples();
    juce::AudioBuffer<float> out (nCh, total), blk (nCh, block);
    juce::MidiBuffer midi;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    for (int pos = 0; pos < total + lat; pos += block)
    {
        if (hook) hook (proc, pos);
        blk.clear();
        for (int c = 0; c < nCh; ++c)
            for (int i = 0; i < block; ++i) { const int s = pos + i; blk.setSample (c, i, s < total ? in.getSample (c, s) : 0.0f); }
        proc.processBlock (blk, midi);
        for (int c = 0; c < nCh; ++c)
            for (int i = 0; i < block; ++i) { const int s = pos + i - lat; if (s >= 0 && s < total) out.setSample (c, s, blk.getSample (c, i)); }
    }
    if (cpu) *cpu = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0;
    return out;
}

static void setP (PROC_CLASS& p, const juce::String& id, float v)
{
    if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static xp::Patch patchWith (const KV& kv, xp::Patch base = xp::initPatch())
{
    for (auto& e : kv) base[e.first] = e.second;
    return base;
}

struct Render
{
    xp::Patch patch;
    double bpm = 160.0, fs = audit::kFs;
    uint32_t seed = 1234;
    double freezeAt = -1.0;   // seconds: switch Freeze on at this time
    int block = 256;
};

static juce::AudioBuffer<float> render (const Render& r, const juce::AudioBuffer<float>& in, double* cpu = nullptr)
{
    PROC_CLASS proc;
    proc.forceTempo = true; proc.forcedBpm = r.bpm;
    proc.applyPatch (r.patch);
    proc.setGrainSeed (r.seed);
    const int fAt = r.freezeAt >= 0 ? (int) (r.freezeAt * r.fs) : -1;
    if (fAt >= 0) setP (proc, "g_freeze", 0);
    std::function<void (PROC_CLASS&, int)> hook;
    if (fAt >= 0) hook = [fAt] (PROC_CLASS& p, int pos) { if (pos >= fAt) setP (p, "g_freeze", 1); };
    return run (proc, in, r.fs, r.block, hook, cpu);
}

static juce::AudioBuffer<float> mel (int which, double fs = audit::kFs, int bars = 4)
{
    return which == 0 ? sig::rageMelody (fs, 160.0, bars) : sig::pluggnbMelody (fs, 150.0, bars);
}

// ---------------------------------------------------------------- knobs
static int knobs (const juce::File& rep)
{
    const KV grainCtx { { "morph", 0 }, { "mix", 1 } };
    const KV specCtx  { { "route", 0 }, { "morph", 1 }, { "mix", 1 } };
    struct T { const char* id; std::vector<float> vals; KV ctx; int mat; double freezeAt = -1; };
    auto plus = [] (KV a, const KV& b) { for (auto& e : b) a.push_back (e); return a; };
    std::vector<T> tests {
        { "g_size",     { 20, 120, 500 }, grainCtx, 0 },
        { "g_density",  { 2, 12, 50 }, grainCtx, 1 },
        { "g_pos",      { 0, 250, 900 }, grainCtx, 0 },
        { "g_spray",    { 0, 100, 450 }, grainCtx, 0 },
        { "g_pitch",    { -12, 0, 12 }, plus (grainCtx, { { "scale", 1 } }), 0 },
        { "g_spread",   { 0, 7, 24 }, plus (grainCtx, { { "scale", 1 } }), 1 },
        { "g_scan",     { -1, 0.3f, 1 }, grainCtx, 0 },
        { "g_reverse",  { 0, 0.5f, 1 }, plus (grainCtx, { { "g_size", 250 } }), 0 },
        { "g_shape",    { 0, 0.5f, 1 }, plus (grainCtx, { { "g_size", 200 }, { "g_density", 8 } }), 0 },
        { "g_width",    { 0, 0.5f, 1 }, grainCtx, 1 },
        { "g_feedback", { 0, 0.4f, 0.85f }, plus (grainCtx, { { "g_pitch", 12 }, { "scale", 2 }, { "g_size", 200 } }), 1 },
        { "g_grid",     { 0, 2, 4, 6 }, plus (grainCtx, { { "g_density", 7 }, { "g_size", 60 } }), 0 },
        { "g_freeze",   { 0, 1 }, plus (grainCtx, { { "g_scan", 0.25f } }), 0, 1.6 },
        { "s_blur",     { 0, 0.4f, 0.9f }, specCtx, 1 },
        { "s_shift",    { -12, 0, 7 }, plus (specCtx, { { "s_harm", 0.6f }, { "scale", 1 } }), 0 },
        { "s_harm",     { 0.05f, 0.5f, 1.0f }, plus (specCtx, { { "s_shift", 12 } }), 0 },
        { "s_formant",  { -9, 0, 9 }, specCtx, 0 },
        { "s_stretch",  { -0.8f, 0, 0.8f }, specCtx, 1 },
        { "s_thin",     { 0, 0.45f, 0.9f }, specCtx, 1 },
        { "scale",      { 0, 2, 6 }, plus (grainCtx, { { "g_spread", 12 }, { "g_density", 20 } }), 1 },
        { "route",      { 0, 1, 2 }, { { "morph", 0.5f }, { "mix", 1 }, { "s_shift", 12 }, { "s_harm", 1 }, { "g_pitch", 7 }, { "scale", 1 }, { "g_reverse", 0.5f } }, 0 },
        { "morph",      { 0, 0.5f, 1 }, { { "mix", 1 }, { "s_shift", 12 }, { "s_harm", 0.7f }, { "s_blur", 0.3f } }, 0 },
        { "mix",        { 0, 0.5f, 1 }, { { "g_pitch", 12 }, { "scale", 2 } }, 0 },
        { "output",     { -12, 0, 6 }, {}, 0 },
    };
    std::array<juce::AudioBuffer<float>, 2> mats { mel (0), mel (1) };
    // noise floor: same settings, different grain random seed
    float floorD = 0;
    for (int m = 0; m < 2; ++m)
    {
        Render a; a.patch = patchWith (grainCtx); a.bpm = m == 0 ? 160 : 150; a.seed = 1;
        Render b = a; b.seed = 99;
        floorD = std::max (floorD, audit::distance (audit::analyse (render (a, mats[(size_t) m])), audit::analyse (render (b, mats[(size_t) m]))).score());
    }
    const float need = 1.0f;
    juce::String out;
    out << "Xoxicoa Prism knob audibility test\n"
        << "Material: synthesized melody loops (no drums): 0 = rage saw lead 160 BPM, 1 = pluggnb bells 150 BPM, 4 bars, 48 kHz.\n"
        << "Each knob is rendered at 3 points (low / mid / high) with everything else fixed. Score = largest feature change in dB\n"
        << "(level, spectrum shape, envelope, 3-band, stereo, 1/3-octave band). Every render uses the same grain random seed, so the\n"
        << "grain pattern is identical and only the knob changes. A step passes at >= " << juce::String (need, 2) << " dB.\n"
        << "For scale: two renders of the SAME settings with a DIFFERENT random seed differ by " << juce::String (floorD, 2) << " dB on this score\n"
        << "(mostly the 20 ms envelope, because the grains land at different moments), so a step well above that is a big change.\n\n";
    int fails = 0, total = 0;
    for (auto& t : tests)
    {
        std::vector<audit::Features> f;
        for (float v : t.vals)
        {
            Render r; r.patch = patchWith (t.ctx); r.patch[t.id] = v; r.bpm = t.mat == 0 ? 160 : 150;
            if (t.freezeAt >= 0 && v > 0.5f) { r.patch["g_freeze"] = 0; r.freezeAt = t.freezeAt; }
            auto o = render (r, mats[(size_t) t.mat]);
            f.push_back (audit::analyse (t.freezeAt >= 0 ? audit::slice (o, t.freezeAt + 0.4) : o));
        }
        float minStep = 1e9f;
        juce::String steps;
        auto* def = xp::findDef (t.id);
        for (size_t i = 1; i < f.size(); ++i)
        {
            const auto d = audit::distance (f[i - 1], f[i]);
            minStep = std::min (minStep, d.score());
            steps << xp::formatValue (*def, t.vals[i - 1]) << " -> " << xp::formatValue (*def, t.vals[i]) << ": " << juce::String (d.score(), 2) << " dB   ";
        }
        if (def->kind == xp::Kind::Choice)
        {
            steps = {};
            for (size_t i = 1; i < f.size(); ++i)
            {
                const auto d = audit::distance (f[i - 1], f[i]);
                steps << def->choices->getReference ((int) t.vals[i - 1]) << " -> " << def->choices->getReference ((int) t.vals[i]) << ": " << juce::String (d.score(), 2) << " dB   ";
            }
        }
        const bool ok = minStep >= need;
        ++total; if (! ok) ++fails;
        out << juce::String (def->name).paddedRight (' ', 15) << (ok ? "  ok       " : "  FLAGGED  ") << steps << "\n";
        std::printf ("%-15s %s min %.2f\n", def->name, ok ? "ok" : "FLAGGED", minStep);
    }
    out << "\n" << total << " controls tested, " << (total - fails) << " passed, " << fails << " flagged.\n";
    rep.replaceWithText (out);
    std::printf ("%d controls tested, %d passed, %d flagged.\n", total, total - fails, fails);
    return fails == 0 ? 0 : 1;
}

// ---------------------------------------------------------------- safety
static int safety (const juce::File& rep)
{
    juce::String out;
    int fails = 0;
    out << "Xoxicoa Prism safety tests\n\n";
    {   // latency + nulls
        PROC_CLASS p; p.prepareToPlay (48000, 256);
        out << "Reported latency at 48 kHz: " << p.getLatencySamples() << " samples (" << juce::String (p.getLatencySamples() / 48.0, 1) << " ms), FFT " << p.spectralFftSize() << "\n";
        PROC_CLASS p2; p2.prepareToPlay (96000, 256);
        out << "Reported latency at 96 kHz: " << p2.getLatencySamples() << " samples (" << juce::String (p2.getLatencySamples() / 96.0, 1) << " ms), FFT " << p2.spectralFftSize() << "\n";
        auto in = mel (0);
        auto resid = [] (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int skip)
        {
            double e = 0, s = 0;
            for (int c = 0; c < 2; ++c)
                for (int i = skip; i < a.getNumSamples() - skip; ++i) { const double d = a.getSample (c, i) - b.getSample (c, i); e += d * d; s += (double) b.getSample (c, i) * b.getSample (c, i); }
            return 10.0 * std::log10 ((e + 1e-30) / (s + 1e-30));
        };
        Render r; r.patch = patchWith ({ { "mix", 0 } });
        const double n1 = resid (render (r, in), in, 0);
        r.patch = patchWith ({ { "mix", 1 }, { "morph", 1 }, { "route", 0 } });
        const double n2 = resid (render (r, in), in, 4096);
        const bool ok1 = n1 < -100.0, ok2 = n2 < -60.0;
        fails += ok1 ? 0 : 1; fails += ok2 ? 0 : 1;
        out << "Null, Mix 0 (dry path is latency-aligned): residual " << juce::String (n1, 1) << " dB  " << (ok1 ? "ok" : "FAIL") << "\n";
        out << "Null, spectral engine with every spectral knob neutral (STFT rebuilds the input): residual " << juce::String (n2, 1) << " dB  " << (ok2 ? "ok" : "FAIL") << "\n\n";
    }
    out << "Every preset on both melodies at 44.1 / 48 / 96 kHz (block 256; 48 kHz also block 61): finite, peak <= 0 dBFS, level vs input\n";
    const auto& presets = xp::factoryPresets();
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        std::array<juce::AudioBuffer<float>, 2> mats { mel (0, fs, 4), mel (1, fs, 4) };
        for (size_t k = 0; k < presets.size(); ++k)
            for (int m = 0; m < 2; ++m)
            {
                Render r; r.patch = presets[k].values; r.fs = fs; r.bpm = m == 0 ? 160 : 150;
                if (fs == 48000.0 && k % 3 == 0) r.block = 61;
                auto o = render (r, mats[(size_t) m]);
                const auto fi = audit::analyse (mats[(size_t) m]), fo = audit::analyse (o);
                const float dl = audit::loudestWindowDb (o) - audit::loudestWindowDb (mats[(size_t) m]);
                const bool ok = fo.finite && fo.peakDb <= 0.01f && dl > -12.0f && dl < 6.0f;
                if (! ok) ++fails;
                if (fs == 48000.0 || ! ok)
                    out << juce::String (fs / 1000.0, 1) << " kHz  " << presets[k].name.paddedRight (' ', 24) << (m == 0 ? " rage   " : " pluggnb") << "  peak "
                        << audit::fmt (fo.peakDb) << " dBFS  loudness " << audit::fmt (dl) << " dB  " << (ok ? "ok" : "FAIL") << "\n";
                juce::ignoreUnused (fi);
            }
    }
    {   // state save / restore
        PROC_CLASS a; a.applyPatch (xp::generatePatch (6, 1.0f, 77)); a.presetName = "Gen: Chaos 177";
        juce::MemoryBlock mb; a.getStateInformation (mb);
        PROC_CLASS b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        int bad = 0;
        for (auto& d : xp::paramDefs()) if (std::abs (a.apvts.getParameter (d.id)->getValue() - b.apvts.getParameter (d.id)->getValue()) > 1e-6f) ++bad;
        const bool ok = bad == 0 && b.presetName == a.presetName;
        fails += ok ? 0 : 1;
        out << "\nState save / restore (all " << xp::kNumParams << " parameters + preset name): " << (ok ? "ok" : "FAIL") << "\n";
    }
    {   // mono
        PROC_CLASS p; p.forceTempo = true;
        p.loadPreset (4);
        auto st = mel (1);
        juce::AudioBuffer<float> mono (1, st.getNumSamples());
        mono.copyFrom (0, 0, st, 0, 0, st.getNumSamples());
        auto o = run (p, mono, 48000, 256);
        bool fin = true; float pk = 0;
        for (int i = 0; i < o.getNumSamples(); ++i) { fin = fin && std::isfinite (o.getSample (0, i)); pk = std::max (pk, std::abs (o.getSample (0, i))); }
        const bool ok = fin && pk > 0.01f && pk <= 1.0f;
        fails += ok ? 0 : 1;
        out << "\nMono in/out (Shimmer Ladder): peak " << juce::String (juce::Decibels::gainToDecibels (pk), 2) << " dBFS  " << (ok ? "ok" : "FAIL") << "\n";
    }
    {   // CPU
        auto in = mel (1, 48000, 8);
        Render r; r.patch = patchWith ({ { "g_density", 60 }, { "g_size", 600 }, { "g_spread", 12 }, { "g_feedback", 0.5f }, { "s_blur", 0.6f }, { "s_shift", 7 },
                                         { "s_formant", 3 }, { "s_stretch", 0.3f }, { "s_thin", 0.3f }, { "route", 1 }, { "morph", 0.5f }, { "mix", 0.6f } });
        double cpu = 0;
        render (r, in, &cpu);
        const double secs = in.getNumSamples() / 48000.0;
        Render r2; r2.patch = xp::initPatch();
        double cpu2 = 0;
        render (r2, in, &cpu2);
        out << "CPU (this build box, one core): worst case (48 grains + every spectral tool) " << juce::String (100.0 * cpu / secs, 2) << " %, Init " << juce::String (100.0 * cpu2 / secs, 2) << " %\n";
    }
    out << "\n" << (fails == 0 ? "ALL PASSED" : juce::String (fails) + " FAILED") << "\n";
    rep.replaceWithText (out);
    std::printf ("%s", out.toRawUTF8());
    return fails == 0 ? 0 : 1;
}

// ---------------------------------------------------------------- generate
static int generate (const juce::File& rep)
{
    juce::String out;
    out << "Xoxicoa Prism GENERATE test: 7 styles x Wild 0.35 / 1.0 x 25 rolls on both melodies (2 bars)\n\n";
    std::array<juce::AudioBuffer<float>, 2> mats { mel (0, 48000, 2), mel (1, 48000, 2) };
    int fails = 0, total = 0;
    for (int st = 0; st < xp::styleNames.size(); ++st)
        for (float wild : { 0.35f, 1.0f })
        {
            int f = 0; float minL = 99, maxL = -99, maxPk = -99;
            for (int k = 0; k < 25; ++k)
            {
                Render r; r.patch = xp::generatePatch (st, wild, (uint32_t) (k * 7919 + st * 31 + 1));
                const int m = k % 2;
                r.bpm = m == 0 ? 160 : 150;
                auto o = render (r, mats[(size_t) m]);
                const auto fo = audit::analyse (o);
                const float dl = audit::loudestWindowDb (o) - audit::loudestWindowDb (mats[(size_t) m]);
                minL = std::min (minL, dl); maxL = std::max (maxL, dl); maxPk = std::max (maxPk, fo.peakDb);
                const bool ok = fo.finite && fo.peakDb <= 0.01f && dl > -12.0f && dl < 6.0f;
                if (! ok) ++f;
                ++total;
            }
            fails += f;
            out << xp::styleNames[st].paddedRight (' ', 10) << " wild " << juce::String (wild, 2) << ": loudness vs input " << audit::fmt (minL) << " .. " << audit::fmt (maxL)
                << " dB, max peak " << audit::fmt (maxPk) << " dBFS, " << (25 - f) << "/25 ok\n";
        }
    out << "\n" << total << " rolls, " << (total - fails) << " ok, " << fails << " flagged.\n";
    rep.replaceWithText (out);
    std::printf ("%s", out.toRawUTF8());
    return fails == 0 ? 0 : 1;
}

// ---------------------------------------------------------------- demos
static int demos (const juce::File& dir)
{
    dir.createDirectory();
    auto rage = sig::rageMelody (48000, 160.0, 8), plug = sig::pluggnbMelody (48000, 150.0, 8);
    audit::writeWav (dir.getChildFile ("rage_160bpm_BEFORE.wav"), rage);
    audit::writeWav (dir.getChildFile ("pluggnb_150bpm_BEFORE.wav"), plug);
    auto presetIdx = [] (const juce::String& n) { const auto& l = xp::factoryPresets(); for (size_t i = 0; i < l.size(); ++i) if (l[i].name == n) return (int) i; return 0; };
    struct D { const char* file; const char* preset; int mat; double freezeAt; int genStyle; uint32_t seed; };
    const D list[] {
        { "rage_160bpm_AFTER_rage_stutter_1-16", "Rage Stutter 1/16", 0, -1, -1, 0 },
        { "rage_160bpm_AFTER_octave_grain_lead", "Octave Grain Lead", 0, -1, -1, 0 },
        { "rage_160bpm_AFTER_glitch_spray_1-32", "Glitch Spray 1/32", 0, -1, -1, 0 },
        { "rage_160bpm_AFTER_formant_demon", "Formant Demon", 0, -1, -1, 0 },
        { "rage_160bpm_AFTER_generated_rage", nullptr, 0, -1, 0, 417 },
        { "pluggnb_150bpm_AFTER_dream_bells", "Pluggnb Dream Bells", 1, -1, -1, 0 },
        { "pluggnb_150bpm_AFTER_shimmer_ladder", "Shimmer Ladder", 1, -1, -1, 0 },
        { "pluggnb_150bpm_AFTER_slowed_half_speed", "Slowed Half Speed", 1, -1, -1, 0 },
        { "pluggnb_150bpm_AFTER_reverse_swell", "Reverse Swell Cloud", 1, -1, -1, 0 },
        { "pluggnb_150bpm_AFTER_glass_partials", "Glass Partials", 1, -1, -1, 0 },
        { "pluggnb_150bpm_AFTER_freeze_on_bar_3", "Hold Pad", 1, 3.2, -1, 0 },
        { "pluggnb_150bpm_AFTER_generated_pluggnb", nullptr, 1, -1, 1, 233 },
    };
    for (auto& d : list)
    {
        Render r;
        r.patch = d.preset != nullptr ? xp::factoryPresets()[(size_t) presetIdx (d.preset)].values : xp::generatePatch (d.genStyle, 0.35f, d.seed);
        r.bpm = d.mat == 0 ? 160 : 150;
        r.freezeAt = d.freezeAt;
        if (d.freezeAt >= 0) r.patch["g_freeze"] = 0;
        auto o = render (r, d.mat == 0 ? rage : plug);
        audit::writeWav (dir.getChildFile (juce::String (d.file) + ".wav"), o);
        std::printf ("wrote %s\n", d.file);
    }
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String mode = argc > 1 ? argv[1] : "knobs";
    const juce::File arg (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? juce::String (argv[2]) : mode + ".txt"));
    if (mode == "knobs") return knobs (arg);
    if (mode == "safety") return safety (arg);
    if (mode == "generate") return generate (arg);
    if (mode == "demos") return demos (arg);
    if (mode == "stftdbg")
    {
        xp::SpectralEngine e; e.prepare (48000);
        const int n = 48000;
        std::vector<float> x ((size_t) n), y;
        for (int i = 0; i < n; ++i) x[(size_t) i] = 0.5f * std::sin (0.01f * i) + 0.2f * std::sin (0.37f * i);
        y = x;
        float* io[1] { y.data() };
        xp::SpectralSettings ss;
        e.process (io, 1, n, ss, nullptr);
        double best = -1; int bl = 0;
        for (int L = 0; L < 4096; ++L) { double c = 0; for (int i = 8192; i < n - 4096; ++i) c += x[(size_t) i] * y[(size_t) (i + L)]; if (c > best) { best = c; bl = L; } }
        double ex = 0, ey = 0; for (int i = 8192; i < n - 4096; ++i) { ex += x[(size_t) i] * x[(size_t) i]; ey += y[(size_t) (i + bl)] * y[(size_t) (i + bl)]; }
        std::printf ("lag %d latency %d gain %.4f\n", bl, e.latency(), std::sqrt (ey / ex));
        // pitch accuracy: 440 Hz saw-ish tone through Shift / Formant / Grain Pitch
        auto peakHz = [] (const std::vector<float>& v)
        {
            juce::dsp::FFT f (15); std::vector<float> b (65536, 0.0f);
            for (int i = 0; i < 32768; ++i) b[(size_t) i] = v[(size_t) (8192 + i)] * (0.5f - 0.5f * std::cos (6.2831853f * i / 32768));
            f.performFrequencyOnlyForwardTransform (b.data());
            int bk = 1; for (int k = 20; k < 16384; ++k) if (b[(size_t) k] > b[(size_t) bk]) bk = k;
            return bk * 48000.0 / 32768.0;
        };
        for (auto cfg : { std::pair<float, float> { 7, 0 }, { 12, 0 }, { -12, 0 }, { 0, 6 }, { 0, -6 } })
        {
            xp::SpectralEngine e2; e2.prepare (48000);
            std::vector<float> z ((size_t) n);
            for (int i = 0; i < n; ++i) z[(size_t) i] = 0.4f * std::sin (6.2831853f * 440.0f * i / 48000.0f) + 0.15f * std::sin (6.2831853f * 880.0f * i / 48000.0f);
            float* io2[1] { z.data() };
            xp::SpectralSettings s2; s2.shift = cfg.first; s2.harm = 1.0f; s2.formant = cfg.second; s2.scale = 1;
            e2.process (io2, 1, n, s2, nullptr);
            std::printf ("shift %+.0f formant %+.0f -> loudest partial %.1f Hz (expected %.1f)\n", cfg.first, cfg.second, peakHz (z), 440.0 * std::pow (2.0, cfg.first / 12.0));
        }
        return 0;
    }
    std::printf ("unknown mode\n");
    return 2;
}
