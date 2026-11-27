#pragma once
#include "Common.h"
#include <vector>

// Live granular engine.
//  - The input is written into a long stereo capture buffer (about 20 s). FREEZE stops writing and loops the last bar.
//  - Grains (up to 48) read from the buffer at Position (+ random Spray) behind the write head, each with its own
//    pitch (Pitch + random Spread, locked to the Scale's intervals), direction (Reverse chance), envelope (Shape)
//    and pan (Width).
//  - Scan Speed moves the read point through each bar: 1 = live, 0.5 = half-speed slow motion, 0 = hold, -1 = backwards.
//    It re-syncs on every bar line, so it stays locked to the beat.
//  - Grid = Free (Density grains per second) or tempo-synced clusters on 1/4 ... 1/32 (Density sets grains per hit).
//  - Feedback writes the grain cloud back into the buffer, so pitched grains stack into ladders.
namespace xp
{
struct GrainSettings
{
    float sizeMs = 120, density = 14, posMs = 0, sprayMs = 40, pitch = 0, spread = 0, scan = 1, reverse = 0, shape = 0.5f,
          width = 0.6f, feedback = 0;
    int grid = 0, scale = 6;
    bool freeze = false;
};

class GrainEngine
{
public:
    static constexpr int kMax = 48;
    static constexpr double kViewSecs = 6.0;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        int len = 1;
        while (len < (int) (fs * 14.0)) len <<= 1;
        mask = len - 1;
        for (auto& b : buf) b.assign ((size_t) len, 0.0f);
        reset();
        colLen = juce::jmax (16, (int) (fs * kViewSecs / Viz::kCols));
    }

