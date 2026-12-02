#pragma once
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>
#include "Models.h"

namespace navi
{
inline constexpr double kPi = 3.14159265358979323846;

//==============================================================================
// Double-precision RBJ Biquad Filters
struct BiquadCoefs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

namespace design
{
inline BiquadCoefs make (double b0, double b1, double b2, double a0, double a1, double a2) noexcept
{
    const double i = 1.0 / a0;
    return { b0 * i, b1 * i, b2 * i, a1 * i, a2 * i };
}
inline double clampF (double fs, double f) noexcept { return std::clamp (f, 10.0, 0.49 * fs); }

inline BiquadCoefs lowpass (double fs, double f, double q) noexcept
{
    const double w = 2.0 * kPi * clampF (fs, f) / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
    return make ((1 - c) * 0.5, 1 - c, (1 - c) * 0.5, 1 + al, -2 * c, 1 - al);
}
inline BiquadCoefs highpass (double fs, double f, double q) noexcept
{
    const double w = 2.0 * kPi * clampF (fs, f) / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
    return make ((1 + c) * 0.5, -(1 + c), (1 + c) * 0.5, 1 + al, -2 * c, 1 - al);
}
inline BiquadCoefs bandpass (double fs, double f, double q) noexcept
{
    const double w = 2.0 * kPi * clampF (fs, f) / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
    return make (al, 0.0, -al, 1 + al, -2 * c, 1 - al);
}
inline BiquadCoefs peaking (double fs, double f, double dB, double q) noexcept
{
    const double A = std::pow (10.0, dB / 40.0), w = 2.0 * kPi * clampF (fs, f) / fs;
    const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
    return make (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
}
inline BiquadCoefs highShelf (double fs, double f, double dB, double q = 0.7071) noexcept
{
    const double A = std::pow (10.0, dB / 40.0), w = 2.0 * kPi * clampF (fs, f) / fs;
    const double c = std::cos (w), al = std::sin (w) / (2.0 * q), sA = 2.0 * std::sqrt (A) * al;
    return make (A * ((A + 1) + (A - 1) * c + sA), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sA),
                 (A + 1) - (A - 1) * c + sA, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sA);
}
inline double butterQ (int order, int k) noexcept
{
    return 1.0 / (2.0 * std::sin (kPi * (2 * k + 1) / (2.0 * order)));
}
inline double magSq (const BiquadCoefs& c, double w) noexcept
{
    const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
    return std::norm (c.b0 + c.b1 * z1 + c.b2 * z2) / std::norm (1.0 + c.a1 * z1 + c.a2 * z2);
}
} // namespace design

struct Biquad
{
    BiquadCoefs c;
    double z1 = 0, z2 = 0;
    inline float process (float x) noexcept
    {
        const double in = (double) x, y = c.b0 * in + z1;
        z1 = c.b1 * in - c.a1 * y + z2;
        z2 = c.b2 * in - c.a2 * y;
        return (float) y;
    }
    void reset() noexcept { z1 = z2 = 0; }
};

//==============================================================================
struct Params
{
    int   model   = defaultModelIndex;
    float mix     = 1.0f;
    float noise   = 0.35f;
    float click   = 0.35f;
    float crackle = 0.35f;
    bool  mono    = true;
    bool  hum60   = false;
};

#define NAVI_TARGET_FIELDS(X) \
    X(hp) X(lp) X(b1f) X(b1g) X(b1q) X(b2f) X(b2g) X(b2q) X(shF) X(shG) \
    X(drive) X(bias) X(hard) X(sqz) X(codecRatio) X(codecBits) X(codecWet) \
    X(hiss) X(hum) X(carbon) X(hissCut) X(duck) \
    X(crackleRate) X(crackleAmp) X(clickRate) X(clickAmp) X(glitch) \
    X(mix) X(outGain) \
    X(combMs) X(combFb) X(combMix) X(echoMs) X(echo) X(fade) X(fadeHz) X(whistle) X(whistleHz) X(buzz) \
    X(dip) X(dipRate) X(watery) X(gate) X(gateThr) X(gateBurst) X(rumble)

struct Targets
{
#define X(n) float n = 0.0f;
    NAVI_TARGET_FIELDS (X)
#undef X
    float codecRate = 8000.0f;
    int   kind = 0;
    bool  resample = true;
};

inline float knobScale (float k, float nominal, float maxv) noexcept
{
    k = std::clamp (k, 0.0f, 1.0f);
    return k <= 0.5f ? nominal * 2.0f * k : nominal + (maxv - nominal) * (2.0f * k - 1.0f);
}

inline Targets computeTargets (const Params& p, double sr) noexcept
{
    const Model& m = models[(size_t) std::clamp (p.model, 0, numModels - 1)];
    Targets t;

    t.hp = std::clamp (m.hp, 20.0f, (float) (0.4 * sr));
    t.lp = std::clamp (m.lp, 200.0f, (float) (0.45 * sr));
    t.lp = std::max (t.lp, std::min (t.hp * 1.6f, (float) (0.45 * sr)));

    t.b1f = m.b1f;  t.b1g = m.b1g;  t.b1q = m.b1q;
    t.b2f = m.b2f;  t.b2g = m.b2g;  t.b2q = m.b2q;
    t.shF = m.shelfHz;  t.shG = m.shelfDb;

    t.drive = m.drive;
    t.bias  = std::clamp (m.bias, 0.0f, 0.6f);
    t.hard  = std::clamp (m.hard, 0.0f, 1.0f);
    t.sqz   = m.squeeze;

    t.codecWet   = 1.0f;
    t.codecRate  = std::max (2000.0f, m.codecRate);
    t.codecBits  = std::clamp (m.codecBits, 3.0f, 16.0f);
    t.kind       = m.codecKind;
    t.resample   = t.codecRate < 0.45 * sr;
    t.codecRatio = t.resample ? (float) (t.codecRate / sr) : 0.0f;

    // Noise (底噪): analog line floor (hiss / hum / carbon) & ambient interference
    const float nz = std::clamp (p.noise, 0.0f, 1.0f);
    const float nFloor = knobScale (nz, m.noise, 0.85f);
    t.hiss   = nFloor * m.hissP * 0.042f;
    t.hum    = nFloor * m.humP * 0.042f;
    t.carbon = nFloor * m.carbonP * 0.095f;
    t.hissCut = std::min (m.hissCut, (float) (0.45 * sr));
    t.duck   = m.duck;

    // Crackle (噼啪声): pure static crackle bursts only
    const float crk = std::clamp (p.crackle, 0.0f, 1.0f);
    const float crkCurve = crk * crk * 0.6f + crk * 0.4f;
    t.crackleRate = crk > 1.0e-4f ? (2.0f + 38.0f * crkCurve) * (0.4f + 0.6f * m.crackleP) : 0.0f;
    t.crackleAmp  = crk > 1.0e-4f ? (0.15f + 0.85f * crk) : 0.0f;

    // Click: digital / relay impulse clicks + packet-loss concealment glitches
    const float clk = std::clamp (p.click, 0.0f, 1.0f);
    const float clkCurve = clk * clk * 0.65f + clk * 0.35f;
    t.clickRate = clk > 1.0e-4f ? (0.8f + 16.0f * clkCurve) : 0.0f;
    t.clickAmp  = clk > 1.0e-4f ? (0.12f + 0.72f * clk) : 0.0f;
    t.glitch    = clk > 1.0e-4f ? std::min (0.45f, clkCurve * (0.25f + 0.75f * m.glitchP) * 0.045f) : 0.0f;

    // Authentic device character FX
    const Fx& f = m.fx;
    t.combMs = f.combMs;  t.combFb = std::min (0.85f, f.combFb);  t.combMix = f.combMix;
    t.echoMs = f.echoMs;  t.echo = std::min (0.6f, f.echo);
    t.fade   = std::min (1.0f, f.fade);  t.fadeHz = f.fadeHz;
    const float nk = 2.0f * nz;
    t.whistle = f.whistle * nk;  t.whistleHz = f.whistleHz;  t.buzz = f.buzz * nk;
    t.dip    = std::min (0.95f, f.dip);  t.dipRate = f.dipRate;
    t.watery = f.watery;
    t.gate   = std::min (1.0f, f.gate);  t.gateThr = f.gateThrDb;  t.gateBurst = f.gateBurst;
    t.rumble = f.rumble * nk;

    t.mix     = std::clamp (p.mix, 0.0f, 1.0f);
    t.outGain = std::pow (10.0f, m.outDb * 0.05f);
    return t;
}

// Magnitude response (dB) of the static linear part of the chain for the CRT curve
inline double responseDb (const Targets& t, double fs, double f) noexcept
{
    const double w = 2.0 * kPi * std::clamp (f, 5.0, 0.499 * fs) / fs;
    double g = 1.0;
    for (int k = 0; k < 2; ++k) g *= design::magSq (design::highpass (fs, t.hp, design::butterQ (4, k)), w);
    for (int k = 0; k < 3; ++k) g *= design::magSq (design::lowpass (fs, t.lp, design::butterQ (6, k)), w);
    g *= design::magSq (design::peaking (fs, t.b1f, t.b1g, std::max (0.3, (double) t.b1q)), w);
    g *= design::magSq (design::peaking (fs, t.b2f, t.b2g, std::max (0.3, (double) t.b2q)), w);
    g *= design::magSq (design::highShelf (fs, t.shF, t.shG), w);
    if (t.resample && t.codecWet > 0.5f)
    {
        const double cut = 0.38 * t.codecRate;
        for (int k = 0; k < 3; ++k) g *= design::magSq (design::lowpass (fs, cut, design::butterQ (6, k)), w);
        for (int k = 0; k < 2; ++k) g *= design::magSq (design::lowpass (fs, cut, design::butterQ (4, k)), w);
    }
    return 10.0 * std::log10 (g + 1.0e-20);
}

//==============================================================================
namespace detail
{
inline uint32_t nextRng (uint32_t& s) noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
inline float white (uint32_t& s) noexcept { return (float) (int32_t) nextRng (s) * (1.0f / 2147483648.0f); }
inline float uni (uint32_t& s) noexcept { return (float) (nextRng (s) >> 8) * (1.0f / 16777216.0f); }

inline double lnCosh (double u) noexcept
{
    const double a = std::abs (u);
    return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453;
}
inline double clipF (double u) noexcept
{
    return u < -1.0 ? -u - 0.5 : (u > 1.0 ? u - 0.5 : 0.5 * u * u);
}

/*  Waveshaper blending tanh and hard clip, with first-order antiderivative anti-aliasing (ADAA). */
struct Shaper
{
    double u1 = 0, F1 = 0;

