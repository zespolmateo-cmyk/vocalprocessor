#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

namespace mvp
{
constexpr double kPiD = 3.14159265358979323846;
constexpr float  kPi  = 3.14159265358979f;

struct BiquadCoeffs
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
};

namespace biq
{
inline double clampF (double sr, double f) { return juce::jlimit (5.0, sr * 0.49, f); }

inline BiquadCoeffs norm (double b0, double b1, double b2, double a0, double a1, double a2)
{
    BiquadCoeffs c;
    c.b0 = (float) (b0 / a0); c.b1 = (float) (b1 / a0); c.b2 = (float) (b2 / a0);
    c.a1 = (float) (a1 / a0); c.a2 = (float) (a2 / a0);
    return c;
}

inline BiquadCoeffs peak (double sr, double f, double q, double gainDb)
{
    f = clampF (sr, f);
    const double A = std::pow (10.0, gainDb / 40.0), w = 2.0 * kPiD * f / sr;
    const double alpha = std::sin (w) / (2.0 * q), cw = std::cos (w);
    return norm (1 + alpha * A, -2 * cw, 1 - alpha * A, 1 + alpha / A, -2 * cw, 1 - alpha / A);
}

inline BiquadCoeffs lowShelf (double sr, double f, double gainDb, double S = 0.8)
{
    f = clampF (sr, f);
    const double A = std::pow (10.0, gainDb / 40.0), w = 2.0 * kPiD * f / sr, cw = std::cos (w);
    const double alpha = std::sin (w) / 2.0 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2);
    const double sA = 2 * std::sqrt (A) * alpha;
    return norm (A * ((A + 1) - (A - 1) * cw + sA), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sA),
                 (A + 1) + (A - 1) * cw + sA, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sA);
}

inline BiquadCoeffs highShelf (double sr, double f, double gainDb, double S = 0.8)
{
    f = clampF (sr, f);
    const double A = std::pow (10.0, gainDb / 40.0), w = 2.0 * kPiD * f / sr, cw = std::cos (w);
    const double alpha = std::sin (w) / 2.0 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2);
    const double sA = 2 * std::sqrt (A) * alpha;
    return norm (A * ((A + 1) + (A - 1) * cw + sA), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sA),
                 (A + 1) - (A - 1) * cw + sA, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sA);
}

inline BiquadCoeffs lowpass (double sr, double f, double q)
{
    f = clampF (sr, f);
    const double w = 2.0 * kPiD * f / sr, alpha = std::sin (w) / (2.0 * q), cw = std::cos (w);
    return norm ((1 - cw) / 2, 1 - cw, (1 - cw) / 2, 1 + alpha, -2 * cw, 1 - alpha);
}

inline BiquadCoeffs highpass (double sr, double f, double q)
{
    f = clampF (sr, f);
    const double w = 2.0 * kPiD * f / sr, alpha = std::sin (w) / (2.0 * q), cw = std::cos (w);
    return norm ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + alpha, -2 * cw, 1 - alpha);
}

// Band-pass with 0 dB peak gain
inline BiquadCoeffs bandpass (double sr, double f, double q)
{
    f = clampF (sr, f);
    const double w = 2.0 * kPiD * f / sr, alpha = std::sin (w) / (2.0 * q), cw = std::cos (w);
    return norm (alpha, 0, -alpha, 1 + alpha, -2 * cw, 1 - alpha);
}
} // namespace biq

// Stereo transposed direct form II biquad
struct Biquad
{
    BiquadCoeffs c;
    float z1[2] {}, z2[2] {};

    void reset() noexcept { z1[0] = z1[1] = z2[0] = z2[1] = 0.0f; }

    inline float process (float x, int ch) noexcept
    {
        const float y = c.b0 * x + z1[ch];
        z1[ch] = c.b1 * x - c.a1 * y + z2[ch];
        z2[ch] = c.b2 * x - c.a2 * y;
        return y;
    }
};

// Stereo TPT state-variable filter (safe to modulate)
struct SVF
{
    float k = 1.414f, a1 = 0, a2 = 0, a3 = 0;
    float ic1[2] {}, ic2[2] {};

    void reset() noexcept { ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.0f; }

    void set (double sr, double fc, double q) noexcept
    {
        fc = juce::jlimit (10.0, sr * 0.45, fc);
        const double g = std::tan (kPiD * fc / sr);
        k = (float) (1.0 / q);
        a1 = (float) (1.0 / (1.0 + g * (g + k)));
        a2 = (float) (g * a1);
        a3 = (float) (g * a2);
    }

    inline void process (float x, int ch, float& lp, float& bp, float& hp) noexcept
    {
        const float v3 = x - ic2[ch];
        const float v1 = a1 * ic1[ch] + a2 * v3;
        const float v2 = ic2[ch] + a2 * ic1[ch] + a3 * v3;
        ic1[ch] = 2.0f * v1 - ic1[ch];
        ic2[ch] = 2.0f * v2 - ic2[ch];
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }

// Simple circular delay line with linear interpolation
struct DelayLine
{
    std::vector<float> buf;
    int w = 0;

    void prepare (int size) { buf.assign ((size_t) juce::jmax (16, size), 0.0f); w = 0; }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }

    inline void push (float x) noexcept
    {
        buf[(size_t) w] = x;
        if (++w >= (int) buf.size()) w = 0;
    }

    // delay in samples (>= 1), measured back from the most recently pushed sample
    inline float read (float delay) const noexcept
    {
        const int size = (int) buf.size();
        delay = juce::jlimit (1.0f, (float) (size - 2), delay);
        float rp = (float) w - delay;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const int i1 = (i0 + 1) % size;
        const float fr = rp - (float) i0;
        return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
    }
};
} // namespace mvp
