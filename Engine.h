#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SampleSource.h"
#include "DSPUtils.h"
#include "Parameters.h"

namespace mvp
{
struct LayerParams
{
    bool on = true;
    float vol = 0.8f;
    int mode = 0;
    float srcBpm = 120.0f;
    bool loop = true;
    float start = 0.0f, end = 1.0f;
    bool ssr = false, aar = false, cloud = false;
    float attack = 0.01f, release = 0.5f;
    float motion1 = 0, motion2 = 0, filter = 0, delaySend = 0, reverbSend = 0.15f, tune = 0;
};

struct EngineParams
{
    LayerParams layer[2];
    int transform = 0;
    float blend = 0.5f, morph = 0.0f;
    int character = 0;
    float drive = 0, bright = 0, smooth = 0, chorus = 0, outputDb = 0;
    float tfWet = 1, tfDry = 0, blendMotion = 0, motionSpeed = 0.25f;
    int delayRate = 2;
    float feedback = 0.35f;
    int revType = 1;
    float revSize = 0.6f, revDamp = 0.4f, velTone = 0.3f;
    double bpm = 120.0;
};

//==============================================================================
// Pitch-independent granular player for one layer of one voice
class GrainPlayer
{
public:
    void start (SampleData* s, const LayerParams& lp, double hostSR, double bpm, int note, float velocity,
                float velTone, juce::int64 seed);
    void noteOff() noexcept;
    void kill() noexcept;
    bool isActive() const noexcept { return active; }
    void render (float* L, float* R, int n, const LayerParams& lp, double bpm) noexcept;
    float getNormPos() const noexcept { return normPos; }
    float getEnv() const noexcept { return env; }

private:
    static constexpr int numGrains = 4;
    struct Grain { double read = 0.0; int age = 0; bool on = false; };

    SampleData::Ptr sample;
    bool active = false, reachedEnd = false, releasePending = false;
    enum class Stage { attack, sustain, release } stage = Stage::attack;
    float env = 0.0f, attackStep = 1.0f, relCoef = 0.999f;
    double sr = 48000.0, tl = 0.0, regionStart = 0.0, regionEnd = 1.0;
    double cloudPos = 0.0, cloudLen = 1000.0;
    Grain grains[numGrains];
    int grainLen = 2048, hop = 1024, hopCount = 0, activeGrains = 2;
    int note = 60;
    float velGain = 1.0f, lpCoef = 1.0f, lpz[2] {};
    float normPos = -1.0f;
    juce::Random rnd;

    void computeRegion (const LayerParams& lp, double bpm) noexcept;
    double speedFor (const LayerParams& lp, double bpm) const noexcept;
    double pitchFor (const LayerParams& lp) const noexcept;
    int lastSlot = -1;
    void spawn (int slot, int age, double speed, double pitch, bool cloud) noexcept;
    void spawnAligned (int slot, double pitch, bool cloud) noexcept;
    double findAligned (double target, double continuation, double pitch) const noexcept;
    inline float monoAt (double pos) const noexcept;
    inline float readCubic (const float* d, int len, double pos) const noexcept;
};

struct Voice
{
    int note = -1;
    bool held = false;
    bool sustained = false;
    juce::uint64 age = 0;
    GrainPlayer p[2];
    bool isActive() const noexcept { return p[0].isActive() || p[1].isActive(); }
};

//==============================================================================
// Per-layer bus processing: Motion 1/2 animated EQs, bipolar filter, volume, sends
class LayerFX
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* L, float* R, float* dL, float* dR, float* rL, float* rR, int n, const LayerParams& lp,
                  double phase1, double phase2, double inc1, double inc2) noexcept;

private:
    double sr = 48000.0;
    Biquad m1, m2;
    SVF filt;
    juce::SmoothedValue<float> vol, filterV, delayS, reverbS, onG;
};

//==============================================================================
// Spectral Blend / Morph of the two layer buses (STFT, Hann, 75 % overlap)
class SpectralMixer
{
public:
    static constexpr int order = 10;
    static constexpr int N = 1 << order;
    static constexpr int hop = N / 4;