    static inline double f (double u, double h) noexcept { return (1.0 - h) * std::tanh (u) + h * std::clamp (u, -1.0, 1.0); }
    static inline double F (double u, double h) noexcept { return (1.0 - h) * lnCosh (u) + h * clipF (u); }

    inline float process (float x, double g, double bias, double h, double post, double dcRef) noexcept
    {
        const double u = g * (double) x + bias, Fu = F (u, h), du = u - u1;
        const double y = std::abs (du) > 1.0e-5 ? (Fu - F1) / du : f (0.5 * (u + u1), h);
        u1 = u;  F1 = Fu;
        return (float) ((y - dcRef) * post);
    }
    void reset() noexcept { u1 = 0; F1 = F (0.0, 0.0); }
};

inline constexpr double kCodecCut = 0.38;

struct Codec
{
    Biquad aa[3], rc[2];
    double acc = 0.0;
    float prev = 0.0f, held = 0.0f;
    float integ = 0.0f, step = 0.01f;  int hist = 0;

    inline float cvsd (float in, float bits) noexcept
    {
        const float minStep = 0.0015f * std::exp2 ((9.0f - bits) * 0.5f);
        const int bit = in > integ ? 1 : 0;
        hist = ((hist << 1) | bit) & 7;
        step = (hist == 0 || hist == 7) ? std::min (0.30f, step * 1.35f) : std::max (minStep, step * 0.90f);
        integ += bit ? step : -step;
        integ *= 0.985f;
        return integ;
    }

