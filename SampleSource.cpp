#include "SampleSource.h"
#include "DSPUtils.h"
#include <array>

namespace mvp
{
void SampleData::computePeaks (int bins)
{
    peaks.assign ((size_t) bins, 0.0f);
    const int n = length();
    mono.assign ((size_t) juce::jmax (0, n), 0.0f);
    for (int i = 0; i < n; ++i)
        mono[(size_t) i] = audio.getSample (0, i) + audio.getSample (juce::jmin (1, audio.getNumChannels() - 1), i);
    if (n <= 0) return;

    float globalMax = 0.0f;
    for (int b = 0; b < bins; ++b)
    {
        const int s0 = (int) ((int64_t) b * n / bins);
        const int s1 = juce::jmax (s0 + 1, (int) ((int64_t) (b + 1) * n / bins));
        float m = 0.0f;
        for (int ch = 0; ch < audio.getNumChannels(); ++ch)
        {
            const float* d = audio.getReadPointer (ch);
            for (int i = s0; i < juce::jmin (s1, n); ++i)
                m = juce::jmax (m, std::abs (d[i]));
        }
        peaks[(size_t) b] = m;
        globalMax = juce::jmax (globalMax, m);
    }

    if (globalMax > 0.0f)
        for (auto& p : peaks) p /= globalMax;
}

//==============================================================================
namespace
{
struct Formant { float f, bw, gainDb; };
using Vowel = std::array<Formant, 4>;

const Vowel vA {{ { 800, 80, 0 },  { 1150, 90, -4 },  { 2900, 120, -20 }, { 3900, 130, -28 } }};
const Vowel vE {{ { 400, 70, 0 },  { 1700, 80, -10 }, { 2600, 100, -16 }, { 3300, 120, -24 } }};
const Vowel vI {{ { 270, 60, 0 },  { 2290, 90, -14 }, { 3010, 100, -16 }, { 3500, 120, -24 } }};
const Vowel vO {{ { 450, 70, 0 },  { 800, 80, -9 },   { 2830, 100, -24 }, { 3500, 130, -30 } }};
const Vowel vU {{ { 325, 50, 0 },  { 700, 60, -12 },  { 2530, 170, -30 }, { 3500, 180, -34 } }};
const Vowel vM {{ { 250, 60, 0 },  { 1100, 100, -26 },{ 2300, 140, -32 }, { 3300, 200, -38 } }};

Vowel lerpVowel (const Vowel& a, const Vowel& b, float t)
{
    Vowel r;
    for (size_t i = 0; i < 4; ++i)
        r[i] = { a[i].f + (b[i].f - a[i].f) * t, a[i].bw + (b[i].bw - a[i].bw) * t, a[i].gainDb + (b[i].gainDb - a[i].gainDb) * t };
    return r;
}

inline double polyBlep (double t, double dt)
{
    if (t < dt)       { t /= dt; return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
    return 0.0;
}

struct GlottalVoice
{
    double phase = 0, f0 = 261.63, detune = 1, vibRate = 5, vibDepth = 0.005, vibPhase = 0, drift = 0;
    float panL = 0.7f, panR = 0.7f;

    float next (double sr, juce::Random& r, double pitchMul)
    {
        drift = drift * 0.9995 + (r.nextDouble() * 2.0 - 1.0) * 0.00025;
        drift = juce::jlimit (-0.004, 0.004, drift);
        const double f = f0 * detune * pitchMul * (1.0 + vibDepth * std::sin (vibPhase) + drift);
        vibPhase += 2.0 * kPiD * vibRate / sr;
        const double dt = juce::jlimit (1.0e-5, 0.45, f / sr);
        phase += dt;
        if (phase >= 1.0) phase -= 1.0;
        double saw = 2.0 * phase - 1.0;
        saw -= polyBlep (phase, dt);
        return (float) -saw;
    }
};

struct VoiceSpec
{
    juce::String name;
    double rootMidi = 60.0;
    double seconds  = 8.0;
    int numVoices   = 1;
    float detuneCents = 0.0f;
    float vibDepth  = 0.005f;
    float breath    = 0.02f;
    float stereo    = 0.6f;
    std::function<Vowel (double)> vowelAt;
    std::function<float (double)> ampAt;
    std::function<double (double)> pitchAt;  // semitone offset
    juce::int64 seed = 1;
};

float sustainEnv (double t, double len)
{
    const double in = juce::jmin (1.0, t / 0.18);
    const double out = juce::jmin (1.0, (len - t) / 0.35);
    return (float) (juce::jmax (0.0, juce::jmin (in, out)) * (1.0 + 0.07 * std::sin (2.0 * kPiD * 0.21 * t)));
}

SampleData::Ptr synthesise (const VoiceSpec& s)
{
    constexpr double sr = 48000.0;
    const int n = (int) (s.seconds * sr);

    SampleData::Ptr out = new SampleData();
    out->id = builtinId (s.name);
    out->name = s.name;
    out->sampleRate = sr;
    out->rootNote = s.rootMidi;
    out->audio.setSize (2, n);
    out->audio.clear();

    juce::Random rng (s.seed);
    std::vector<GlottalVoice> voices ((size_t) s.numVoices);
    for (size_t v = 0; v < voices.size(); ++v)
    {
        auto& gv = voices[v];
        gv.f0 = 440.0 * std::pow (2.0, (s.rootMidi - 69.0) / 12.0);
        // symmetric detune around the true pitch (keeps the ensemble in tune)
        const double spread = voices.size() > 1 ? -1.0 + 2.0 * (double) v / (double) (voices.size() - 1) : 0.0;
        gv.detune = std::pow (2.0, spread * s.detuneCents / 1200.0);
        gv.vibRate = 4.6 + rng.nextDouble() * 1.2;
        gv.vibDepth = s.vibDepth * (0.7 + 0.6 * rng.nextDouble());
        gv.vibPhase = rng.nextDouble() * 6.28;
        gv.phase = rng.nextDouble();
        const float pan = voices.size() == 1 ? 0.0f
                                             : s.stereo * (-1.0f + 2.0f * (float) v / (float) (voices.size() - 1));
        gv.panL = std::cos ((pan + 1.0f) * kPi * 0.25f);
        gv.panR = std::sin ((pan + 1.0f) * kPi * 0.25f);
    }

    std::array<Biquad, 4> bank;
    std::array<float, 4> gains {};
    float tilt[2] {};
    const float tiltA = (float) std::exp (-2.0 * kPiD * 1400.0 / sr);
    float* L = out->audio.getWritePointer (0);
    float* R = out->audio.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr;
        if ((i & 63) == 0)
        {
            const Vowel v = s.vowelAt (t);
            for (size_t k = 0; k < 4; ++k)
            {
                bank[k].c = biq::bandpass (sr, v[k].f, v[k].f / juce::jmax (10.0f, v[k].bw));
                gains[k] = dbToGain (v[k].gainDb);
            }
        }

        const double pitchMul = std::pow (2.0, s.pitchAt (t) / 12.0);
        float l = 0.0f, r = 0.0f;
        for (auto& gv : voices)
        {
            const float x = gv.next (sr, rng, pitchMul);
            l += x * gv.panL;
            r += x * gv.panR;
        }

        // glottal spectral tilt
        tilt[0] = l + tiltA * (tilt[0] - l);
        tilt[1] = r + tiltA * (tilt[1] - r);
        l = 0.35f * l + 0.65f * tilt[0];
        r = 0.35f * r + 0.65f * tilt[1];

        // aspiration
        l += (rng.nextFloat() * 2.0f - 1.0f) * s.breath;
        r += (rng.nextFloat() * 2.0f - 1.0f) * s.breath;

        float ol = 0.0f, orr = 0.0f;
        for (size_t k = 0; k < 4; ++k)
        {
            ol  += gains[k] * bank[k].process (l, 0);
            orr += gains[k] * bank[k].process (r, 1);
        }

        const float a = s.ampAt (t);
        L[i] = ol * a;
        R[i] = orr * a;
    }

    const float mag = out->audio.getMagnitude (0, n);
    if (mag > 0.0f) out->audio.applyGain (0.8f / mag);
    out->computePeaks();
    return out;
}
} // namespace

BuiltinLibrary::BuiltinLibrary()
{
    auto still = [] (const Vowel& v) { return [v] (double) { return v; }; };
    auto flat = [] (double) { return 0.0; };

    std::vector<VoiceSpec> specs;

    { VoiceSpec s; s.name = "Choir Aah";  s.numVoices = 6; s.detuneCents = 9; s.vibDepth = 0.004f; s.breath = 0.03f; s.vowelAt = still (vA); s.seed = 11; specs.push_back (s); }
    { VoiceSpec s; s.name = "Choir Ooh";  s.numVoices = 6; s.detuneCents = 8; s.vibDepth = 0.004f; s.breath = 0.02f; s.vowelAt = still (vU); s.seed = 12; specs.push_back (s); }
    { VoiceSpec s; s.name = "Solo Eeh";   s.numVoices = 1; s.vibDepth = 0.011f; s.breath = 0.015f; s.vowelAt = still (vI); s.seed = 13; specs.push_back (s); }
    { VoiceSpec s; s.name = "Hum Mmm";    s.numVoices = 3; s.detuneCents = 5; s.vibDepth = 0.003f; s.breath = 0.005f; s.vowelAt = still (vM); s.seed = 14; specs.push_back (s); }
    { VoiceSpec s; s.name = "Breath Air"; s.numVoices = 0; s.breath = 1.0f;
      s.vowelAt = [] (double t) { return lerpVowel (vA, vO, (float) (0.5 + 0.5 * std::sin (t * 0.9))); }; s.seed = 15; specs.push_back (s); }
    { VoiceSpec s; s.name = "Vowel Drift"; s.numVoices = 4; s.detuneCents = 7; s.vibDepth = 0.005f; s.breath = 0.025f; s.seed = 16;
      s.vowelAt = [] (double t)
      {
          static const Vowel seq[] { vA, vO, vU, vI, vE, vA };
          const double pos = juce::jlimit (0.0, 4.999, t / 8.0 * 5.0);
          const int i = (int) pos;
          const float f = (float) (pos - i);
          const float sm = f * f * (3.0f - 2.0f * f);
          return lerpVowel (seq[i], seq[i + 1], sm);
      };
      specs.push_back (s); }
    { VoiceSpec s; s.name = "Chant Pulse"; s.numVoices = 1; s.vibDepth = 0.006f; s.breath = 0.02f; s.seed = 17;
      // 120 BPM eighth-note syllables, 4 bars (8 s)
      static const int pitches[16] { 0, 0, 3, 0, 5, 3, 0, -2, 0, 0, 3, 5, 7, 5, 3, 0 };
      static const bool rests[16]  { false, false, false, true, false, false, false, false, false, true, false, false, false, false, false, true };
      s.vowelAt = [] (double t)
      {
          static const Vowel seq[] { vA, vE, vO, vA, vI, vA, vO, vE };
          const int syl = (int) (t / 0.25);
          return seq[syl % 8];
      };
      s.pitchAt = [] (double t) { return (double) pitches[((int) (t / 0.25)) % 16]; };
      s.ampAt = [] (double t)
      {
          const int syl = (int) (t / 0.25);
          if (rests[syl % 16]) return 0.0f;
          const double p = t - syl * 0.25;
          const double atk = juce::jmin (1.0, p / 0.015);
          const double dec = 1.0 - 0.75 * juce::jmin (1.0, p / 0.22);
          const double tail = juce::jmin (1.0, (0.25 - p) / 0.02);
          const float accent = (syl % 4 == 0) ? 1.0f : 0.8f;
          return (float) (atk * dec * juce::jmax (0.0, tail)) * accent;
      };
      specs.push_back (s); }
    { VoiceSpec s; s.name = "Throat Drone"; s.rootMidi = 48.0; s.numVoices = 2; s.detuneCents = 3; s.vibDepth = 0.002f; s.breath = 0.01f; s.seed = 18;
      s.vowelAt = [] (double t)
      {
          const float f2 = 1450.0f + 750.0f * (float) std::sin (2.0 * kPiD * 0.11 * t);
          return Vowel {{ { 500, 90, 0 }, { f2, 28, 2 }, { 2900, 120, -18 }, { 3600, 140, -26 } }};
      };
      specs.push_back (s); }

    for (auto& s : specs)
    {
        if (! s.ampAt)   { const double len = s.seconds; s.ampAt = [len] (double t) { return sustainEnv (t, len); }; }
        if (! s.pitchAt) s.pitchAt = flat;
        items.add (synthesise (s));
    }
}

SampleData::Ptr BuiltinLibrary::find (const juce::String& id) const
{
    for (auto* s : items)
        if (s->id == id) return s;
    return nullptr;
}

//==============================================================================
bool isSupportedAudioFile (const juce::File& f)
{
    return f.existsAsFile() && f.hasFileExtension ("wav;aif;aiff;mp3;flac;ogg");
}

SampleData::Ptr loadSampleFile (const juce::File& f, juce::String& error)
{
    if (! isSupportedAudioFile (f))
    {
        error = "Unsupported file: " + f.getFileName();
        return nullptr;
    }

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr)
    {
        error = "Cannot read: " + f.getFileName();
        return nullptr;
    }

    const auto maxLen = (juce::int64) (reader->sampleRate * 180.0);  // 3 minutes max
    const int len = (int) juce::jmin (reader->lengthInSamples, maxLen);
    if (len < 64)
    {
        error = "File too short: " + f.getFileName();
        return nullptr;
    }

    SampleData::Ptr s = new SampleData();
    s->id = f.getFullPathName();
    s->name = f.getFileNameWithoutExtension();
    s->sampleRate = reader->sampleRate > 0 ? reader->sampleRate : 44100.0;
    s->rootNote = 60.0;
    s->audio.setSize (2, len);
    s->audio.clear();

    if (reader->numChannels >= 2)
        reader->read (&s->audio, 0, len, 0, true, true);
    else
    {
        reader->read (&s->audio, 0, len, 0, true, false);
        s->audio.copyFrom (1, 0, s->audio, 0, 0, len);
    }

    s->computePeaks();
    return s;
}
} // namespace mvp
