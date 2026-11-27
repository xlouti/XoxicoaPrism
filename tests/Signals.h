#pragma once
// Synthesized melody loops for tests and demos (no drums, so the effect on the melody is easy to hear).
//   rageMelody:    detuned stereo saw lead, B minor, 160 BPM
//   pluggnbMelody: soft FM bell chords + bell melody, 150 BPM
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <random>

namespace sig
{
constexpr double kPi = 3.14159265358979323846;
inline double mtof (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

inline void addSawLead (juce::AudioBuffer<float>& b, double fs, double t0, double len, int note, float vel)
{
    const int s0 = (int) (t0 * fs), n = (int) (len * fs);
    const double det[6] = { -0.13, -0.05, 0.02, 0.07, 0.11, -0.09 };
    double ph[6] = { 0.1, 0.4, 0.7, 0.2, 0.9, 0.55 };
    float lp[2] = { 0, 0 };
    for (int i = 0; i < n && s0 + i < b.getNumSamples(); ++i)
    {
        const double t = i / fs;
        const double env = std::min (1.0, t / 0.004) * std::exp (-t / 0.9) * std::min (1.0, (len - t) / 0.02);
        double ch[2] = { 0, 0 };
        for (int v = 0; v < 6; ++v)
        {
            ph[v] += mtof (note + det[v]) / fs; ph[v] -= std::floor (ph[v]);
            ch[v % 2] += (2.0 * ph[v] - 1.0) / 3.0;
        }
        for (int c = 0; c < 2; ++c)
        {
            lp[c] += 0.35f * ((float) ch[c] - lp[c]);
            b.addSample (c, s0 + i, (float) (lp[c] * env * vel * 0.22));
        }
    }
}
inline void addBell (juce::AudioBuffer<float>& b, double fs, double t0, double len, int note, float vel, float pan)
{
    const int s0 = (int) (t0 * fs), n = (int) (len * fs);
    const double f = mtof (note);
    const float gl = std::sqrt (0.5f * (1 - pan)), gr = std::sqrt (0.5f * (1 + pan));
    for (int i = 0; i < n && s0 + i < b.getNumSamples(); ++i)
    {
        const double t = i / fs;
        const double env = std::min (1.0, t / 0.002) * std::exp (-t / 0.55) * std::min (1.0, (len - t) / 0.02);
        const double modI = 2.2 * std::exp (-t / 0.12);
        const double v = std::sin (2 * kPi * f * t + modI * std::sin (2 * kPi * f * 3.5 * t)) * 0.6
                       + std::sin (2 * kPi * f * 2 * t) * 0.12 * std::exp (-t / 0.25);
        const float o = (float) (v * env * vel * 0.3);
        b.addSample (0, s0 + i, o * gl * 1.41f); b.addSample (1, s0 + i, o * gr * 1.41f);
    }
}
inline void normalise (juce::AudioBuffer<float>& b, float target = 0.707f)
{
    float pk = 1.0e-6f;
    for (int c = 0; c < b.getNumChannels(); ++c) pk = std::max (pk, b.getMagnitude (c, 0, b.getNumSamples()));
    b.applyGain (target / pk);
}

inline juce::AudioBuffer<float> rageMelody (double fs, double bpm = 160.0, int bars = 4)
{
    const double beat = 60.0 / bpm;
    juce::AudioBuffer<float> b (2, (int) (bars * 4 * beat * fs) + 1);
    b.clear();
    struct N { double at, len; int note; float vel; };
    const N bar0[] = { { 0, 0.5, 71, 1 }, { 0.5, 0.5, 74, 0.8f }, { 1, 0.5, 78, 1 }, { 1.5, 0.5, 74, 0.8f }, { 2, 1, 76, 1 }, { 3, 0.5, 74, 0.8f }, { 3.5, 0.5, 69, 0.8f } };
    const N bar1[] = { { 0, 0.5, 71, 1 }, { 0.5, 0.5, 74, 0.8f }, { 1, 0.5, 78, 1 }, { 1.5, 0.5, 81, 0.9f }, { 2, 1.5, 78, 1 }, { 3.5, 0.5, 73, 0.8f } };
    for (int bar = 0; bar < bars; ++bar)
    {
        const double t0 = bar * 4 * beat;
        if (bar % 2 == 0) for (auto& n : bar0) { addSawLead (b, fs, t0 + n.at * beat, n.len * beat * 0.95, n.note, n.vel); addSawLead (b, fs, t0 + n.at * beat, n.len * beat * 0.95, n.note - 12, n.vel * 0.45f); }
        else              for (auto& n : bar1) { addSawLead (b, fs, t0 + n.at * beat, n.len * beat * 0.95, n.note, n.vel); addSawLead (b, fs, t0 + n.at * beat, n.len * beat * 0.95, n.note - 12, n.vel * 0.45f); }
    }
    normalise (b, 0.5f);
    return b;
}

inline juce::AudioBuffer<float> pluggnbMelody (double fs, double bpm = 150.0, int bars = 4)
{
    const double beat = 60.0 / bpm;
    juce::AudioBuffer<float> b (2, (int) (bars * 4 * beat * fs) + 1);
    b.clear();
    const int chords[4][4] = { { 64, 68, 71, 75 }, { 61, 64, 68, 71 }, { 57, 61, 64, 68 }, { 59, 63, 66, 68 } };
    const int mel[8] = { 83, 80, 78, 80, 76, 78, 75, 71 };
    for (int bar = 0; bar < bars; ++bar)
    {
        const double t0 = bar * 4 * beat;
        for (int k = 0; k < 2; ++k)
            for (int v = 0; v < 4; ++v)
                addBell (b, fs, t0 + k * 2 * beat + v * 0.012, 1.9 * beat, chords[bar % 4][v], 0.5f, -0.6f + 0.4f * (float) v);
        for (int i = 0; i < 8; ++i)
            if (i != 3 && i != 7) addBell (b, fs, t0 + i * 0.5 * beat, 0.45 * beat, mel[i] + (bar % 2 ? -2 : 0), 0.75f, i % 2 ? 0.5f : -0.3f);
    }
    normalise (b, 0.5f);
    return b;
}
} // namespace sig