    static inline float quantise (float s, float bits, int kind, uint32_t& rng) noexcept
    {
        s = std::clamp (s, -1.0f, 1.0f);
        if (kind == 1)
        {
            const float L = std::exp2 (bits - 1.0f), d = (uni (rng) - uni (rng)) * 0.5f;
            return std::round (s * L + d) / L;
        }
        const float a = std::abs (s), sg = s < 0 ? -1.0f : 1.0f;
        const float c = std::log1p (255.0f * a) * 0.18033688f;
        const float Lq = std::exp2 (bits - 1.0f) - 1.0f;
        const float cq = std::round (c * Lq) / Lq;
        return sg * std::expm1 (cq * 5.5451774f) * (1.0f / 255.0f);
    }

    inline float process (float x, const Targets& t, uint32_t& rng) noexcept
    {
        if (! t.resample)
            return t.kind == 2 ? cvsd (std::clamp (x, -1.0f, 1.0f), t.codecBits) : quantise (x, t.codecBits, t.kind, rng);

        const float f = aa[2].process (aa[1].process (aa[0].process (x)));
        acc += (double) t.codecRatio;
        if (acc >= 1.0)
        {
            acc -= 1.0;
            const float in = f + (prev - f) * (float) acc;
            held = t.kind == 2 ? cvsd (std::clamp (in, -1.0f, 1.0f), t.codecBits) : quantise (in, t.codecBits, t.kind, rng);
        }
        prev = f;
        return rc[1].process (rc[0].process (held));
    }
    void reset() noexcept { for (auto* b : { &aa[0], &aa[1], &aa[2], &rc[0], &rc[1] }) b->reset(); acc = 0; prev = held = 0; integ = 0; step = 0.01f; hist = 0; }
};

/*  Packet-loss concealment: repeats or mutes the last 20 ms frame on digital dropouts. */
struct Plc
{
    static constexpr int ringSize = 8192, maxFrame = 4096;
    std::array<std::array<float, ringSize>, 2> ring {};
    std::array<std::array<float, maxFrame>, 2> hold {};
    int wr = 0, frame = 960, counter = 0, remain = 0, pos = 0;
    float att = 0.0f, g = 0.0f;
    uint32_t rng = 0x1234567u;

    void prepare (double sr)
    {
        frame = std::min (maxFrame, (int) (0.02 * sr));
        reset();
    }
    void reset() { for (auto& r : ring) r.fill (0.0f);  wr = counter = remain = pos = 0;  att = g = 0.0f; }

