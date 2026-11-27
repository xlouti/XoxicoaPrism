#pragma once
#include "Common.h"
#include <juce_dsp/juce_dsp.h>
#include <complex>
#include <vector>

// STFT spectral processor (Hann / Hann, 75 % overlap; FFT 2048 up to 50 kHz, 4096 up to 100 kHz, 8192 above).
// Per frame:
//   Thin     : spectral gate relative to the loudest partial (keeps only the strongest partials -> glassy, sparse)
//   Formant  : moves the spectral envelope (vowel / body) up or down without changing the notes
//   Shift    : phase-vocoder pitch shift of the fine structure, formant-preserving, snapped to the Scale
//   Harmony  : balance of the original and the shifted layer (0 = original only, 100 = shifted only)
//   Stretch  : stretches (+) or squeezes (-) the partials apart around 250 Hz -> bell / metallic or tight / hollow
//   Blur     : per-bin magnitude smear over time (30 ms to 4 s) with drifting phases -> a washed, reverb-like spectrum
// Latency = FFT size (2048 samples = 42.7 ms at 48 kHz; same time at 96 kHz with FFT 4096). Reported to the host.
namespace xp
{
struct SpectralSettings
{
    float blur = 0, shift = 0, harm = 0.5f, formant = 0, stretch = 0, thin = 0;
    int scale = 6;
};

class SpectralEngine
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        order = fs <= 50000.0 ? 11 : fs <= 100000.0 ? 12 : 13;
        N = 1 << order;
        hop = N / 4;
        nb = N / 2 + 1;
        fft = std::make_unique<juce::dsp::FFT> (order);
        win.resize ((size_t) N);
        for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (kTwoPi * (float) i / (float) N);
        for (auto& c : ch) c.init (N, nb);
        fbuf.assign ((size_t) (2 * N), 0.0f);
        mag.assign ((size_t) nb, 0); phase.assign ((size_t) nb, 0); tbin.assign ((size_t) nb, 0);
        env.assign ((size_t) nb, 0); pre.assign ((size_t) nb + 1, 0); tmpMag.assign ((size_t) nb, 0); tmpFreq.assign ((size_t) nb, 0);
        X.assign ((size_t) nb, {});
        binHz = (float) (fs / N);
        // band edges for the display (30 Hz .. 20 kHz, log spaced)
        bandLo.resize (Viz::kBands); bandHi.resize (Viz::kBands);
        for (int b = 0; b < Viz::kBands; ++b)
        {
            const double f0 = 30.0 * std::pow (20000.0 / 30.0, (double) b / Viz::kBands);
            const double f1 = 30.0 * std::pow (20000.0 / 30.0, (double) (b + 1) / Viz::kBands);
            bandLo[(size_t) b] = juce::jlimit (1, nb - 1, (int) std::floor (f0 / binHz));
            bandHi[(size_t) b] = juce::jlimit (bandLo[(size_t) b] + 1, nb, (int) std::ceil (f1 / binHz));
        }
        // JUCE's inverse real FFT is scaled by 1/N; Hann^2 at 75 % overlap sums to 1.5
        olaScale = 1.0f / 1.5f;
    }

    int latency() const { return N; }   // the oldest hop of each frame is N samples old when it is output
    int fftSize() const { return N; }

    void reset() { for (auto& c : ch) c.clear(); }

    void process (float* const* io, int numCh, int n, const SpectralSettings& s, Viz* viz)
    {
        settings = s;
        for (int c = 0; c < juce::jmin (2, numCh); ++c)
        {
            auto& st = ch[(size_t) c];
            float* d = io[c];
            for (int i = 0; i < n; ++i)
            {
                st.inFifo[(size_t) st.rover] = d[i];
                d[i] = st.outFifo[(size_t) (st.rover - (N - hop))];
                if (++st.rover >= N)
                {
                    st.rover = N - hop;
                    frame (st, c == 0 ? viz : nullptr);
                }
            }
        }
    }