    SpectralMixer();
    void reset();
    int getLatency() const noexcept { return N; }
    void process (const float* aL, const float* aR, const float* bL, const float* bR,
                  float* outL, float* outR, int n, float blend, float morph, float blendMotion,
                  double& bmPhase, double bmInc) noexcept;
    float getCurrentBlend() const noexcept { return lastBlend; }

private:
    juce::dsp::FFT fft { order };
    std::vector<float> window;
    std::vector<float> fifo[4];     // aL, aR, bL, bR
    std::vector<float> accum[2];
    std::vector<float> fa, fb, geo;
    int writePos = 0, outPos = 0, hopCounter = 0;
    float comp[2] { 1.0f, 1.0f };
    float lastBlend = 0.5f;

    void processFrame (float blend, float morph) noexcept;
};

//==============================================================================
class StereoDelay
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (const float* inL, const float* inR, float* outL, float* outR, int n, double delaySeconds, float feedback) noexcept;

private:
    double sr = 48000.0;
    DelayLine l, r;
    float current = 1000.0f, dampL = 0, dampR = 0, dampA = 0.5f;
};

class ReverbUnit
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (const float* inL, const float* inR, float* outL, float* outR, int n, int type, float size, float damping) noexcept;

private:
    double sr = 48000.0;
    juce::Reverb reverb;
    DelayLine preL, preR;
    juce::Reverb::Parameters current;
};

//==============================================================================
class CharacterFX
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* L, float* R, int n, int mode) noexcept;

private:
    Biquad f[4][3];
    float weight[4] { 1, 0, 0, 0 };
    float fadeStep = 0.001f;
};

class MasterFX
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* L, float* R, int n, float drive, float bright, float smooth, float chorus) noexcept;

private:
    double sr = 48000.0;
    Biquad hiShelf, loShelf;
    SVF smoothLP;
    DelayLine chL, chR;
    double chPhase = 0.0;
    float lastBright = -1.0f, lastSmooth = -1.0f;
    juce::SmoothedValue<float> driveS, chorusS;
};

//==============================================================================
class Engine
{
public:
    static constexpr int maxVoices = 24;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void setSample (int layer, SampleData::Ptr s) noexcept { current[layer] = std::move (s); }
    void loadTransform (int index);   // message thread
    int getLatency() const noexcept { return mixer.getLatency(); }
    double getSampleRate() const noexcept { return sr; }

    void process (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const EngineParams& p) noexcept;

    // UI feedback
    std::atomic<float> playhead[2] { { -1.0f }, { -1.0f } };
    std::atomic<float> layerLevel[2] { { 0.0f }, { 0.0f } };
    std::atomic<float> outLevel[2] { { 0.0f }, { 0.0f } };
    std::atomic<float> blendNow { 0.5f };

private:
    double sr = 48000.0;
    int blockSize = 512;
    SampleData::Ptr current[2];
    Voice voices[maxVoices];
    juce::uint64 ageCounter = 0;
    juce::Random rng { 12345 };

    juce::AudioBuffer<float> busA, busB, mix, wet, sendD, sendR, fxOut;
    LayerFX layerFx[2];
    SpectralMixer mixer;
    juce::dsp::Convolution conv { juce::dsp::Convolution::NonUniform { 512 } };
    StereoDelay delay;
    ReverbUnit reverb;
    CharacterFX character;
    MasterFX master;
    juce::SmoothedValue<float> wetS, dryS, outS;
    double lfo1 = 0, lfo2 = 0, bmPhase = 0;
    bool prepared = false, sustainPedal = false;

    void handleMidi (const juce::MidiMessage& m, const EngineParams& p) noexcept;
    void noteOn (int note, float vel, const EngineParams& p) noexcept;
    void noteOff (int note) noexcept;
    void renderVoices (int start, int num, const EngineParams& p) noexcept;
    void processChunk (juce::AudioBuffer<float>& out, int offset, int n, const juce::MidiBuffer& midi, const EngineParams& p) noexcept;
};
} // namespace mvp