    inline void process (float& l, float& r, int nch, float prob) noexcept
    {
        ring[0][(size_t) wr] = l;  ring[1][(size_t) wr] = r;
        wr = (wr + 1) & (ringSize - 1);
        if (++counter >= frame)
        {
            counter = 0;
            if (remain <= 0 && prob > 0.0f && uni (rng) < prob)
            {
                for (int c = 0; c < nch; ++c)
                    for (int i = 0; i < frame; ++i)
                        hold[(size_t) c][(size_t) i] = ring[(size_t) c][(size_t) ((wr - frame + i) & (ringSize - 1))];
                remain = frame * (1 + (int) (uni (rng) * 3.0f));
                pos = 0;
                att = uni (rng) < 0.4f ? 0.0f : 0.92f;
            }
        }
        if (remain <= 0 && g <= 0.0f) return;

        const float target = remain > 0 ? 1.0f : 0.0f;
        g = target > g ? std::min (1.0f, g + 1.0f / (0.002f * (float) frame * 50.0f))
                       : std::max (0.0f, g - 1.0f / (0.004f * (float) frame * 50.0f));
        float hl = hold[0][(size_t) pos] * att, hr = hold[1][(size_t) pos] * att;
        if (nch < 2) hr = hl;
        if (++pos >= frame) { pos = 0; att *= 0.8f; }
        if (remain > 0) --remain;
        l += (hl - l) * g;
        r += (hr - r) * g;
    }
};
} // namespace detail

//==============================================================================
class Engine
{
public:
    static constexpr int kSub = 64;

    Engine() : os (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true) {}

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        os.initProcessing ((size_t) kSub);
        os.reset();
        latency = (int) std::round (os.getLatencyInSamples());
        for (auto& d : dryDelay) d.assign (16, 0.0f);
        dryPos = 0;
        for (auto& b : combBuf) b.assign ((size_t) kComb, 0.0f);
        for (auto& b : echoBuf) b.assign ((size_t) kEcho, 0.0f);

        const double tc = 1.0 / sr;
        envAtt  = (float) std::exp (-tc / 0.003);
        envRel1 = (float) std::exp (-tc / 0.060);
        envRel2 = (float) std::exp (-tc / 0.600);
        sigAtt  = (float) std::exp (-tc / 0.002);
        sigRel  = (float) std::exp (-tc / 0.080);
        plc.prepare (sr);
        snap = true;
        resetWet();
        rng[0] = 0x9E3779B9u;  rng[1] = 0x85EBCA6Bu;  humPhase = 0.0;
    }

    int getLatency() const noexcept { return latency; }
    float getGainReductionDb() const noexcept { return grDb; }
    float getSignalEnv() const noexcept { return sigNorm; }

    void setParams (const Params& p)
    {
        params = p;
        tgt = computeTargets (p, sr);
        nch = p.mono ? 1 : 2;
        humHz = p.hum60 ? 60.0 : 50.0;
    }

    void process (float* l, float* r, int n)
    {
        for (int i = 0; i < n; i += kSub)
            processSub (l + i, r + i, std::min (kSub, n - i));
    }

private:
    void resetWet()
    {
        for (int c = 0; c < 2; ++c)
        {
            for (auto& b : hpF[c]) b.reset();
            for (auto& b : lpF[c]) b.reset();
            pk1[c].reset(); pk2[c].reset(); shelf[c].reset();
            hissLP[c].reset(); hissHP[c].reset(); carbLP[c].reset(); carbHP[c].reset();
            crackleBP[c].reset(); clickBP[c].reset();
            codec[c].reset();
            drv[c].reset(); sat2[c].reset();
            burst[c] = 0.0f; burstDecay[c] = 0.9f;
            clickPhase[c] = 0.0f; clickEnv[c] = 0.0f; clickDecay[c] = 0.9f; clickFreq[c] = 3500.0f;
            wn1[c].reset(); wn2[c].reset(); rumLP[c].reset();
            std::fill (combBuf[c].begin(), combBuf[c].end(), 0.0f);
            std::fill (echoBuf[c].begin(), echoBuf[c].end(), 0.0f);
        }
        combW = echoW = 0;  fadeVal = fadeTarget = 0.0f;  fadeCount = 0;  dipEnv = 0.0f;
        gateG = 1.0f;  gateEnv = 0.0f;  gateHold = 0;  gateOpen = false;  gateBurstEnv = 0.0f;
        e1 = e2 = 0.0f; sigEnv = 0.0f; sigNorm = 0.0f;
        plc.reset();
        os.reset();
        wetWasIdle = false;
    }

    static constexpr float kRef = 0.25f;

    template <typename F> void forEachField (Targets& a, const Targets& b, F&& f)
    {
#define X(n) f (a.n, b.n);
        NAVI_TARGET_FIELDS (X)
#undef X
    }

    void updateSmoothing (int m)
    {
        if (snap)
        {
            cur = tgt;
            prevMix = std::cos (cur.mix * (float) kPi * 0.5f);
            prevWet = std::sin (cur.mix * (float) kPi * 0.5f);
            prevOut = cur.outGain;
            snap = false;
        }
        else
        {
            const float a = 1.0f - std::exp (-(float) m / (float) (sr * 0.06));
            forEachField (cur, tgt, [a] (float& c, float t) { c += (t - c) * a; });
            cur.mix = tgt.mix;  cur.outGain = tgt.outGain;
        }
        cur.codecRate = tgt.codecRate;  cur.kind = tgt.kind;  cur.resample = tgt.resample;
        cur.codecRatio = tgt.resample ? (float) (cur.codecRate / sr) : 0.0f;
    }

