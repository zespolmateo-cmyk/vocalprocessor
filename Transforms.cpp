#include "Transforms.h"
#include "DSPUtils.h"

namespace mvp
{
namespace
{
struct TailSpec
{
    double seconds = 2.0;
    double t60 = 2.0;
    double predelay = 0.0;
    double lpStart = 12000.0, lpEnd = 3000.0;  // brightness at the start / end of the tail
    double hp = 60.0;
    int earlyCount = 8;
    double earlySpread = 0.05;
    double earlyGain = 0.5;
    double fadeInTime = 0.002;                 // slow attack = swell
};

// Decaying, progressively darker stereo noise (diffuse reverb tail)
void addTail (juce::AudioBuffer<float>& ir, double sr, const TailSpec& t, juce::Random& rng, float gain = 1.0f)
{
    const int n = ir.getNumSamples();
    const int pre = (int) (t.predelay * sr);
    const double decayPerSample = std::log (0.001) / (t.t60 * sr);

    for (int ch = 0; ch < 2; ++ch)
    {
        float* d = ir.getWritePointer (ch);
        SVF lp, hp;
        hp.set (sr, t.hp, 0.707);
        float lpv, bpv, hpv, l2, b2, h2;

        for (int i = pre; i < n; ++i)
        {
            const int k = i - pre;
            if ((k & 31) == 0)
            {
                const double frac = juce::jmin (1.0, (double) k / (t.t60 * sr));
                lp.set (sr, t.lpStart * std::pow (t.lpEnd / t.lpStart, frac), 0.707);
            }
            const float x = rng.nextFloat() * 2.0f - 1.0f;
            lp.process (x, 0, lpv, bpv, hpv);
            hp.process (lpv, 0, l2, b2, h2);
            const double env = std::exp (decayPerSample * k) * juce::jmin (1.0, k / juce::jmax (1.0, t.fadeInTime * sr));
            d[i] += gain * (float) (h2 * env);
        }

        // early reflections
        for (int e = 0; e < t.earlyCount; ++e)
        {
            const int pos = pre + (int) ((0.003 + rng.nextDouble() * t.earlySpread) * sr);
            if (pos < n)
                d[pos] += gain * (float) (t.earlyGain * (rng.nextDouble() * 2.0 - 1.0) * std::exp (decayPerSample * (pos - pre)) * 8.0);
        }
    }
}

struct Mode { double freq, decay, gain; };

// Sum of exponentially decaying sinusoids (resonant body)
void addModes (juce::AudioBuffer<float>& ir, double sr, const std::vector<Mode>& modes, juce::Random& rng)
{
    const int n = ir.getNumSamples();
    for (int ch = 0; ch < 2; ++ch)
    {
        float* d = ir.getWritePointer (ch);
        for (const auto& m : modes)
        {
            if (m.freq >= sr * 0.45) continue;
            const double w = 2.0 * kPiD * m.freq * (1.0 + (ch == 0 ? -0.002 : 0.002)) / sr;
            const double ph = rng.nextDouble() * 6.28;
            const double dec = std::log (0.001) / (m.decay * sr);
            for (int i = 0; i < n; ++i)
            {
                const double env = std::exp (dec * i);
                if (env < 1.0e-5) break;
                d[i] += (float) (m.gain * env * std::sin (w * i + ph));
            }
        }
    }
}

// Windowed-sinc band-pass FIR placed at the start of the IR
void addBandpassFIR (juce::AudioBuffer<float>& ir, double sr, double lo, double hi, int taps, float gain = 1.0f)
{
    const int mid = taps / 2;
    for (int ch = 0; ch < 2; ++ch)
    {
        float* d = ir.getWritePointer (ch);
        for (int i = 0; i < taps && i < ir.getNumSamples(); ++i)
        {
            const int k = i - mid;
            auto sinc = [&] (double fc)
            {
                const double wc = 2.0 * kPiD * fc / sr;
                return k == 0 ? wc / kPiD : std::sin (wc * k) / (kPiD * k);
            };
            const double h = sinc (hi) - sinc (lo);
            const double win = 0.42 - 0.5 * std::cos (2.0 * kPiD * i / (taps - 1)) + 0.08 * std::cos (4.0 * kPiD * i / (taps - 1));
            d[i] += gain * (float) (h * win);
        }
    }
}

void normaliseEnergy (juce::AudioBuffer<float>& ir)
{
    for (int ch = 0; ch < ir.getNumChannels(); ++ch)
    {
        const float* d = ir.getReadPointer (ch);
        double e = 0.0;
        for (int i = 0; i < ir.getNumSamples(); ++i) e += (double) d[i] * d[i];
        if (e > 1.0e-12)
            ir.applyGain (ch, 0, ir.getNumSamples(), (float) (1.0 / std::sqrt (e)));
    }
}

void applyFilter (juce::AudioBuffer<float>& ir, const BiquadCoeffs& c)
{
    Biquad b;
    b.c = c;
    for (int ch = 0; ch < ir.getNumChannels(); ++ch)
    {
        float* d = ir.getWritePointer (ch);
        for (int i = 0; i < ir.getNumSamples(); ++i) d[i] = b.process (d[i], ch);
    }
}
} // namespace

juce::AudioBuffer<float> makeTransformIR (int index, double sr)
{
    juce::Random rng (1000 + index);
    auto make = [sr] (double seconds)
    {
        juce::AudioBuffer<float> b (2, juce::jmax (1, (int) (seconds * sr)));
        b.clear();
        return b;
    };

    juce::AudioBuffer<float> ir;

    switch (index)
    {
        default:
        case 0: // Clean
            ir = make (0.001);
            ir.setSample (0, 0, 1.0f);
            ir.setSample (1, 0, 1.0f);
            return ir;

        case 1: // Cathedral
        {
            ir = make (6.0);
            TailSpec t; t.seconds = 6.0; t.t60 = 5.5; t.predelay = 0.045; t.lpStart = 9000; t.lpEnd = 1800; t.hp = 70;
            t.earlyCount = 14; t.earlySpread = 0.12; t.earlyGain = 0.35; t.fadeInTime = 0.06;
            addTail (ir, sr, t, rng);
            break;
        }
        case 2: // Chamber
        {
            ir = make (1.8);
            TailSpec t; t.t60 = 1.4; t.predelay = 0.008; t.lpStart = 12000; t.lpEnd = 4500; t.hp = 90;
            t.earlyCount = 10; t.earlySpread = 0.03; t.earlyGain = 0.6;
            addTail (ir, sr, t, rng);
            break;
        }
        case 3: // Hall
        {
            ir = make (3.6);
            TailSpec t; t.t60 = 3.0; t.predelay = 0.025; t.lpStart = 10000; t.lpEnd = 2600; t.hp = 60;
            t.earlyCount = 12; t.earlySpread = 0.07; t.earlyGain = 0.45; t.fadeInTime = 0.02;
            addTail (ir, sr, t, rng);
            break;
        }
        case 4: // Plate
        {
            ir = make (2.6);
            TailSpec t; t.t60 = 2.2; t.predelay = 0.0; t.lpStart = 15000; t.lpEnd = 7000; t.hp = 220;
            t.earlyCount = 0;
            addTail (ir, sr, t, rng);
            break;
        }
        case 5: // Spring - dispersive chirps repeating every ~33 ms
        {
            ir = make (2.4);
            for (int ch = 0; ch < 2; ++ch)
            {
                float* d = ir.getWritePointer (ch);
                const double period = (ch == 0 ? 0.033 : 0.037);
                for (int rep = 0; rep < 60; ++rep)
                {
                    const int start = (int) (rep * period * sr);
                    const double amp = std::pow (0.86, rep);
                    const int len = (int) (0.028 * sr);
                    double ph = 0.0;
                    for (int i = 0; i < len && start + i < ir.getNumSamples(); ++i)
                    {
                        const double x = (double) i / len;
                        const double f = 4500.0 * std::pow (180.0 / 4500.0, x);   // downward sweep
                        ph += 2.0 * kPiD * f / sr;
                        const double win = std::sin (kPiD * x);
                        d[start + i] += (float) (amp * win * std::sin (ph) * 0.4);
                    }
                }
            }
            TailSpec t; t.t60 = 1.8; t.lpStart = 5000; t.lpEnd = 2000; t.hp = 150; t.earlyCount = 0;
            addTail (ir, sr, t, rng, 0.35f);
            break;
        }
        case 6: // Cave - dark, long, with discrete echoes
        {
            ir = make (4.6);
            TailSpec t; t.t60 = 4.0; t.predelay = 0.03; t.lpStart = 4000; t.lpEnd = 900; t.hp = 50;
            t.earlyCount = 6; t.earlySpread = 0.05; t.fadeInTime = 0.04;
            addTail (ir, sr, t, rng);
            for (int ch = 0; ch < 2; ++ch)
            {
                const double echoes[] { 0.12, 0.26, 0.41 };
                for (int e = 0; e < 3; ++e)
                {
                    const int pos = (int) ((echoes[e] + (ch == 0 ? 0.0 : 0.013)) * sr);
                    ir.addSample (ch, pos, (float) (0.5 * std::pow (0.55, e) * 20.0 / std::sqrt (sr / 1000.0)));
                }
            }
            applyFilter (ir, biq::lowpass (sr, 3200.0, 0.7));
            break;
        }
        case 7: // Wood Box
        {
            ir = make (0.5);
            addModes (ir, sr, { { 180, 0.16, 1.0 }, { 340, 0.12, 0.8 }, { 560, 0.10, 0.6 }, { 820, 0.08, 0.5 },
                                { 1250, 0.06, 0.35 }, { 1900, 0.05, 0.25 }, { 2700, 0.04, 0.15 } }, rng);
            TailSpec t; t.t60 = 0.12; t.lpStart = 6000; t.lpEnd = 3000; t.hp = 120; t.earlyCount = 0;
            addTail (ir, sr, t, rng, 0.5f);
            ir.addSample (0, 0, 0.3f); ir.addSample (1, 0, 0.3f);
            break;
        }
        case 8: // Metal Pipe - nearly harmonic partials
        {
            ir = make (2.2);
            std::vector<Mode> m;
            for (int k = 1; k <= 24; ++k)
            {
                const double f = 310.0 * std::pow ((double) k, 1.02);
                m.push_back ({ f, 1.6 / (1.0 + 0.08 * k), 1.0 / std::sqrt ((double) k) });
            }
            addModes (ir, sr, m, rng);
            break;
        }
        case 9: // Glass Bowl
        {
            ir = make (3.2);
            addModes (ir, sr, { { 880, 3.0, 1.0 }, { 2420, 2.4, 0.7 }, { 4600, 1.8, 0.45 }, { 7300, 1.2, 0.3 },
                                { 10100, 0.8, 0.15 } }, rng);
            ir.addSample (0, 0, 0.15f); ir.addSample (1, 0, 0.15f);
            break;
        }
        case 10: // Telephone
        {
            ir = make (0.02);
            addBandpassFIR (ir, sr, 320.0, 3400.0, juce::jmin (ir.getNumSamples(), (int) (0.006 * sr) | 1));
            applyFilter (ir, biq::peak (sr, 1800.0, 1.2, 6.0));
            break;
        }
        case 11: // Old Radio
        {
            ir = make (0.12);
            addBandpassFIR (ir, sr, 450.0, 4200.0, juce::jmin (ir.getNumSamples(), (int) (0.006 * sr) | 1));
            TailSpec t; t.t60 = 0.06; t.predelay = 0.002; t.lpStart = 4000; t.lpEnd = 2500; t.hp = 400; t.earlyCount = 0;
            addTail (ir, sr, t, rng, 0.25f);
            applyFilter (ir, biq::peak (sr, 1500.0, 1.4, 7.0));
            break;
        }
        case 12: // Bottle - Helmholtz resonance
        {
            ir = make (0.9);
            addModes (ir, sr, { { 180, 0.45, 1.0 }, { 2300, 0.25, 0.3 }, { 3900, 0.15, 0.15 } }, rng);
            ir.addSample (0, 0, 0.2f); ir.addSample (1, 0, 0.2f);
            break;
        }
        case 13: // Shimmer Air - bright airy swell
        {
            ir = make (6.5);
            TailSpec t; t.t60 = 6.0; t.predelay = 0.02; t.lpStart = 16000; t.lpEnd = 9000; t.hp = 1400;
            t.earlyCount = 0; t.fadeInTime = 0.35;
            addTail (ir, sr, t, rng);
            break;
        }
        case 14: // Reverse Swell - rising noise that stops abruptly
        {
            ir = make (1.9);
            TailSpec t; t.t60 = 1.6; t.lpStart = 9000; t.lpEnd = 4000; t.hp = 120; t.earlyCount = 0;
            addTail (ir, sr, t, rng);
            for (int ch = 0; ch < 2; ++ch)
            {
                float* d = ir.getWritePointer (ch);
                std::reverse (d, d + ir.getNumSamples());
                const int fade = (int) (0.01 * sr);
                for (int i = 0; i < fade; ++i)
                    d[ir.getNumSamples() - 1 - i] *= (float) i / (float) fade;
            }
            break;
        }
    }

    normaliseEnergy (ir);
    return ir;
}
} // namespace mvp
