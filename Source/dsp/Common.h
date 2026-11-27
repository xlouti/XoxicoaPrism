#pragma once
#include <juce_core/juce_core.h>
#include <cmath>
#include <cstdint>
#include <atomic>
#include <array>

namespace xp
{
constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    explicit Rng (uint32_t seed = 0x9E3779B9u) : s (seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }   // 0..1
    float bi() { return uni() * 2.0f - 1.0f; }                              // -1..1
};

// Host tempo / position for one block. beat = quarter notes since song start.
struct Clock
{
    double beat0 = 0.0;      // beat at the first sample of the block
    double bpm = 150.0;
    double fs = 48000.0;
    double beatsPerSample() const { return bpm / (60.0 * fs); }
    double samplesPerBeat() const { return 60.0 * fs / bpm; }
};

// Interval sets relative to the incoming note (0 = unchanged). Index matches scaleNames.
inline float quantizeSemis (float s, int scale)
{
    if (scale <= 0) return s;                       // Free: continuous
    if (scale == 1) return std::round (s);          // Chromatic
    static const std::array<std::vector<int>, 8> sets { {
        {}, {}, { 0 }, { 0, 7 }, { 0, 3, 7 }, { 0, 4, 7 }, { 0, 3, 5, 7, 10 }, { 0, 2, 3, 5, 7, 8, 10 } } };
    const auto& set = sets[(size_t) juce::jlimit (0, 7, scale)];
    const float oct = std::floor (s / 12.0f);
    const float rem = s - oct * 12.0f;
    float best = 0.0f, bestD = 1e9f;
    for (int v : set)
    {
        const float d = std::abs (rem - (float) v);
        if (d < bestD) { bestD = d; best = (float) v; }
    }
    if (std::abs (rem - 12.0f) < bestD) best = 12.0f;
    return oct * 12.0f + best;
}

inline double gridBeats (int grid)   // Free, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32
{
    switch (grid)
    {
        case 1: return 1.0;
        case 2: return 0.5;
        case 3: return 1.0 / 3.0;
        case 4: return 0.25;
        case 5: return 1.0 / 6.0;
        case 6: return 0.125;
        default: return 0.0;
    }
}

// Lock-free (best effort) snapshot of the visuals for the editor.
struct Viz
{
    static constexpr int kGrains = 48, kCols = 360, kBands = 160;
    struct G { std::atomic<float> x { -1 }, pitch { 0 }, env { 0 }, pan { 0 }, size { 0 }; std::atomic<int> rev { 0 }; };
    std::array<G, kGrains> grains;
    std::array<std::atomic<float>, kCols> wave {};      // ring of column peaks
    std::atomic<int> waveHead { 0 };
    std::atomic<float> windowSecs { 4.0f };              // seconds across the grain view
    std::atomic<float> playX { 1.0f }, playWidth { 0.0f };   // where the grains read from (0..1 across the view)
    std::atomic<bool> frozen { false };
    std::array<std::atomic<float>, kBands> specIn {}, specOut {};
    std::atomic<float> thinLine { -200.0f };
    std::atomic<int> grainCount { 0 };
};
} // namespace xp