    void updateCoefs()
    {
        using namespace design;
        for (int k = 0; k < 2; ++k)
        {
            const auto c = highpass (sr, cur.hp, butterQ (4, k));
            for (int ch = 0; ch < 2; ++ch) hpF[ch][(size_t) k].c = c;
        }
        for (int k = 0; k < 3; ++k)
        {
            const auto c = lowpass (sr, cur.lp, butterQ (6, k));
            for (int ch = 0; ch < 2; ++ch) lpF[ch][(size_t) k].c = c;
        }
        const auto c1 = peaking (sr, cur.b1f, cur.b1g, std::max (0.3f, cur.b1q));
        const auto c2 = peaking (sr, cur.b2f, cur.b2g, std::max (0.3f, cur.b2q));
        const auto cs = highShelf (sr, cur.shF, cur.shG);
        for (int ch = 0; ch < 2; ++ch) { pk1[ch].c = c1; pk2[ch].c = c2; shelf[ch].c = cs; }

        const double cutoff = detail::kCodecCut * (double) cur.codecRate;
        for (int k = 0; k < 3; ++k)
        {
            const auto c = lowpass (sr, cutoff, butterQ (6, k));
            for (int ch = 0; ch < 2; ++ch) codec[ch].aa[k].c = c;
        }
        for (int k = 0; k < 2; ++k)
        {
            const auto c = lowpass (sr, cutoff, butterQ (4, k));
            for (int ch = 0; ch < 2; ++ch) codec[ch].rc[k].c = c;
        }
        const auto hl = lowpass (sr, cur.hissCut, 0.7071), hh = highpass (sr, 150.0, 0.7071);
        const auto cl = lowpass (sr, 1800.0, 0.7071), ch2 = highpass (sr, 250.0, 0.7071);
        const auto cbp = bandpass (sr, 2400.0, 0.85);
        const auto kbp = highpass (sr, 600.0, 0.7071);
        for (int ch = 0; ch < 2; ++ch)
        {
            hissLP[ch].c = hl; hissHP[ch].c = hh;
            carbLP[ch].c = cl; carbHP[ch].c = ch2;
            crackleBP[ch].c = cbp; clickBP[ch].c = kbp;
        }
        const auto rl = lowpass (sr, 140.0, 0.7071);
        for (int ch = 0; ch < 2; ++ch) rumLP[ch].c = rl;
        rumNorm  = std::sqrt (0.5f * (float) sr / 140.0f) * 1.4f;
        hissNorm = std::sqrt (0.5f * (float) sr / std::max (cur.hissCut, 500.0f)) * 1.73f;
        carbNorm = std::sqrt (0.5f * (float) sr / 1800.0f) * 1.73f;
    }

