#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

// Every parameter of Xoxicoa Prism: IDs, ranges, defaults and choice lists.
// The DSP, presets, GENERATE, UI and the knob test all read this one table.
namespace xp
{
inline const juce::StringArray gridNames  { "Free", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline const juce::StringArray scaleNames { "Free", "Chromatic", "Octaves", "Fifths", "Minor Triad", "Major Triad", "Minor Pent", "Minor" };
inline const juce::StringArray routeNames { "Parallel", "Grain > Spec", "Spec > Grain" };
inline const juce::StringArray styleNames { "Rage", "Pluggnb", "Shimmer", "Glitch", "Slow Pad", "Reverse", "Chaos" };

enum class Kind { Float, Choice, Bool };

struct ParamDef
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, def;
    float skewCentre = 0.0f;   // >0: this value sits mid-knob
    const char* unit = "";      // "%" shows 0..1 as percent
    const juce::StringArray* choices = nullptr;
    bool affectsSound = true;   // false for GENERATE settings
};

// id, display name, kind, min, max, default, skew centre, unit, choices, affects sound
#define XP_PARAMS(X) \
    X (g_size,     "Grain Size",    Float, 10, 600, 120, 120, "ms", nullptr, 1) \
    X (g_density,  "Density",       Float, 1, 60, 14, 12, "/s", nullptr, 1) \
    X (g_pos,      "Position",      Float, 0, 1000, 0, 150, "ms", nullptr, 1) \
    X (g_spray,    "Spray",         Float, 0, 500, 40, 60, "ms", nullptr, 1) \
    X (g_pitch,    "Grain Pitch",   Float, -24, 24, 0, 0, "st", nullptr, 1) \
    X (g_spread,   "Pitch Spread",  Float, 0, 24, 0, 0, "st", nullptr, 1) \
    X (g_scan,     "Scan Speed",    Float, -1, 1, 1, 0, "x", nullptr, 1) \
    X (g_reverse,  "Reverse",       Float, 0, 1, 0, 0, "%", nullptr, 1) \
    X (g_shape,    "Grain Shape",   Float, 0, 1, 0.5f, 0, "shape", nullptr, 1) \
    X (g_width,    "Width",         Float, 0, 1, 0.6f, 0, "%", nullptr, 1) \
    X (g_feedback, "Feedback",      Float, 0, 0.9f, 0, 0, "%", nullptr, 1) \
    X (g_grid,     "Grid",          Choice, 0, 6, 0, 0, "", &gridNames, 1) \
    X (g_freeze,   "Freeze",        Bool, 0, 1, 0, 0, "", nullptr, 1) \
    X (s_blur,     "Blur",          Float, 0, 1, 0, 0, "%", nullptr, 1) \
    X (s_shift,    "Spectral Shift",Float, -12, 12, 0, 0, "st", nullptr, 1) \
    X (s_harm,     "Harmony",       Float, 0, 1, 0.5f, 0, "%", nullptr, 1) \
    X (s_formant,  "Formant",       Float, -12, 12, 0, 0, "st", nullptr, 1) \
    X (s_stretch,  "Stretch",       Float, -1, 1, 0, 0, "%", nullptr, 1) \
    X (s_thin,     "Thin",          Float, 0, 1, 0, 0, "%", nullptr, 1) \
    X (scale,      "Scale",         Choice, 0, 7, 6, 0, "", &scaleNames, 1) \
    X (route,      "Route",         Choice, 0, 2, 1, 0, "", &routeNames, 1) \
    X (morph,      "Morph",         Float, 0, 1, 0.5f, 0, "morph", nullptr, 1) \
    X (mix,        "Mix",           Float, 0, 1, 0.5f, 0, "%", nullptr, 1) \
    X (output,     "Output",        Float, -24, 12, 0, 0, "dB", nullptr, 1) \
    X (gen_style,  "Gen Style",     Choice, 0, 6, 0, 0, "", &styleNames, 0) \
    X (gen_wild,   "Wild",          Float, 0, 1, 0.35f, 0, "%", nullptr, 0)

enum P : int
{
#define XP_ENUM(id, ...) id,
    XP_PARAMS (XP_ENUM)
#undef XP_ENUM
    kNumParams
};

inline const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<ParamDef> defs {
#define XP_DEF(id, name, kind, mn, mx, df, sk, unit, ch, snd) { #id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (sk), unit, ch, (snd) != 0 },
        XP_PARAMS (XP_DEF)
#undef XP_DEF
    };
    return defs;
}

inline const ParamDef* findDef (const juce::String& id)
{
    for (auto& d : paramDefs())
        if (id == d.id) return &d;
    return nullptr;
}

inline juce::NormalisableRange<float> rangeFor (const ParamDef& d)
{
    if (d.kind != Kind::Float) return { d.min, d.max, 1.0f };
    juce::NormalisableRange<float> r { d.min, d.max };
    if (d.skewCentre > 0.0f) r.setSkewForCentre (d.skewCentre);
    return r;
}

inline juce::String formatValue (const ParamDef& d, float v)
{
    const juce::String u (d.unit);
    if (u == "%") return juce::String (juce::roundToInt (v * 100.0f)) + "%";
    if (u == "ms") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s" : juce::String (v, v < 10.0f ? 1 : 0) + " ms";
    if (u == "/s") return juce::String (v, v < 10.0f ? 1 : 0) + " /s";
    if (u == "dB") return juce::String (v, 1) + " dB";
    if (u == "st") return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " st";
    if (u == "x")  return juce::String (v, 2) + "x";
    if (u == "shape") return v < 0.3f ? "Pluck " + juce::String (juce::roundToInt (v * 100)) : v > 0.7f ? "Swell " + juce::String (juce::roundToInt (v * 100)) : "Smooth " + juce::String (juce::roundToInt (v * 100));
    if (u == "morph") return juce::roundToInt (v * 100) == 0 ? juce::String ("Grain") : juce::roundToInt (v * 100) == 100 ? juce::String ("Spectral")
                             : juce::String (juce::roundToInt ((1 - v) * 100)) + "/" + juce::String (juce::roundToInt (v * 100));
    return juce::String (v, 2);
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& d : paramDefs())
    {
        const juce::ParameterID pid { d.id, 1 };
        if (d.kind == Kind::Choice)
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, *d.choices, (int) d.def));
        else if (d.kind == Kind::Bool)
            layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
        else
        {
            const ParamDef* dp = &d;
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, rangeFor (d), d.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([dp] (float v, int) { return formatValue (*dp, v); })));
        }
    }
    return layout;
}

using Patch = std::map<juce::String, float>;

inline Patch initPatch()
{
    Patch p;
    for (auto& d : paramDefs()) p[d.id] = d.def;
    return p;
}
} // namespace xp