    void reset()
    {
        w = 0; frozen = false; freezeW = 0; loopLen = 1; scanPos = 0;
        for (auto& g : grains) g.on = false;
        for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f);
        fb[0] = fb[1] = 0; hpx[0] = hpx[1] = hpy[0] = hpy[1] = 0;
        nextIn = 0; lastStep = -1; normSm = 1.0f; colPeak = 0; colCount = 0;
        lagSm = -1.0f;
    }

    int bufferLength() const { return mask + 1; }

    // In-place: L/R hold the input on entry and the grain cloud on return.
    void process (float* L, float* R, int n, const GrainSettings& s, const Clock& clk, Viz* viz)
    {
        const int nCh = R != nullptr ? 2 : 1;
        buildEnvTable (s.shape);
        const double spb = clk.samplesPerBeat(), bps = clk.beatsPerSample();
        const double barLen = 4.0 * spb;
        const double gb = gridBeats (s.grid);
        const float lenS = (float) (s.sizeMs * 0.001 * fs);
        const int cluster = juce::jlimit (1, 8, (int) std::round (s.density / 7.5f));
        const double overlap = gb > 0.0 ? cluster * (s.sizeMs * 0.001) / (gb * 60.0 / clk.bpm) : s.density * s.sizeMs * 0.001;
        const float normTarget = 1.45f / std::sqrt ((float) juce::jmax (1.0, overlap));
        const float lagTarget = (float) (s.posMs * 0.001 * fs);
        if (lagSm < 0.0f) lagSm = lagTarget;
        const float fbAmt = s.feedback;
        const float hpR = std::exp (-kTwoPi * 70.0f / (float) fs);

        if (s.freeze && ! frozen)
        {
            frozen = true;
            freezeW = w;
            loopLen = juce::jlimit (1024.0, (double) (mask + 1) * 0.5, barLen);
            const double t = std::fmod (clk.beat0, 4.0) * spb;
            scanPos = std::fmod (loopLen - (1.0 - s.scan) * t + 4.0 * loopLen, loopLen);
        }
        else if (! s.freeze && frozen)
            frozen = false;

        for (int i = 0; i < n; ++i)
        {
            const double beat = clk.beat0 + i * bps;
            const float inL = L[i], inR = nCh > 1 ? R[i] : inL;
            if (! frozen)
            {
                const float wl = inL + fb[0], wr = inR + fb[1];
                buf[0][(size_t) (w & mask)] = wl;
                buf[1][(size_t) (w & mask)] = wr;
                ++w;
                colPeak = juce::jmax (colPeak, std::abs (wl), std::abs (wr));
                if (++colCount >= colLen && viz != nullptr)
                {
                    int h = viz->waveHead.load (std::memory_order_relaxed);
                    viz->wave[(size_t) h].store (colPeak, std::memory_order_relaxed);
                    viz->waveHead.store ((h + 1) % Viz::kCols, std::memory_order_release);
                    colPeak = 0; colCount = 0;
                }
            }
            lagSm += 0.0005f * (lagTarget - lagSm);

            double center;
            if (! frozen)
            {
                const double t = std::fmod (beat, 4.0) * spb;
                center = (double) w - (1.0 - s.scan) * t - lagSm;
            }
            else
            {
                scanPos += s.scan;
                if (scanPos >= loopLen) scanPos -= loopLen;
                if (scanPos < 0.0) scanPos += loopLen;
                center = (double) freezeW - loopLen + scanPos - lagSm;
            }
            lastCenter = center;

            if (gb > 0.0)
            {
                const auto step = (int64_t) std::floor (beat / gb + 1e-9);
                if (step != lastStep)
                {
                    lastStep = step;
                    for (int k = 0; k < cluster; ++k) spawn (center, s, lenS, k == 0);
                }
            }
            else
            {
                nextIn -= 1.0;
                if (nextIn <= 0.0)
                {
                    spawn (center, s, lenS, false);
                    const double iv = fs / juce::jmax (0.5f, s.density);
                    nextIn += juce::jmax (1.0, iv * (1.0 + 0.3 * rng.bi()));
                    if (nextIn < 1.0) nextIn = 1.0;
                }
            }

            float oL = 0, oR = 0;
            for (auto& g : grains)
            {
                if (! g.on) continue;
                const float x = (float) g.age * g.invLen;
                const float fi = x * (float) (kEnv - 1);
                const int ei = juce::jmin (kEnv - 2, (int) fi);
                const float e = (envTab[(size_t) ei] + (envTab[(size_t) ei + 1] - envTab[(size_t) ei]) * (fi - (float) ei)) * g.amp;
                float sl, sr;
                read (g.pos, sl, sr);
                oL += e * g.gl * sl;
                oR += e * g.gr * sr;
                g.pos += g.inc;
                g.envNow = e;
                if (++g.age >= g.len) g.on = false;
            }
            normSm += 0.002f * (normTarget - normSm);
            oL *= normSm; oR *= normSm;
            if (! frozen && fbAmt > 0.0001f)
            {
                const float in2[2] { oL, oR };
                for (int c = 0; c < 2; ++c)
                {
                    const float x = fbAmt * std::tanh (in2[c]);
                    hpy[c] = x - hpx[c] + hpR * hpy[c];
                    hpx[c] = x;
                    fb[c] = hpy[c];
                }
            }
            else
                fb[0] = fb[1] = 0.0f;
            if (nCh > 1) { L[i] = oL; R[i] = oR; }
            else L[i] = 0.5f * (oL + oR);
        }
        if (viz != nullptr) publish (*viz);
    }

    bool isFrozen() const { return frozen; }
    void setSeed (uint32_t seed) { rng = Rng (seed); }