    void processSub (float* l, float* r, int m)
    {
        updateSmoothing (m);

        const float wetT = std::sin (cur.mix * (float) kPi * 0.5f), dryT = std::cos (cur.mix * (float) kPi * 0.5f);
        const bool idle = tgt.mix < 1.0e-5f && prevWet < 1.0e-5f;

        float dry[2][kSub];
        for (int i = 0; i < m; ++i)
        {
            const int wp = dryPos & 15, rp = (dryPos - latency) & 15;
            dryDelay[0][(size_t) wp] = l[i];  dryDelay[1][(size_t) wp] = r[i];
            dry[0][i] = dryDelay[0][(size_t) rp];  dry[1][i] = dryDelay[1][(size_t) rp];
            ++dryPos;
        }

        if (idle)
        {
            for (int i = 0; i < m; ++i) { l[i] = dry[0][i]; r[i] = dry[1][i]; }
            wetWasIdle = true;
            prevMix = 1.0f;  prevWet = 0.0f;
            prevOut = cur.outGain;
            return;
        }
        if (wetWasIdle) { resetWet(); prevWet = 0.0f; }

        updateCoefs();

        float wet[2][kSub];

        // ---- mono fold & dual-release AGC compressor -------------------------------------------
        const float sq = std::clamp (cur.sqz, 0.0f, 1.0f);
        const float thr = -6.0f - 24.0f * sq, ratio = 1.0f + 9.0f * sq, knee = 6.0f;
        const float makeup = 0.5f * (-thr) * (1.0f - 1.0f / ratio);
        const float slope = 1.0f / ratio - 1.0f;
        float minGain = 0.0f;

        for (int i = 0; i < m; ++i)
        {
            float a = l[i], b = r[i];
            if (nch == 1) a = b = 0.5f * (a + b);

            const float det = std::max (std::abs (a), std::abs (b));
            e1 = det > e1 ? envAtt * e1 + (1 - envAtt) * det : envRel1 * e1 + (1 - envRel1) * det;
            e2 = det > e2 ? envAtt * e2 + (1 - envAtt) * det : envRel2 * e2 + (1 - envRel2) * det;
            const float env = 0.6f * e1 + 0.4f * e2;
            const float L = 20.0f * std::log10 (env + 1.0e-9f), over = L - thr;
            float gr;
            if (sq < 0.002f || 2.0f * over < -knee) gr = 0.0f;
            else if (2.0f * std::abs (over) <= knee) gr = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
            else gr = slope * over;
            const float gdB = gr + makeup * (sq < 0.002f ? 0.0f : 1.0f);
            const float gl = std::pow (10.0f, gdB * 0.05f);
            minGain = std::min (minGain, gr);
            wet[0][i] = a * gl;  wet[1][i] = b * gl;
        }
        grDb = minGain;

        // ---- 2x oversampled ADAA waveshaper ----------------------------------------------------
        {
            const double d = std::clamp ((double) cur.drive, 0.0, 1.0);
            const double g = 1.0 + 11.0 * std::pow (d, 1.5), h = cur.hard, bias = cur.bias * 0.5 * d;
            const double ref = (double) kRef * g;
            const double post = (double) kRef / std::max (1.0e-3, detail::Shaper::f (ref, h));
            const double dcRef = detail::Shaper::f (bias, h);

            float* chans[2] = { wet[0], wet[1] };
            juce::dsp::AudioBlock<float> blk (chans, 2, (size_t) m);
            auto up = os.processSamplesUp (blk);
            const size_t nu = up.getNumSamples();
            for (int c = 0; c < nch; ++c)
            {
                auto* x = up.getChannelPointer ((size_t) c);
                for (size_t i = 0; i < nu; ++i)
                    x[i] = drv[c].process (x[i], g, bias, h, post, dcRef);
            }
            os.processSamplesDown (blk);
        }

        // ---- line band, codec, noise (click & crackle), cabinet --------------------------------
        const float dBoost = std::clamp (cur.drive, 0.0f, 1.0f);
        const double g2 = 1.0 + 2.5 * dBoost * dBoost, h2 = cur.hard;
        const double post2 = (double) kRef / std::max (1.0e-3, detail::Shaper::f ((double) kRef * g2, h2));
        const float wetG0 = prevWet, wetG1 = wetT, dryG0 = prevMix, dryG1 = dryT;
        const float outG0 = prevOut, outG1 = cur.outGain;
        const float humPhaseInc = (float) (humHz / sr);
        const bool  humOn = cur.hum > 1.0e-5f;
        const float plcProb = cur.glitch;
        static constexpr float humAmp[8] = { 1.0f, 0.7f, 0.5f, 0.35f, 0.25f, 0.15f, 0.1f, 0.08f };
        const float sigA = sigAtt, sigR = sigRel;
        const float crackleP = cur.crackleRate / (float) sr;
        const float crackleAmp = cur.crackleAmp;
        const float clickP = cur.clickRate / (float) sr;
        const float clickAmp = cur.clickAmp;

        const bool combOn = cur.combMix > 1.0e-3f, echoOn = cur.echo > 1.0e-3f, wateryOn = cur.watery > 1.0e-3f;
        const int dComb = std::clamp ((int) std::lround ((double) cur.combMs * 0.001 * sr), 1, kComb - 1);
        const int dEcho = std::clamp ((int) std::lround ((double) cur.echoMs * 0.001 * sr), 1, kEcho - 1);
        if (wateryOn)
        {
            wnCount -= m;
            if (wnCount <= 0)
            {
                wnCount = (int) (0.06 * sr * (0.5f + detail::uni (rng[0])));
                wnT1 = 700.0f + 2300.0f * detail::uni (rng[0]);  wnT2 = 1500.0f + 3200.0f * detail::uni (rng[0]);
            }
            wnF1 += (wnT1 - wnF1) * 0.10f;  wnF2 += (wnT2 - wnF2) * 0.07f;
            const auto n1 = design::peaking (sr, wnF1, -cur.watery * 13.0, 2.5), n2 = design::peaking (sr, wnF2, -cur.watery * 11.0, 3.0);
            for (int ch = 0; ch < 2; ++ch) { wn1[ch].c = n1; wn2[ch].c = n2; }
        }
        const float fadeA = 1.0f - std::exp (-1.0f / (float) (sr * 0.30 / std::max (0.05f, cur.fadeHz)));
        const float gateThrLin = std::pow (10.0f, cur.gateThr * 0.05f);
        const float gateA = 1.0f - std::exp (-1.0f / (float) (sr * 0.012)), gateBurstDecay = std::exp (-1.0f / (float) (sr * 0.028));
        const bool gateOn = cur.gate > 1.0e-3f;
        const float gateRel = std::exp (-1.0f / (float) (sr * 0.025));
        const float buzzInc = (float) (217.0 / sr), whInc = (float) ((double) cur.whistleHz / sr);

        for (int i = 0; i < m; ++i)
        {
            const float f = (float) (i + 1) / (float) m;

            float hum = 0.0f;
            if (humOn)
            {
                humPhase += humPhaseInc;  if (humPhase >= 1.0) humPhase -= 1.0;
                for (int k = 0; k < 8; ++k) hum += humAmp[k] * std::sin ((float) (2.0 * kPi * (double) (k + 1) * humPhase));
                hum *= cur.hum * 0.45f;
            }

            float v[2] = { wet[0][i], wet[1][i] };
            for (int c = 0; c < nch; ++c)
            {
                float x = v[c];
                for (auto& bq : hpF[c]) x = bq.process (x);
                for (auto& bq : lpF[c]) x = bq.process (x);

                x += (codec[c].process (x, cur, rng[c]) - x) * cur.codecWet;
                v[c] = x;
            }
            if (nch == 1) v[1] = v[0];
            plc.process (v[0], v[1], nch, plcProb);

            const float lvl = std::max (std::abs (v[0]), std::abs (v[1]));
            sigEnv = lvl > sigEnv ? sigA * sigEnv + (1 - sigA) * lvl : sigR * sigEnv + (1 - sigR) * lvl;
            sigNorm = std::min (1.0f, sigEnv * 8.0f);
            const float duckG = 1.0f - cur.duck * sigNorm;

            float gainFx = 1.0f, addFx = 0.0f, burstFx = 0.0f;
            if (cur.fade > 1.0e-4f)
            {
                if (--fadeCount <= 0)
                {
                    fadeCount = (int) (sr / std::max (0.05f, cur.fadeHz) * (0.5f + detail::uni (rng[0])));
                    fadeTarget = detail::uni (rng[0]);
                }
                fadeVal += (fadeTarget - fadeVal) * fadeA;
                gainFx *= 1.0f - cur.fade * fadeVal;
            }
            if (cur.dip > 1.0e-4f)
            {
                if (detail::uni (rng[0]) < cur.dipRate / (float) sr)
                {
                    dipEnv = 1.0f;
                    dipDecay = (float) std::exp (-1.0 / ((0.03 + 0.14 * (double) detail::uni (rng[0])) * sr));
                }
                dipEnv *= dipDecay;
                gainFx *= 1.0f - cur.dip * dipEnv;
            }
            if (gateOn)
            {
                gateEnv = lvl > gateEnv ? lvl : gateRel * gateEnv + (1.0f - gateRel) * lvl;
                if (gateEnv > gateThrLin * (gateOpen ? 0.6f : 1.0f)) gateHold = (int) (0.08 * sr); else if (gateHold > 0) --gateHold;
                const bool open = gateHold > 0;
                if (open != gateOpen) { gateOpen = open; gateBurstEnv = 1.0f; }
                gateG += ((open ? 1.0f : 1.0f - cur.gate * 0.97f) - gateG) * gateA;
                gainFx *= gateG;
                gateBurstEnv *= gateBurstDecay;
                burstFx = cur.gateBurst * 0.10f * gateBurstEnv;
            }
            if (cur.whistle > 1.0e-4f)
            {
                whPhase += whInc * (1.0f + 0.04f * (fadeVal - 0.5f));  if (whPhase >= 1.0f) whPhase -= 1.0f;
                addFx += cur.whistle * 0.014f * (0.35f + 0.65f * (1.0f - gainFx)) * std::sin (6.2831853f * whPhase) * (0.4f + 0.6f * (1.0f - sigNorm));
            }
            if (cur.buzz > 1.0e-4f)
            {
                buzzPhase += buzzInc;  if (buzzPhase >= 1.0f) buzzPhase -= 1.0f;
                float b = 0.0f;
                for (int k = 1; k <= 6; ++k) b += std::sin (6.2831853f * (float) k * buzzPhase) / (float) k;
                addFx += cur.buzz * 0.007f * (0.10f + sigNorm) * b;
            }

            for (int c = 0; c < nch; ++c)
            {
                float x = v[c];
                if (combOn)
                {
                    auto& cb = combBuf[c];
                    const float d = cb[(size_t) ((combW - dComb) & (kComb - 1))];
                    cb[(size_t) (combW & (kComb - 1))] = x + d * cur.combFb;
                    x += d * cur.combMix;
                }
                if (echoOn)
                {
                    auto& eb = echoBuf[c];
                    const float d = eb[(size_t) ((echoW - dEcho) & (kEcho - 1))];
                    eb[(size_t) (echoW & (kEcho - 1))] = x + d * 0.38f;
                    x += d * cur.echo;
                }
                if (wateryOn) x = wn2[c].process (wn1[c].process (x));
                v[c] = x * gainFx;
            }
            if (nch == 1) v[1] = v[0];
            ++combW;  ++echoW;

            const float outG = outG0 + (outG1 - outG0) * f;
            const float wG = wetG0 + (wetG1 - wetG0) * f, dG = dryG0 + (dryG1 - dryG0) * f;
            for (int c = 0; c < nch; ++c)
            {
                float x = v[c];
                auto& rg = rng[c];

                // analog line noise floor (scaled by Crackle)
                float nz = detail::white (rg);
                nz = hissHP[c].process (hissLP[c].process (nz)) * hissNorm * cur.hiss;
                x += (nz + hum) * duckG * gateG;
                x += addFx;
                if (cur.rumble > 1.0e-4f) x += rumLP[c].process (detail::white (rg)) * rumNorm * cur.rumble * 0.018f * gainFx;
                if (burstFx > 1.0e-5f) x += burstFx * detail::white (rg);
                if (cur.carbon > 1.0e-5f)
                    x += carbHP[c].process (carbLP[c].process (detail::white (rg))) * carbNorm * cur.carbon * sigNorm;

                // Crackle (噼啪声): band-shaped Poisson static bursts + micro-pops
                if (crackleP > 0.0f && detail::uni (rg) < crackleP)
                {
                    burst[c] = std::max (burst[c], 0.05f + 0.38f * detail::uni (rg));
                    burstDecay[c] = (float) std::exp (-1.0 / ((0.00025 + 0.0022 * (double) detail::uni (rg)) * sr));
                }
                if (burst[c] > 1.0e-4f)
                {
                    const float crkSig = crackleBP[c].process (detail::white (rg)) * 1.8f + 0.35f * detail::white (rg);
                    x += burst[c] * crackleAmp * crkSig;
                    burst[c] *= burstDecay[c];
                }

                // Click: crisp DC-free damped impulse clicks (switch / soundcard / relay transients)
                if (clickP > 0.0f && detail::uni (rg) < clickP)
                {
                    clickEnv[c]   = 0.14f + 0.48f * detail::uni (rg);
                    clickFreq[c]  = 1800.0f + 4200.0f * detail::uni (rg);
                    clickPhase[c] = 0.0f;
                    clickDecay[c] = (float) std::exp (-1.0 / ((0.00018 + 0.00075 * (double) detail::uni (rg)) * sr));
                }
                if (clickEnv[c] > 1.0e-4f)
                {
                    clickPhase[c] += clickFreq[c] / (float) sr;
                    if (clickPhase[c] >= 1.0f) clickPhase[c] -= 1.0f;
                    const float imp = std::sin (6.2831853f * clickPhase[c]) * clickEnv[c];
                    x += clickBP[c].process (imp) * clickAmp;
                    clickEnv[c] *= clickDecay[c];
                }

                // receiver / cabinet
                x = shelf[c].process (pk2[c].process (pk1[c].process (x)));
                x = sat2[c].process (x, g2, 0.0, h2, post2, 0.0);
                x *= outG;

                wet[c][i] = x;
            }
            if (nch == 1) wet[1][i] = wet[0][i];

            for (int c = 0; c < 2; ++c)
            {
                float y = wG * wet[c][i] + dG * dry[c][i];
                if (! std::isfinite (y)) y = 0.0f;
                (c == 0 ? l : r)[i] = y;
            }
        }
        prevMix = dryT;  prevWet = wetT;  prevOut = outG1;
    }

