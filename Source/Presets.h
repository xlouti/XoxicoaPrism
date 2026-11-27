#pragma once
#include "Params.h"

// Factory presets. Names describe the sound only; none is made by or endorsed by any artist.
namespace xp
{
struct Preset { juce::String name; Patch values; };

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = []
    {
        // grid: 0 Free 1 1/4 2 1/8 3 1/8T 4 1/16 5 1/16T 6 1/32 | scale: 0 Free 1 Chrom 2 Oct 3 Fifths 4 mTri 5 MTri 6 mPent 7 Minor
        // route: 0 Parallel 1 Grain>Spec 2 Spec>Grain
        using KV = std::vector<std::pair<const char*, float>>;   // owns its data (an initializer_list here would dangle)
        std::vector<std::pair<const char*, KV>> rows {
            { "Init", {} },
            { "Rage Stutter 1/16",    { { "g_grid", 4 }, { "g_density", 7 }, { "g_size", 70 }, { "g_spray", 0 }, { "g_shape", 0.15f }, { "g_width", 0.5f },
                                        { "s_thin", 0.35f }, { "morph", 0.35f }, { "mix", 0.6f } } },
            { "Octave Grain Lead",    { { "g_spread", 12 }, { "scale", 2 }, { "g_density", 22 }, { "g_size", 90 }, { "g_spray", 30 }, { "g_shape", 0.35f },
                                        { "g_width", 0.8f }, { "s_shift", 12 }, { "s_harm", 0.3f }, { "morph", 0.2f }, { "mix", 0.45f } } },
            { "Pluggnb Glitter Cloud",{ { "g_size", 180 }, { "g_density", 24 }, { "g_spray", 150 }, { "g_pitch", 12 }, { "g_spread", 12 }, { "g_reverse", 0.3f },
                                        { "g_shape", 0.55f }, { "g_width", 1 }, { "g_feedback", 0.25f }, { "s_blur", 0.3f }, { "morph", 0.4f }, { "mix", 0.4f } } },
            { "Shimmer Ladder",       { { "g_pitch", 12 }, { "scale", 2 }, { "g_feedback", 0.6f }, { "g_size", 260 }, { "g_density", 18 }, { "g_spray", 80 },
                                        { "g_shape", 0.6f }, { "g_width", 0.9f }, { "s_blur", 0.45f }, { "morph", 0.35f }, { "mix", 0.45f } } },
            { "Slowed Half Speed",    { { "g_scan", 0.5f }, { "g_size", 160 }, { "g_density", 20 }, { "g_spray", 20 }, { "g_shape", 0.55f }, { "g_width", 0.4f },
                                        { "morph", 0 }, { "mix", 0.8f } } },
            { "Reverse Swell Cloud",  { { "g_reverse", 1 }, { "g_shape", 0.9f }, { "g_size", 320 }, { "g_density", 12 }, { "g_spray", 60 }, { "g_feedback", 0.2f },
                                        { "g_width", 0.8f }, { "s_blur", 0.15f }, { "morph", 0.25f }, { "mix", 0.5f } } },
            { "Hold Pad",             { { "g_scan", 0.12f }, { "g_size", 420 }, { "g_density", 30 }, { "g_spray", 120 }, { "g_shape", 0.75f }, { "s_blur", 0.55f },
                                        { "g_width", 1 }, { "morph", 0.5f }, { "mix", 0.6f } } },
            { "Spectral Choir 5th",   { { "route", 0 }, { "morph", 1 }, { "scale", 3 }, { "s_shift", 7 }, { "s_harm", 0.5f }, { "s_blur", 0.15f }, { "mix", 0.7f } } },
            { "Formant Demon",        { { "route", 0 }, { "morph", 1 }, { "s_formant", -7 }, { "s_shift", -12 }, { "s_harm", 0.55f }, { "s_thin", 0.1f }, { "mix", 0.8f } } },
            { "Chipmunk Keys",        { { "route", 0 }, { "morph", 1 }, { "s_formant", 6 }, { "s_shift", 12 }, { "s_harm", 0.4f }, { "mix", 0.6f } } },
            { "Glass Partials",       { { "route", 0 }, { "morph", 1 }, { "s_thin", 0.65f }, { "s_stretch", 0.25f }, { "s_blur", 0.2f }, { "mix", 0.7f } } },
            { "Bell Stretch",         { { "s_stretch", 0.55f }, { "morph", 0.8f }, { "g_size", 140 }, { "g_density", 16 }, { "g_spray", 20 }, { "s_shift", 12 },
                                        { "s_harm", 0.3f }, { "mix", 0.55f } } },
            { "Blur Wash",            { { "s_blur", 0.8f }, { "morph", 0.85f }, { "g_size", 200 }, { "g_density", 16 }, { "g_spray", 100 }, { "g_width", 1 }, { "mix", 0.5f } } },
            { "Triplet Chord Stabs",  { { "g_grid", 3 }, { "g_density", 30 }, { "g_spread", 7 }, { "scale", 4 }, { "g_size", 110 }, { "g_shape", 0.25f },
                                        { "g_spray", 15 }, { "g_width", 0.9f }, { "morph", 0.2f }, { "mix", 0.55f } } },
            { "Glitch Spray 1/32",    { { "g_grid", 6 }, { "g_density", 12 }, { "g_size", 35 }, { "g_spray", 300 }, { "g_spread", 24 }, { "scale", 1 },
                                        { "g_reverse", 0.45f }, { "g_shape", 0.1f }, { "route", 2 }, { "s_thin", 0.5f }, { "morph", 0.3f }, { "mix", 0.6f } } },
            { "Backwards Scan",       { { "g_scan", -1 }, { "g_size", 150 }, { "g_density", 22 }, { "g_spray", 10 }, { "g_shape", 0.55f }, { "s_blur", 0.1f },
                                        { "morph", 0.2f }, { "mix", 0.75f } } },
            { "Spec > Grain Harmony", { { "route", 2 }, { "scale", 3 }, { "s_shift", 7 }, { "s_harm", 0.5f }, { "g_size", 130 }, { "g_density", 20 }, { "g_spread", 12 },
                                        { "morph", 0.3f }, { "mix", 0.5f } } },
            { "Pluggnb Dream Bells",  { { "g_size", 240 }, { "g_density", 20 }, { "g_spray", 90 }, { "g_pitch", 12 }, { "g_spread", 7 }, { "scale", 5 },
                                        { "g_reverse", 0.25f }, { "g_shape", 0.65f }, { "g_width", 1 }, { "g_feedback", 0.3f }, { "s_blur", 0.35f }, { "s_shift", 12 },
                                        { "s_harm", 0.25f }, { "s_formant", 2 }, { "morph", 0.45f }, { "mix", 0.45f } } },
        };
        std::vector<Preset> v;
        for (auto& r : rows)
        {
            Patch p = initPatch();
            for (auto& kv : r.second) p[kv.first] = kv.second;
            v.push_back ({ r.first, p });
        }
        return v;
    }();
    return list;
}
} // namespace xp