private:
    struct Grain
    {
        bool on = false;
        double pos = 0, inc = 1;
        int len = 1, age = 0;
        float invLen = 1, gl = 1, gr = 1, amp = 1, semis = 0, envNow = 0;
        bool rev = false;
    };

    static constexpr int kEnv = 512;

    void buildEnvTable (float shape)
    {
        if (std::abs (shape - envShape) < 1e-5f) return;
        envShape = shape;
        const float a = 0.02f + 0.93f * shape;
        const float pw = shape < 0.5f ? 1.0f + 8.0f * (0.5f - shape) : 1.0f;
        for (int i = 0; i < kEnv; ++i)
        {
            const float x = (float) i / (float) (kEnv - 1);
            float e;
            if (x < a) { const float s = std::sin (0.5f * kPi * x / a); e = s * s; }
            else
            {
                const float c = std::cos (0.5f * kPi * (x - a) / (1.0f - a));
                e = std::pow (c * c, pw);
            }
            envTab[(size_t) i] = e;
        }
        envTab[kEnv - 1] = 0.0f;
    }

    void spawn (double center, const GrainSettings& s, float lenS, bool onBeat)
    {
        Grain* g = nullptr;
        float oldest = -1.0f;
        for (auto& v : grains)
        {
            if (! v.on) { g = &v; break; }
            const float a = (float) v.age * v.invLen;
            if (a > oldest) { oldest = a; g = &v; }
        }
        const float semis = quantizeSemis (s.pitch + s.spread * (onBeat ? 0.0f : rng.bi()), s.scale);
        const double ratio = std::pow (2.0, semis / 12.0);
        const bool rev = rng.uni() < s.reverse;
        const int len = juce::jmax (32, (int) (lenS * (1.0f + 0.08f * rng.bi())));
        double start = center - (onBeat ? 0.0 : rng.uni() * s.sprayMs * 0.001 * fs);
        if (! frozen)
        {
            const double need = rev ? ratio * len : juce::jmax (0.0, (ratio - 1.0) * len);
            start = juce::jmin (start, (double) w - need - 4.0);
            start = juce::jmax (start, (double) w - (double) (mask + 1) + ratio * len + 16.0);
        }
        g->on = true;
        g->rev = rev;
        g->len = len;
        g->invLen = 1.0f / (float) len;
        g->age = 0;
        g->inc = rev ? -ratio : ratio;
        g->pos = rev ? start + ratio * len : start;
        const float p = s.width * rng.bi();
        const float ang = (p + 1.0f) * 0.25f * kPi;
        g->gl = juce::jmin (1.25f, std::cos (ang) * 1.41421356f);
        g->gr = juce::jmin (1.25f, std::sin (ang) * 1.41421356f);
        g->amp = onBeat ? 1.0f : 0.8f + 0.2f * rng.uni();
        g->semis = semis;
    }

    inline double wrapFrozen (double p) const
    {
        const double ls = (double) freezeW - loopLen;
        double q = std::fmod (p - ls, loopLen);
        if (q < 0) q += loopLen;
        return ls + q;
    }

    inline void read (double p, float& l, float& r) const
    {
        if (frozen) p = wrapFrozen (p);
        const double fl = std::floor (p);
        const auto i0 = (int64_t) fl;
        const float f = (float) (p - fl);
        const auto at = [this] (int c, int64_t k) { return buf[(size_t) c][(size_t) (k & mask)]; };
        for (int c = 0; c < 2; ++c)
        {
            const float ym1 = at (c, i0 - 1), y0 = at (c, i0), y1 = at (c, i0 + 1), y2 = at (c, i0 + 2);
            const float c1 = 0.5f * (y1 - ym1);
            const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
            const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
            const float v = ((c3 * f + c2) * f + c1) * f + y0;
            (c == 0 ? l : r) = v;
        }
    }

    void publish (Viz& v)
    {
        const double win = kViewSecs * fs;
        const double ref = frozen ? (double) freezeW : (double) w;
        int count = 0;
        for (int k = 0; k < kMax; ++k)
        {
            auto& g = grains[(size_t) k];
            auto& o = v.grains[(size_t) k];
            if (! g.on) { o.x.store (-1.0f, std::memory_order_relaxed); continue; }
            ++count;
            const double p = frozen ? wrapFrozen (g.pos) : g.pos;
            o.x.store ((float) (1.0 - (ref - p) / win), std::memory_order_relaxed);
            o.pitch.store (g.semis, std::memory_order_relaxed);
            o.env.store (g.envNow, std::memory_order_relaxed);
            o.pan.store ((g.gr - g.gl) * 0.5f, std::memory_order_relaxed);
            o.size.store ((float) g.len / (float) fs, std::memory_order_relaxed);
            o.rev.store (g.rev ? 1 : 0, std::memory_order_relaxed);
        }
        v.grainCount.store (count);
        const double c = frozen ? wrapFrozen (lastCenter) : lastCenter;
        v.playX.store ((float) (1.0 - (ref - c) / win));
        v.frozen.store (frozen);
        v.windowSecs.store ((float) kViewSecs);
    }

    double fs = 48000.0;
    std::array<std::vector<float>, 2> buf;
    int mask = 0;
    int64_t w = 0, freezeW = 0;
    double loopLen = 1, scanPos = 0, lastCenter = 0;
    bool frozen = false;
    std::array<Grain, kMax> grains {};
    std::array<float, kEnv> envTab {};
    float envShape = -1.0f;
    float fb[2] {}, hpx[2] {}, hpy[2] {};
    double nextIn = 0;
    int64_t lastStep = -1;
    float normSm = 1.0f, lagSm = -1.0f;
    float colPeak = 0; int colCount = 0, colLen = 800;
    Rng rng { 0xC0FFEEu };
};
} // namespace xp