    double sr = 48000.0, humHz = 50.0, humPhase = 0.0;
    int nch = 1, latency = 0, dryPos = 0;
    bool snap = true, wetWasIdle = false;
    Params params;
    Targets tgt, cur;
    float prevMix = 1.0f, prevWet = 1.0f, prevOut = 1.0f;
    float grDb = 0.0f, sigEnv = 0.0f, sigNorm = 0.0f;
    float envAtt = 0, envRel1 = 0, envRel2 = 0, sigAtt = 0, sigRel = 0, e1 = 0, e2 = 0;
    float hissNorm = 1.0f, carbNorm = 1.0f, rumNorm = 1.0f;

    static constexpr int kComb = 2048, kEcho = 32768;
    std::array<std::vector<float>, 2> combBuf, echoBuf;
    int combW = 0, echoW = 0, fadeCount = 0, gateHold = 0, wnCount = 0;
    float fadeVal = 0.0f, fadeTarget = 0.0f, dipEnv = 0.0f, dipDecay = 0.99f, gateG = 1.0f, gateBurstEnv = 0.0f, gateEnv = 0.0f;
    float whPhase = 0.0f, buzzPhase = 0.0f, wnF1 = 1200.0f, wnF2 = 2200.0f, wnT1 = 1200.0f, wnT2 = 2200.0f;
    bool gateOpen = false;
    std::array<Biquad, 2> wn1, wn2, rumLP;

    std::array<std::vector<float>, 2> dryDelay;
    juce::dsp::Oversampling<float> os;
    std::array<std::array<Biquad, 2>, 2> hpF;
    std::array<std::array<Biquad, 3>, 2> lpF;
    std::array<Biquad, 2> pk1, pk2, shelf, hissLP, hissHP, carbLP, carbHP, crackleBP, clickBP;
    std::array<detail::Codec, 2> codec;
    std::array<detail::Shaper, 2> drv, sat2;
    detail::Plc plc;
    std::array<uint32_t, 2> rng { 0x9E3779B9u, 0x85EBCA6Bu };
    std::array<float, 2> burst { 0.0f, 0.0f }, burstDecay { 0.9f, 0.9f };
    std::array<float, 2> clickPhase { 0.0f, 0.0f }, clickEnv { 0.0f, 0.0f }, clickDecay { 0.9f, 0.9f }, clickFreq { 3500.0f, 3500.0f };
};
} // namespace navi