private:
    struct Chan
    {
        std::vector<float> inFifo, outFifo, acc, prevPhase, syn0, syn1, blurMag, blurPh, gate;
        int rover = 0, N = 0;
        float agc = 1.0f;
        void init (int n, int bins)
        {
            N = n;
            inFifo.assign ((size_t) n, 0); outFifo.assign ((size_t) n, 0); acc.assign ((size_t) (2 * n), 0);
            for (auto* v : { &prevPhase, &syn0, &syn1, &blurMag, &blurPh, &gate }) v->assign ((size_t) bins, 0);
            rover = n - n / 4;
        }
        void clear()
        {
            for (auto* v : { &inFifo, &outFifo, &acc, &prevPhase, &syn0, &syn1, &blurMag, &blurPh, &gate }) std::fill (v->begin(), v->end(), 0.0f);
            rover = N - N / 4;
            agc = 1.0f;
        }
    };

    static inline float wrapPi (float x)
    {
        x = std::fmod (x + kPi, kTwoPi);
        if (x < 0) x += kTwoPi;
        return x - kPi;
    }

    inline float envAt (float pos) const
    {
        if (pos <= 0.0f) return env[0];
        if (pos >= (float) (nb - 1)) return 0.0f;
        const int i = (int) pos;
        const float f = pos - (float) i;
        return env[(size_t) i] + (env[(size_t) i + 1] - env[(size_t) i]) * f;
    }

    // Move every partial to map(bin) with phase-vocoder phase accumulation. Fine structure is moved; the envelope is
    // re-applied at the destination (shifted by the formant ratio), so pitch shifts keep the original formants.
    void remap (std::vector<float>& syn, double ratio, double sExp, double bref, float gain, float fR, bool useEnv)
    {
        std::fill (tmpMag.begin(), tmpMag.end(), 0.0f);
        std::fill (tmpFreq.begin(), tmpFreq.end(), 0.0f);
        const auto mapB = [ratio, sExp, bref] (double b) { return b * ratio * (std::abs (sExp) > 1e-9 ? std::pow (juce::jmax (b, 0.5) / bref, sExp) : 1.0); };
        for (int k = 1; k < nb; ++k)
        {
            const int j = (int) std::lround (mapB ((double) k));
            if (j <= 0 || j >= nb) continue;
            const float m = useEnv ? mag[(size_t) k] / env[(size_t) k] : mag[(size_t) k];
            tmpMag[(size_t) j] += m;
            tmpFreq[(size_t) j] = (float) mapB ((double) tbin[(size_t) k]);
        }
        const float adv = kTwoPi * (float) hop / (float) N;
        for (int j = 1; j < nb; ++j)
        {
            if (tmpMag[(size_t) j] <= 0.0f) continue;
            syn[(size_t) j] = wrapPi (syn[(size_t) j] + tmpFreq[(size_t) j] * adv);
            const float mo = useEnv ? tmpMag[(size_t) j] * envAt ((float) j / fR) : tmpMag[(size_t) j];
            X[(size_t) j] += std::polar (gain * mo, syn[(size_t) j]);
        }
    }

    void frame (Chan& st, Viz* viz)
    {
        const auto& s = settings;
        float* fb = fbuf.data();
        for (int i = 0; i < N; ++i) fb[i] = st.inFifo[(size_t) i] * win[(size_t) i];
        std::fill (fb + N, fb + 2 * N, 0.0f);
        fft->performRealOnlyForwardTransform (fb);
        const float expct = kTwoPi * (float) hop / (float) N;
        const float osamp = (float) N / (float) hop;
        float maxMag = 1e-12f;
        for (int k = 0; k < nb; ++k)
        {
            const float re = fb[2 * k], im = fb[2 * k + 1];
            const float m = std::sqrt (re * re + im * im);
            const float ph = std::atan2 (im, re);
            float d = ph - st.prevPhase[(size_t) k];
            st.prevPhase[(size_t) k] = ph;
            d = wrapPi (d - (float) k * expct);
            tbin[(size_t) k] = (float) k + d * osamp / kTwoPi;
            mag[(size_t) k] = m; phase[(size_t) k] = ph;
            maxMag = juce::jmax (maxMag, m);
        }
        if (viz != nullptr) publishBands (viz->specIn);

        // Thin: spectral gate relative to the loudest partial
        float thrDb = -200.0f;
        if (s.thin > 0.001f)
        {
            thrDb = -80.0f + 78.0f * std::sqrt (s.thin);   // 10 % = -55 dB, 45 % = -28 dB, 90 % = -6 dB under the loudest partial
            const float thr = maxMag * juce::Decibels::decibelsToGain (thrDb);
            for (int k = 0; k < nb; ++k)
            {
                const float r = mag[(size_t) k] / thr;
                const float g = r >= 1.0f ? 1.0f : r * r * r;
                float& gs = st.gate[(size_t) k];
                gs = g > gs ? g : 0.55f * gs + 0.45f * g;
                mag[(size_t) k] *= gs;
            }
        }
        else
            std::fill (st.gate.begin(), st.gate.end(), 1.0f);

        const float shiftQ = quantizeSemis (s.shift, s.scale);
        const bool shifting = std::abs (shiftQ) > 0.01f && s.harm > 0.001f;
        const bool stretching = std::abs (s.stretch) > 0.002f;
        const bool formanting = std::abs (s.formant) > 0.01f;
        const bool useEnv = formanting || shifting || stretching;
        const float fR = std::pow (2.0f, s.formant / 12.0f);
        if (useEnv)
        {
            // envelope that rides over the harmonics: max filter (+-450 Hz, so it bridges harmonics up to ~900 Hz apart,
            // i.e. lead notes up to about A5) followed by a +-225 Hz moving average
            const int Wm = juce::jmax (2, (int) std::round (450.0f / binHz));
            const int Wa = juce::jmax (1, Wm / 2);
            for (int k = 0; k < nb; ++k)
            {
                float m = 0;
                const int a = juce::jmax (0, k - Wm), b = juce::jmin (nb - 1, k + Wm);
                for (int j = a; j <= b; ++j) m = juce::jmax (m, mag[(size_t) j]);
                tmpFreq[(size_t) k] = m;
            }
            pre[0] = 0;
            for (int k = 0; k < nb; ++k) pre[(size_t) k + 1] = pre[(size_t) k] + tmpFreq[(size_t) k];
            for (int k = 0; k < nb; ++k)
            {
                const int a = juce::jmax (0, k - Wa), b = juce::jmin (nb, k + Wa + 1);
                env[(size_t) k] = (float) ((pre[(size_t) b] - pre[(size_t) a]) / (b - a)) + 1e-9f;
            }
        }
        const double sExp = s.stretch * 0.16;
        const double bref = 250.0 / binHz;
        const float a1 = shifting ? std::sin (s.harm * 0.5f * kPi) : 0.0f;
        const float a0 = shifting ? std::cos (s.harm * 0.5f * kPi) : 1.0f;
        std::fill (X.begin(), X.end(), std::complex<float> {});
        if (a0 > 0.0005f)
        {
            if (! stretching)
            {
                for (int j = 0; j < nb; ++j)
                {
                    const float m = formanting ? mag[(size_t) j] / env[(size_t) j] * envAt ((float) j / fR) : mag[(size_t) j];
                    X[(size_t) j] = std::polar (a0 * m, phase[(size_t) j]);
                }
            }
            else
                remap (st.syn0, 1.0, sExp, bref, a0, fR, true);
        }
        if (shifting)
            remap (st.syn1, std::pow (2.0, shiftQ / 12.0), sExp, bref, a1, fR, true);

        // level match for shift / formant / stretch (they move energy around; keep the loudness the same)
        if (useEnv)
        {
            double ein = 0, eout = 0;
            for (int j = 0; j < nb; ++j) { ein += (double) mag[(size_t) j] * mag[(size_t) j]; eout += std::norm (X[(size_t) j]); }
            const float target = eout > 1e-12 ? juce::jlimit (0.4f, 2.5f, (float) std::sqrt (ein / eout)) : 1.0f;
            st.agc += 0.25f * (target - st.agc);
            for (auto& v : X) v *= st.agc;
        }
        else
            st.agc += 0.25f * (1.0f - st.agc);

        // Blur: magnitude smear with drifting phases
        if (s.blur > 0.001f)
        {
            const float tau = 0.03f * std::pow (4.0f / 0.03f, s.blur);
            const float a = std::exp (-(float) hop / (float) fs / tau);
            const float wet = juce::jmin (1.0f, s.blur * 2.5f);
            const float jit = kPi * (0.2f + 0.8f * s.blur);
            for (int j = 0; j < nb; ++j)
            {
                const float m = std::abs (X[(size_t) j]);
                float& bm = st.blurMag[(size_t) j];
                bm = a * bm + (1.0f - a) * m;
                float& bp = st.blurPh[(size_t) j];
                bp = wrapPi (bp + (float) j * expct + jit * rng.bi());
                X[(size_t) j] = (1.0f - wet) * X[(size_t) j] + std::polar (wet * bm * 1.25f, bp);
            }
        }
        else
            for (int j = 0; j < nb; ++j) st.blurMag[(size_t) j] = std::abs (X[(size_t) j]);

        if (viz != nullptr)
        {
            for (int j = 0; j < nb; ++j) mag[(size_t) j] = std::abs (X[(size_t) j]);
            publishBands (viz->specOut);
            viz->thinLine.store (thrDb > -199.0f ? juce::Decibels::gainToDecibels (maxMag * juce::Decibels::decibelsToGain (thrDb) / ((float) N * 0.25f), -200.0f) : -200.0f);
        }

        for (int j = 0; j < nb; ++j) { fb[2 * j] = X[(size_t) j].real(); fb[2 * j + 1] = X[(size_t) j].imag(); }
        fb[1] = 0.0f; fb[2 * (nb - 1) + 1] = 0.0f;
        for (int j = nb; j < N; ++j) { fb[2 * j] = fb[2 * (N - j)]; fb[2 * j + 1] = -fb[2 * (N - j) + 1]; }
        fft->performRealOnlyInverseTransform (fb);
        for (int i = 0; i < N; ++i) st.acc[(size_t) i] += win[(size_t) i] * fb[i] * olaScale;
        for (int i = 0; i < hop; ++i) st.outFifo[(size_t) i] = st.acc[(size_t) i];
        std::memmove (st.acc.data(), st.acc.data() + hop, sizeof (float) * (size_t) N);
        std::fill (st.acc.begin() + N, st.acc.end(), 0.0f);
        std::memmove (st.inFifo.data(), st.inFifo.data() + hop, sizeof (float) * (size_t) (N - hop));
    }

    void publishBands (std::array<std::atomic<float>, Viz::kBands>& dst)
    {
        const float norm = 1.0f / ((float) N * 0.25f);
        for (int b = 0; b < Viz::kBands; ++b)
        {
            float m = 0;
            for (int k = bandLo[(size_t) b]; k < bandHi[(size_t) b]; ++k) m = juce::jmax (m, mag[(size_t) k]);
            dst[(size_t) b].store (juce::Decibels::gainToDecibels (m * norm, -120.0f), std::memory_order_relaxed);
        }
    }

    double fs = 48000.0;
    int order = 11, N = 2048, hop = 512, nb = 1025;
    float binHz = 23.4f, olaScale = 1.0f;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> win, fbuf, mag, phase, tbin, env, tmpMag, tmpFreq;
    std::vector<double> pre;
    std::vector<std::complex<float>> X;
    std::array<Chan, 2> ch;
    std::vector<int> bandLo, bandHi;
    SpectralSettings settings;
    Rng rng { 0x51EC7u };
};
} // namespace xp
