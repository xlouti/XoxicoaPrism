#pragma once
#include "Params.h"
#include "dsp/Common.h"

// GENERATE: rolls a random but musical setting for the chosen style. Wild (0..1) widens every range toward the
// whole knob and lets it change the grid, scale and routing too.
namespace xp
{
inline Patch generatePatch (int style, float wild, uint32_t seed)
{
    Rng r (seed * 2654435761u + 12345u);
    const auto R = [&r] (float lo, float hi) { return lo + (hi - lo) * r.uni(); };
    const auto pick = [&r] (std::initializer_list<float> l) { return *(l.begin() + (int) (r.uni() * (float) l.size() * 0.9999f)); };
    const auto chance = [&r] (float p) { return r.uni() < p; };
    Patch p = initPatch();
    auto set = [&p] (const char* id, float v) { p[id] = v; };

    switch (style)
    {
        case 0: // Rage: grid-locked stutters and octave stabs, gated partials
            set ("g_grid", pick ({ 4, 4, 5, 3, 6 })); set ("g_density", R (6, 24)); set ("g_size", R (40, 120)); set ("g_spray", R (0, 40));
            set ("g_pitch", pick ({ 0, 0, 12, -12, 7 })); set ("g_spread", pick ({ 0, 0, 12, 7 })); set ("scale", pick ({ 2, 3, 6 }));
            set ("g_reverse", R (0, 0.3f)); set ("g_shape", R (0.08f, 0.4f)); set ("g_width", R (0.4f, 0.9f)); set ("g_feedback", R (0, 0.25f));
            set ("g_scan", pick ({ 1, 1, 1, 0.5f })); set ("s_thin", R (0.15f, 0.55f)); set ("s_shift", pick ({ 0, 12, -12, 7 })); set ("s_harm", R (0.2f, 0.5f));
            set ("s_blur", R (0, 0.15f)); set ("s_formant", R (-4, 4)); set ("s_stretch", R (-0.2f, 0.3f));
            set ("route", 1); set ("morph", R (0.25f, 0.6f)); set ("mix", R (0.45f, 0.7f));
            break;
        case 1: // Pluggnb: soft clouds, octave / triad sparkle, light blur
            set ("g_grid", 0); set ("g_density", R (10, 26)); set ("g_size", R (120, 300)); set ("g_spray", R (30, 150));
            set ("g_pitch", pick ({ 0, 12, 12 })); set ("g_spread", pick ({ 0, 7, 12 })); set ("scale", pick ({ 4, 5, 6, 2 }));
            set ("g_reverse", R (0.1f, 0.4f)); set ("g_shape", R (0.45f, 0.7f)); set ("g_width", R (0.6f, 1)); set ("g_feedback", R (0.1f, 0.4f));
            set ("s_blur", R (0.15f, 0.5f)); set ("s_shift", pick ({ 0, 12, 7, -12 })); set ("s_harm", R (0.2f, 0.45f)); set ("s_formant", R (-2, 3));
            set ("s_thin", R (0, 0.2f)); set ("route", pick ({ 1, 1, 0 })); set ("morph", R (0.25f, 0.6f)); set ("mix", R (0.35f, 0.55f));
            break;
        case 2: // Shimmer: rising octave ladders through feedback
            set ("g_grid", 0); set ("g_pitch", 12); set ("scale", pick ({ 2, 3 })); set ("g_feedback", R (0.4f, 0.7f)); set ("g_size", R (150, 350));
            set ("g_density", R (14, 30)); set ("g_spray", R (40, 160)); set ("g_shape", R (0.5f, 0.8f)); set ("g_width", R (0.8f, 1));
            set ("s_blur", R (0.35f, 0.7f)); set ("s_shift", 12); set ("s_harm", R (0.3f, 0.6f)); set ("route", 1); set ("morph", R (0.25f, 0.5f));
            set ("mix", R (0.4f, 0.6f));
            break;
        case 3: // Glitch: tiny sprayed grains on fast grids, scrambled pitch, gated spectrum
            set ("g_grid", pick ({ 6, 5, 4 })); set ("g_density", R (8, 40)); set ("g_size", R (10, 60)); set ("g_spray", R (50, 300));
            set ("g_spread", R (5, 24)); set ("scale", pick ({ 1, 7, 6 })); set ("g_reverse", R (0.3f, 0.6f)); set ("g_shape", R (0, 0.25f));
            set ("g_scan", R (-1, 1)); set ("g_width", R (0.6f, 1)); set ("s_thin", R (0.35f, 0.8f)); set ("s_stretch", R (-0.6f, 0.6f));
            set ("route", 2); set ("morph", R (0.2f, 0.5f)); set ("mix", R (0.5f, 0.75f));
            break;
        case 4: // Slow Pad: slow-motion scan, long soft grains, heavy blur
            set ("g_grid", 0); set ("g_scan", R (0.08f, 0.35f)); set ("g_size", R (250, 600)); set ("g_density", R (18, 40)); set ("g_spray", R (60, 250));
            set ("g_shape", R (0.6f, 0.9f)); set ("g_width", R (0.8f, 1)); set ("s_blur", R (0.5f, 0.85f)); set ("s_shift", pick ({ 0, 7, 12, -12 }));
            set ("s_harm", R (0.3f, 0.5f)); set ("route", 1); set ("morph", R (0.35f, 0.7f)); set ("mix", R (0.5f, 0.7f));
            break;
        case 5: // Reverse: backwards swells and backwards scans
            set ("g_grid", pick ({ 0, 0, 2 })); set ("g_reverse", R (0.7f, 1)); set ("g_size", R (150, 400)); set ("g_density", R (8, 20));
            set ("g_scan", pick ({ 1, -1, -0.5f })); set ("g_shape", R (0.75f, 1)); set ("g_feedback", R (0.1f, 0.35f)); set ("g_pitch", pick ({ 0, 0, -12, 12 }));
            set ("g_spray", R (20, 120)); set ("g_width", R (0.5f, 1)); set ("s_blur", R (0.1f, 0.3f)); set ("route", 1); set ("morph", R (0.1f, 0.4f));
            set ("mix", R (0.45f, 0.65f));
            break;
        default: // Chaos: anything goes (still level-safe)
            set ("g_grid", (float) (int) R (0, 6.99f)); set ("g_density", R (2, 60)); set ("g_size", R (10, 600)); set ("g_spray", R (0, 500));
            set ("g_pitch", R (-24, 24)); set ("g_spread", R (0, 24)); set ("scale", (float) (int) R (0, 7.99f)); set ("g_scan", R (-1, 1));
            set ("g_reverse", R (0, 1)); set ("g_shape", R (0, 1)); set ("g_width", R (0, 1)); set ("g_feedback", R (0, 0.7f));
            set ("s_blur", R (0, 1)); set ("s_shift", R (-12, 12)); set ("s_harm", R (0, 1)); set ("s_formant", R (-12, 12)); set ("s_stretch", R (-1, 1));
            set ("s_thin", R (0, 0.85f)); set ("route", (float) (int) R (0, 2.99f)); set ("morph", R (0, 1)); set ("mix", R (0.4f, 0.8f));
            break;
    }

    // Wild: pull each sound knob toward a random spot in a usable range
    struct WR { const char* id; float lo, hi; };
    static const WR wr[] { { "g_size", 15, 500 }, { "g_density", 3, 50 }, { "g_pos", 0, 600 }, { "g_spray", 0, 400 }, { "g_pitch", -24, 24 },
                           { "g_spread", 0, 24 }, { "g_scan", -1, 1 }, { "g_reverse", 0, 1 }, { "g_shape", 0, 1 }, { "g_width", 0, 1 },
                           { "g_feedback", 0, 0.7f }, { "s_blur", 0, 0.9f }, { "s_shift", -12, 12 }, { "s_harm", 0, 1 }, { "s_formant", -10, 10 },
                           { "s_stretch", -0.8f, 0.8f }, { "s_thin", 0, 0.8f }, { "morph", 0, 1 } };
    const float w = juce::jlimit (0.0f, 1.0f, wild) * 0.65f;
    for (auto& x : wr)
        if (chance (0.35f + 0.65f * wild))
            p[x.id] = p[x.id] + (R (x.lo, x.hi) - p[x.id]) * w * r.uni() * 1.5f;
    if (chance (wild * 0.4f)) p["g_grid"] = (float) (int) R (0, 6.99f);
    if (chance (wild * 0.4f)) p["scale"] = (float) (int) R (2, 7.99f);
    if (chance (wild * 0.3f)) p["route"] = (float) (int) R (0, 2.99f);

    // keep it musical: pitches on the scale, everything in range, level-safe feedback
    const int sc = (int) p["scale"];
    p["g_pitch"] = quantizeSemis (p["g_pitch"], sc == 0 ? 1 : sc);
    p["s_shift"] = quantizeSemis (p["s_shift"], sc == 0 ? 1 : sc);
    for (auto& d : paramDefs())
        if (d.affectsSound) p[d.id] = juce::jlimit (d.min, d.max, p[d.id]);
    p["g_feedback"] = juce::jmin (p["g_feedback"], p["g_pitch"] < -0.5f ? 0.5f : 0.75f);
    p["g_freeze"] = 0; p["output"] = 0;
    p["gen_style"] = (float) style; p["gen_wild"] = wild;
    return p;
}
} // namespace xp
