#include "Engine.h"
#include "Transforms.h"
#include <array>

namespace mvp
{
namespace
{
constexpr int hannSize = 4096;

const std::array<float, hannSize + 1>& hannTable()
{
    static const std::array<float, hannSize + 1> t = []
    {
        std::array<float, hannSize + 1> a {};
        for (int i = 0; i <= hannSize; ++i)
            a[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * kPi * (float) i / (float) hannSize);
        return a;
    }();
    return t;
}

inline float sanitize (float x) noexcept { return std::isfinite (x) ? x : 0.0f; }
} // namespace

//==============================================================================
// GrainPlayer
//==============================================================================
void GrainPlayer::start (SampleData* s, const LayerParams& lp, double hostSR, double bpm, int n, float velocity,
                         float velTone, juce::int64 seed)
{
    sample = s;
    active = (s != nullptr && s->length() > 64);
    if (! active)
    {
        normPos = -1.0f;
        return;
    }

    sr = hostSR;
    note = n;
    rnd.setSeed (seed);

    // 2 overlapping grains (50 %) for normal playback, 4 (75 %) for denser Cloud textures
    grainLen = juce::jmax (256, (int) (0.07 * sr));
    grainLen -= grainLen % numGrains;
    activeGrains = lp.cloud ? 4 : 2;
    hop = grainLen / activeGrains;
    for (auto& g : grains) g.on = false;

    computeRegion (lp, bpm);
    const double len = regionEnd - regionStart;
    tl = regionStart;
    if (lp.ssr)
        tl += (rnd.nextDouble() * 2.0 - 1.0) * 0.025 * len;   // Sample Start Random: +-2.5 %
    tl = juce::jlimit (0.0, juce::jmax (0.0, regionEnd - 1.0), tl);

    double atk = lp.attack;
    if (lp.aar)
        atk += (rnd.nextDouble() * 2.0 - 1.0) * 0.03;          // Attack Automation Random: +-30 ms
    atk = juce::jmax (0.002, atk);
    attackStep = (float) (1.0 / (atk * sr));
    env = 0.0f;
    stage = Stage::attack;
    reachedEnd = false;
    releasePending = false;

    const float v = juce::jlimit (0.0f, 1.0f, velocity);
    velGain = 0.25f + 0.75f * std::pow (v, 0.8f);
    if (velTone < 0.001f)
        lpCoef = 1.0f;
    else
    {
        const double fc = 20000.0 * (1.0 - velTone) + velTone * (500.0 + 15500.0 * v * v);
        lpCoef = (float) (1.0 - std::exp (-2.0 * kPiD * juce::jmin (fc, sr * 0.45) / sr));
    }
    lpz[0] = lpz[1] = 0.0f;

    cloudLen = juce::jmin ((0.05 + 0.15 * rnd.nextDouble()) * s->sampleRate, juce::jmax (64.0, len));
    cloudPos = tl;

    const double speed = speedFor (lp, bpm), pitch = pitchFor (lp);
    for (int g = 0; g < activeGrains; ++g)
    {
        spawn (g, g * hop, speed, pitch, lp.cloud);
        if (! lp.cloud) grains[g].read = tl;   // all start grains read the same signal -> clean onset
    }
    lastSlot = 0;
    hopCount = hop;
    normPos = (float) (tl / s->length());
}

void GrainPlayer::noteOff() noexcept
{
    if (active && stage != Stage::release)
        releasePending = true;
}

void GrainPlayer::kill() noexcept
{
    active = false;
    sample = nullptr;
    normPos = -1.0f;
    for (auto& g : grains) g.on = false;
}

void GrainPlayer::computeRegion (const LayerParams& lp, double bpm) noexcept
{
    const double len = (double) sample->length();
    double s0 = juce::jlimit (0.0, 1.0, (double) lp.start) * len;
    double e0 = juce::jlimit (0.0, 1.0, (double) lp.end) * len;
    if (e0 < s0) std::swap (s0, e0);

    const double beats = lockBeats (lp.mode);
    if (beats > 0.0)
        e0 = s0 + beats * 60.0 / juce::jmax (20.0, bpm) * sample->sampleRate;   // Length Lock

    const double minLen = 0.01 * sample->sampleRate;
    if (e0 - s0 < minLen) e0 = s0 + minLen;
    e0 = juce::jmin (e0, len - 2.0);
    s0 = juce::jlimit (0.0, juce::jmax (0.0, e0 - 1.0), s0);
    regionStart = s0;
    regionEnd = e0;
}

double GrainPlayer::speedFor (const LayerParams& lp, double bpm) const noexcept
{
    const double base = sample->sampleRate / sr;
    if (lp.mode == 1)   // Speed Sync to host tempo
        return base * juce::jlimit (0.0625, 16.0, bpm / (double) juce::jmax (1.0f, lp.srcBpm));
    return base;
}

double GrainPlayer::pitchFor (const LayerParams& lp) const noexcept
{
    return std::pow (2.0, ((double) note - sample->rootNote + (double) lp.tune) / 12.0) * sample->sampleRate / sr;
}

void GrainPlayer::spawn (int slot, int age, double speed, double pitch, bool cloud) noexcept
{
    auto& g = grains[slot];
    double startPos;
    if (cloud)
        startPos = cloudPos + rnd.nextDouble() * cloudLen;
    else
        startPos = tl - age * speed;
    g.read = startPos + age * pitch;
    g.age = age;
    g.on = true;
}

inline float GrainPlayer::monoAt (double pos) const noexcept
{
    const int i = (int) pos;
    return (pos >= 0.0 && i < (int) sample->mono.size()) ? sample->mono[(size_t) i] : 0.0f;
}

// WSOLA: pick the grain start near the timeline position whose waveform best matches the
// continuation of the previous grain, so overlapping grains stay in phase (clean pitch shifting).
// Two passes: coarse (decimated) search over +-12 ms, then a fine search around the winner.
double GrainPlayer::findAligned (double target, double cont, double pitch) const noexcept
{
    constexpr int maxRef = 128;
    const int lc = juce::jlimit (128, 1024, (int) (0.008 * sr));
    float ref[maxRef];

    const auto buildRef = [&] (int stride)
    {
        int n = 0;
        for (int k = 0; k < lc && n < maxRef; k += stride) ref[n++] = monoAt (cont + k * pitch);
        return n;
    };
    const auto score = [&] (double cand, int nref, int stride)
    {
        double xy = 0.0, yy = 0.0;
        for (int j = 0; j < nref; ++j)
        {
            const float y = monoAt (cand + (double) (j * stride) * pitch);
            xy += (double) ref[j] * y;
            yy += (double) y * y;
        }
        return yy > 1.0e-12 ? xy / std::sqrt (yy) : -1.0e30;
    };

    // coarse
    const int coarseStride = 8;
    int nref = buildRef (coarseStride);
    double e = 0.0;
    for (int j = 0; j < nref; ++j) e += (double) ref[j] * ref[j];
    if (e < 1.0e-9) return target;

    const double maxDelta = 0.012 * sample->sampleRate;
    double best = target, bestScore = score (target, nref, coarseStride);
    for (double d = -maxDelta; d <= maxDelta; d += 4.0)
    {
        const double sc = score (target + d, nref, coarseStride);
        if (sc > bestScore) { bestScore = sc; best = target + d; }
    }

    // fine
    const int fineStride = 4;
    nref = buildRef (fineStride);
    const double coarse = best;
    bestScore = -1.0e30;
    for (double d = -4.0; d <= 4.0; d += 1.0)
    {
        const double sc = score (coarse + d, nref, fineStride);
        if (sc > bestScore) { bestScore = sc; best = coarse + d; }
    }
    return best;
}

void GrainPlayer::spawnAligned (int slot, double pitch, bool cloud) noexcept
{
    auto& g = grains[slot];
    if (cloud)
        g.read = cloudPos + rnd.nextDouble() * cloudLen;
    else if (lastSlot >= 0 && grains[lastSlot].on)
    {
        const double cont = grains[lastSlot].read;
        // when the continuation is already (almost) at the timeline position, just continue
        g.read = std::abs (cont - tl) < 1.0 ? cont : findAligned (tl, cont, pitch);
    }
    else
        g.read = tl;
    g.age = 0;
    g.on = true;
    lastSlot = slot;
}

inline float GrainPlayer::readCubic (const float* d, int len, double pos) const noexcept
{
    const double fl = std::floor (pos);
    const int i1 = (int) fl;
    if (i1 < 1 || i1 >= len - 2)
        return (i1 >= 0 && i1 < len) ? d[i1] : 0.0f;
    const float f = (float) (pos - fl);
    const float xm1 = d[i1 - 1], x0 = d[i1], x1 = d[i1 + 1], x2 = d[i1 + 2];
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

void GrainPlayer::render (float* L, float* R, int n, const LayerParams& lp, double bpm) noexcept
{
    if (! active) return;

    computeRegion (lp, bpm);
    const double speed = speedFor (lp, bpm), pitch = pitchFor (lp);
    const int len = sample->length();
    const float* dl = sample->audio.getReadPointer (0);
    const float* dr = sample->audio.getReadPointer (1);
    const auto& hann = hannTable();
    const float wScale = (float) hannSize / (float) grainLen;

    if (releasePending)
    {
        releasePending = false;
        stage = Stage::release;
        relCoef = (float) std::exp (std::log (1.0e-4) / (juce::jmax (0.01, (double) lp.release) * sr));
    }

    if (! lp.cloud && lp.loop && (tl < regionStart - 1.0 || tl > regionEnd))
        tl = regionStart;

    const double regionLen = juce::jmax (1.0, regionEnd - regionStart);
    cloudLen = juce::jmin (cloudLen, regionLen);
    const int wantGrains = lp.cloud ? 4 : 2;
    if (wantGrains != activeGrains)
    {
        activeGrains = wantGrains;
        hop = grainLen / activeGrains;
        hopCount = juce::jmin (hopCount, hop);
    }
    const float overlapNorm = 2.0f / (float) activeGrains;   // periodic Hann overlap sum = N/2

    for (int i = 0; i < n; ++i)
    {
        if (hopCount <= 0)
        {
            hopCount = hop;
            if (! reachedEnd)
                for (int s = 0; s < numGrains; ++s)
                    if (! grains[s].on) { spawnAligned (s, pitch, lp.cloud); break; }
        }
        --hopCount;

        float sl = 0.0f, sr2 = 0.0f;
        for (auto& g : grains)
        {
            if (! g.on) continue;
            const float w = hann[(size_t) juce::jmin (hannSize, (int) ((float) g.age * wScale))];
            sl  += w * readCubic (dl, len, g.read);
            sr2 += w * readCubic (dr, len, g.read);
            g.read += pitch;
            if (++g.age >= grainLen) g.on = false;
        }

        if (stage == Stage::attack)
        {
            env += attackStep;
            if (env >= 1.0f) { env = 1.0f; stage = Stage::sustain; }
        }
        else if (stage == Stage::release)
        {
            env *= relCoef;
            if (env < 1.0e-4f)
            {
                kill();
                return;
            }
        }

        const float gain = env * velGain * overlapNorm;
        lpz[0] += lpCoef * (sl * gain - lpz[0]);
        lpz[1] += lpCoef * (sr2 * gain - lpz[1]);
        L[i] += lpz[0];
        R[i] += lpz[1];

        if (lp.cloud)
        {
            // drifting micro-loop (50-200 ms window) for granular textures
            cloudPos += speed * 0.12 + (rnd.nextDouble() - 0.5) * speed * 0.6;
            if (cloudPos > regionEnd - cloudLen || cloudPos < regionStart)
                cloudPos = regionStart + rnd.nextDouble() * juce::jmax (0.0, regionLen - cloudLen) * 0.1;
            tl = cloudPos;
        }
        else
        {
            tl += speed;
            if (tl >= regionEnd)
            {
                if (lp.loop)
                    tl = regionStart + std::fmod (tl - regionEnd, regionLen);
                else if (! reachedEnd)
                {
                    reachedEnd = true;
                    if (stage != Stage::release)
                    {
                        stage = Stage::release;
                        relCoef = (float) std::exp (std::log (1.0e-4) / (0.05 * sr));
                    }
                }
            }
        }
    }

    normPos = (float) (tl / (double) len);
}

//==============================================================================
// LayerFX
//==============================================================================
void LayerFX::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto* s : { &vol, &filterV, &delayS, &reverbS, &onG })
        s->reset (sr, 0.03);
    reset();
}

void LayerFX::reset()
{
    m1.reset();
    m2.reset();
    filt.reset();
}

void LayerFX::process (float* L, float* R, float* dL, float* dR, float* rL, float* rR, int n, const LayerParams& lp,
                       double phase1, double phase2, double inc1, double inc2) noexcept
{
    vol.setTargetValue (lp.vol);
    onG.setTargetValue (lp.on ? 1.0f : 0.0f);
    filterV.setTargetValue (lp.filter);
    delayS.setTargetValue (lp.delaySend);
    reverbS.setTargetValue (lp.reverbSend);

    for (int i0 = 0; i0 < n; i0 += 32)
    {
        const int m = juce::jmin (32, n - i0);
        const double ph1 = phase1 + inc1 * i0, ph2 = phase2 + inc2 * i0;
        m1.c = biq::peak (sr, 300.0 * std::pow (2.0, std::sin (ph1)), 1.4, lp.motion1 * 12.0);
        m2.c = biq::peak (sr, 1500.0 * std::pow (2.0, std::sin (ph2)), 1.4, lp.motion2 * 12.0);

        const float fv = filterV.getCurrentValue();
        filterV.skip (m);
        const int fmode = fv < -0.01f ? -1 : (fv > 0.01f ? 1 : 0);
        if (fmode != 0)
            filt.set (sr, filterCutoff (fv), 0.75);

        for (int i = i0; i < i0 + m; ++i)
        {
            float l = m2.process (m1.process (L[i], 0), 0);
            float r = m2.process (m1.process (R[i], 1), 1);

            if (fmode != 0)
            {
                float lp_, bp_, hp_;
                filt.process (l, 0, lp_, bp_, hp_);
                l = fmode < 0 ? lp_ : hp_;
                filt.process (r, 1, lp_, bp_, hp_);
                r = fmode < 0 ? lp_ : hp_;
            }

            const float g = vol.getNextValue() * onG.getNextValue();
            l *= g;
            r *= g;
            L[i] = l;
            R[i] = r;

            const float ds = delayS.getNextValue(), rs = reverbS.getNextValue();
            dL[i] += l * ds;
            dR[i] += r * ds;
            rL[i] += l * rs;
            rR[i] += r * rs;
        }
    }
}

//==============================================================================
// SpectralMixer
//==============================================================================
SpectralMixer::SpectralMixer()
{
    window.resize ((size_t) N);
    for (int j = 0; j < N; ++j)
        window[(size_t) j] = 0.5f - 0.5f * std::cos (2.0f * kPi * (float) j / (float) N);   // periodic Hann
    for (auto& f : fifo) f.assign ((size_t) N, 0.0f);
    for (auto& a : accum) a.assign ((size_t) N, 0.0f);
    fa.assign ((size_t) (2 * N), 0.0f);
    fb.assign ((size_t) (2 * N), 0.0f);
    geo.assign ((size_t) (N / 2 + 1), 0.0f);
}

void SpectralMixer::reset()
{
    for (auto& f : fifo) std::fill (f.begin(), f.end(), 0.0f);
    for (auto& a : accum) std::fill (a.begin(), a.end(), 0.0f);
    writePos = outPos = hopCounter = 0;
    comp[0] = comp[1] = 1.0f;
}

void SpectralMixer::process (const float* aL, const float* aR, const float* bL, const float* bR,
                             float* outL, float* outR, int n, float blend, float morph, float blendMotion,
                             double& bmPhase, double bmInc) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        fifo[0][(size_t) writePos] = aL[i];
        fifo[1][(size_t) writePos] = aR[i];
        fifo[2][(size_t) writePos] = bL[i];
        fifo[3][(size_t) writePos] = bR[i];
        writePos = (writePos + 1) & (N - 1);

        outL[i] = accum[0][(size_t) outPos];
        outR[i] = accum[1][(size_t) outPos];
        accum[0][(size_t) outPos] = 0.0f;
        accum[1][(size_t) outPos] = 0.0f;
        outPos = (outPos + 1) & (N - 1);

        if (++hopCounter >= hop)
        {
            hopCounter = 0;
            bmPhase += bmInc * hop;
            if (bmPhase > 2.0 * kPiD) bmPhase -= 2.0 * kPiD;
            const float b = juce::jlimit (0.0f, 1.0f, blend + blendMotion * 0.5f * (float) std::sin (bmPhase));
            lastBlend = b;
            processFrame (b, juce::jlimit (0.0f, 1.0f, morph));
        }
    }
}

void SpectralMixer::processFrame (float b, float m) noexcept
{
    const float gA = std::cos (b * kPi * 0.5f);
    const float gB = std::sin (b * kPi * 0.5f);
    constexpr int bins = N / 2 + 1;
    constexpr float olaNorm = 1.0f / 1.5f;

    for (int ch = 0; ch < 2; ++ch)
    {
        const float* A = fifo[ch].data();
        const float* B = fifo[2 + ch].data();
        for (int j = 0; j < N; ++j)
        {
            const int idx = (writePos + j) & (N - 1);
            fa[(size_t) j] = A[idx] * window[(size_t) j];
            fb[(size_t) j] = B[idx] * window[(size_t) j];
        }

        fft.performRealOnlyForwardTransform (fa.data(), true);
        fft.performRealOnlyForwardTransform (fb.data(), true);

        if (m < 1.0e-4f)
        {
            for (int k = 0; k < bins; ++k)
            {
                fa[(size_t) (2 * k)]     = gA * fa[(size_t) (2 * k)]     + gB * fb[(size_t) (2 * k)];
                fa[(size_t) (2 * k + 1)] = gA * fa[(size_t) (2 * k + 1)] + gB * fb[(size_t) (2 * k + 1)];
            }
        }
        else
        {
            double ex = 0.0, ey = 0.0;
            for (int k = 0; k < bins; ++k)
            {
                const float ar = fa[(size_t) (2 * k)], ai = fa[(size_t) (2 * k + 1)];
                const float br = fb[(size_t) (2 * k)], bi = fb[(size_t) (2 * k + 1)];
                const float xr = gA * ar + gB * br, xi = gA * ai + gB * bi;
                const float magA = std::sqrt (ar * ar + ai * ai), magB = std::sqrt (br * br + bi * bi);
                // spectral cross-breeding: geometric interpolation of both magnitude spectra
                const float g = std::exp ((1.0f - b) * std::log (magA + 1.0e-9f) + b * std::log (magB + 1.0e-9f));
                geo[(size_t) k] = g;
                fa[(size_t) (2 * k)] = xr;
                fa[(size_t) (2 * k + 1)] = xi;
                ex += (double) xr * xr + (double) xi * xi;
                ey += (double) g * g;
            }

            if (ex > 1.0e-10)
            {
                const float target = (float) juce::jlimit (0.1, 8.0, std::sqrt (ex / (ey + 1.0e-12)));
                comp[ch] = 0.6f * comp[ch] + 0.4f * target;
            }

            for (int k = 0; k < bins; ++k)
            {
                const float xr = fa[(size_t) (2 * k)], xi = fa[(size_t) (2 * k + 1)];
                const float magX = std::sqrt (xr * xr + xi * xi);
                float yr = 0.0f, yi = 0.0f;
                if (magX > 1.0e-9f)
                {
                    const float s = geo[(size_t) k] * comp[ch] / magX;
                    yr = xr * s;
                    yi = xi * s;
                }
                fa[(size_t) (2 * k)]     = (1.0f - m) * xr + m * yr;
                fa[(size_t) (2 * k + 1)] = (1.0f - m) * xi + m * yi;
            }
        }

        fft.performRealOnlyInverseTransform (fa.data());

        auto& acc = accum[ch];
        for (int j = 0; j < N; ++j)
            acc[(size_t) ((outPos + j) & (N - 1))] += fa[(size_t) j] * window[(size_t) j] * olaNorm;
    }
}

//==============================================================================
// StereoDelay (BPM-synced ping-pong)
//==============================================================================
void StereoDelay::prepare (double sampleRate)
{
    sr = sampleRate;
    l.prepare ((int) (sr * 4.6));
    r.prepare ((int) (sr * 4.6));
    current = (float) (sr * 0.5);
    dampA = (float) std::exp (-2.0 * kPiD * 6000.0 / sr);
    reset();
}

void StereoDelay::reset()
{
    l.reset();
    r.reset();
    dampL = dampR = 0.0f;
}

void StereoDelay::process (const float* inL, const float* inR, float* outL, float* outR, int n,
                           double delaySeconds, float feedback) noexcept
{
    const float target = (float) juce::jlimit (1.0, sr * 4.4, delaySeconds * sr);
    for (int i = 0; i < n; ++i)
    {
        current += (target - current) * 0.0008f;
        const float dl = l.read (current);
        const float dr = r.read (current);
        dampL = dl + dampA * (dampL - dl);
        dampR = dr + dampA * (dampR - dr);
        const float in = 0.5f * (inL[i] + inR[i]);
        l.push (in + feedback * dampR);
        r.push (feedback * dampL + 0.25f * (inR[i] - inL[i]));
        outL[i] = dl;
        outR[i] = dr;
    }
}

//==============================================================================
// ReverbUnit (Room / Hall)
//==============================================================================
void ReverbUnit::prepare (double sampleRate, int)
{
    sr = sampleRate;
    reverb.setSampleRate (sr);
    preL.prepare ((int) (sr * 0.1));
    preR.prepare ((int) (sr * 0.1));
    current = {};
    current.roomSize = -1.0f;
    reset();
}

void ReverbUnit::reset()
{
    reverb.reset();
    preL.reset();
    preR.reset();
}

void ReverbUnit::process (const float* inL, const float* inR, float* outL, float* outR, int n,
                          int type, float size, float damping) noexcept
{
    juce::Reverb::Parameters p;
    p.roomSize = type == 0 ? 0.25f + 0.45f * size : 0.62f + 0.36f * size;
    p.damping = damping;
    p.wetLevel = 0.5f;
    p.dryLevel = 0.0f;
    p.width = 1.0f;
    p.freezeMode = 0.0f;
    if (std::abs (p.roomSize - current.roomSize) > 1.0e-4f || std::abs (p.damping - current.damping) > 1.0e-4f)
    {
        reverb.setParameters (p);
        current = p;
    }

    const float pre = (float) ((type == 0 ? 0.005 : 0.028) * sr);
    for (int i = 0; i < n; ++i)
    {
        preL.push (inL[i]);
        preR.push (inR[i]);
        outL[i] = preL.read (pre);
        outR[i] = preR.read (pre);
    }
    reverb.processStereo (outL, outR, n);
}

//==============================================================================
// CharacterFX: Neutr / Silk / Dark / Edgy
//==============================================================================
void CharacterFX::prepare (double sr)
{
    const BiquadCoeffs id;
    f[0][0].c = id; f[0][1].c = id; f[0][2].c = id;
    f[1][0].c = biq::highShelf (sr, 7000.0, -3.5);
    f[1][1].c = biq::peak (sr, 220.0, 0.7, 1.2);
    f[1][2].c = id;
    f[2][0].c = biq::highShelf (sr, 4500.0, -7.0);
    f[2][1].c = biq::peak (sr, 700.0, 0.8, 2.5);
    f[2][2].c = biq::lowShelf (sr, 120.0, 1.5);
    f[3][0].c = biq::peak (sr, 3200.0, 0.9, 5.0);
    f[3][1].c = biq::highShelf (sr, 9000.0, 2.5);
    f[3][2].c = biq::highpass (sr, 90.0, 0.707);
    fadeStep = (float) (1.0 / (0.03 * sr));
    reset();
}

void CharacterFX::reset()
{
    for (auto& m : f)
        for (auto& b : m) b.reset();
}

void CharacterFX::process (float* L, float* R, int n, int mode) noexcept
{
    mode = juce::jlimit (0, 3, mode);
    static const float drive[4] { 1.0f, 1.6f, 2.2f, 2.8f };
    static const float satMix[4] { 0.0f, 0.35f, 0.45f, 0.4f };

    for (int i = 0; i < n; ++i)
    {
        for (int m = 0; m < 4; ++m)
        {
            const float t = m == mode ? 1.0f : 0.0f;
            if (weight[m] < t) weight[m] = juce::jmin (t, weight[m] + fadeStep);
            else if (weight[m] > t) weight[m] = juce::jmax (t, weight[m] - fadeStep);
        }

        float* io[2] { L + i, R + i };
        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = *io[ch];
            float out = weight[0] * x;
            for (int m = 1; m < 4; ++m)
            {
                float y = f[m][2].process (f[m][1].process (f[m][0].process (x, ch), ch), ch);
                const float k = drive[m];
                const float sat = m == 2 ? (std::tanh (k * (y + 0.1f)) - std::tanh (k * 0.1f)) / k
                                         : std::tanh (k * y) / k;
                y = y * (1.0f - satMix[m]) + sat * satMix[m];
                out += weight[m] * y;
            }
            *io[ch] = out;
        }
    }
}

//==============================================================================
// MasterFX: Drive, Bright, Smooth, Chorus
//==============================================================================
void MasterFX::prepare (double sampleRate)
{
    sr = sampleRate;
    chL.prepare ((int) (sr * 0.05));
    chR.prepare ((int) (sr * 0.05));
    driveS.reset (sr, 0.05);
    chorusS.reset (sr, 0.05);
    lastBright = lastSmooth = -1.0f;
    reset();
}

void MasterFX::reset()
{
    hiShelf.reset();
    loShelf.reset();
    smoothLP.reset();
    chL.reset();
    chR.reset();
}

void MasterFX::process (float* L, float* R, int n, float drive, float bright, float smooth, float chorus) noexcept
{
    if (std::abs (bright - lastBright) > 1.0e-3f)
    {
        hiShelf.c = biq::highShelf (sr, 5000.0, bright * 9.0);
        loShelf.c = biq::lowShelf (sr, 200.0, -bright * 3.0);
        lastBright = bright;
    }
    if (std::abs (smooth - lastSmooth) > 1.0e-3f)
    {
        smoothLP.set (sr, 20000.0 * std::pow (2500.0 / 20000.0, (double) smooth), 0.6);
        lastSmooth = smooth;
    }
    driveS.setTargetValue (drive);
    chorusS.setTargetValue (chorus);
    const double inc = 2.0 * kPiD * 0.45 / sr;

    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];

        const float d = driveS.getNextValue();
        if (d > 1.0e-4f)
        {
            const float k = 1.0f + 9.0f * d;
            const float mixD = juce::jmin (1.0f, d * 10.0f);
            const float norm = std::pow (k, -0.75f);
            l = l * (1.0f - mixD) + mixD * std::tanh (k * l) * norm;
            r = r * (1.0f - mixD) + mixD * std::tanh (k * r) * norm;
        }

        l = hiShelf.process (loShelf.process (l, 0), 0);
        r = hiShelf.process (loShelf.process (r, 1), 1);

        float lp_, bp_, hp_;
        smoothLP.process (l, 0, lp_, bp_, hp_);
        if (smooth > 1.0e-3f) l = lp_;
        smoothLP.process (r, 1, lp_, bp_, hp_);
        if (smooth > 1.0e-3f) r = lp_;

        chL.push (l);
        chR.push (r);
        const float c = chorusS.getNextValue();
        if (c > 1.0e-4f)
        {
            const float dL = (float) ((0.012 + 0.004 * std::sin (chPhase)) * sr);
            const float dR = (float) ((0.012 + 0.004 * std::sin (chPhase + 1.9)) * sr);
            const float wl = chL.read (dL), wr = chR.read (dR);
            l = l * (1.0f - 0.3f * c) + wr * 0.6f * c;
            r = r * (1.0f - 0.3f * c) + wl * 0.6f * c;
        }
        chPhase += inc;
        if (chPhase > 2.0 * kPiD) chPhase -= 2.0 * kPiD;

        L[i] = l;
        R[i] = r;
    }
}

//==============================================================================
// Engine
//==============================================================================
void Engine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    blockSize = juce::jmax (32, maxBlockSize);
    for (auto* b : { &busA, &busB, &mix, &wet, &sendD, &sendR, &fxOut })
        b->setSize (2, blockSize);

    for (auto& f : layerFx) f.prepare (sr);
    mixer.reset();

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) blockSize, 2 };
    conv.prepare (spec);

    delay.prepare (sr);
    reverb.prepare (sr, blockSize);
    character.prepare (sr);
    master.prepare (sr);
    wetS.reset (sr, 0.05);
    dryS.reset (sr, 0.05);
    outS.reset (sr, 0.05);
    wetS.setCurrentAndTargetValue (1.0f);
    dryS.setCurrentAndTargetValue (0.0f);
    outS.setCurrentAndTargetValue (1.0f);

    for (auto& v : voices)
    {
        v.p[0].kill();
        v.p[1].kill();
        v.note = -1;
        v.held = v.sustained = false;
    }
    prepared = true;
}

void Engine::reset()
{
    for (auto& v : voices) { v.p[0].kill(); v.p[1].kill(); }
    for (auto& f : layerFx) f.reset();
    mixer.reset();
    conv.reset();
    delay.reset();
    reverb.reset();
    character.reset();
    master.reset();
}

void Engine::loadTransform (int index)
{
    auto ir = makeTransformIR (index, sr);
    conv.loadImpulseResponse (std::move (ir), sr, juce::dsp::Convolution::Stereo::yes,
                              juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
}

void Engine::noteOn (int note, float vel, const EngineParams& p) noexcept
{
    Voice* v = nullptr;
    for (auto& vc : voices)
        if (! vc.isActive()) { v = &vc; break; }

    if (v == nullptr)
    {
        // steal: oldest released voice first, otherwise oldest voice
        for (auto& vc : voices)
            if (! vc.held && (v == nullptr || vc.age < v->age)) v = &vc;
        if (v == nullptr)
            for (auto& vc : voices)
                if (v == nullptr || vc.age < v->age) v = &vc;
    }

    v->note = note;
    v->held = true;
    v->sustained = false;
    v->age = ++ageCounter;
    for (int l = 0; l < 2; ++l)
    {
        if (p.layer[l].on && current[l] != nullptr)
            v->p[l].start (current[l].get(), p.layer[l], sr, p.bpm, note, vel, p.velTone, rng.nextInt64());
        else
            v->p[l].kill();
    }
}

void Engine::noteOff (int note) noexcept
{
    for (auto& v : voices)
    {
        if (v.note == note && v.held)
        {
            v.held = false;
            if (sustainPedal)
                v.sustained = true;
            else
            {
                v.p[0].noteOff();
                v.p[1].noteOff();
            }
        }
    }
}

void Engine::handleMidi (const juce::MidiMessage& m, const EngineParams& p) noexcept
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
    {
        sustainPedal = false;
        for (auto& v : voices)
            if (v.sustained)
            {
                v.sustained = false;
                v.p[0].noteOff();
                v.p[1].noteOff();
            }
    }
    else if (m.isAllNotesOff())
    {
        for (auto& v : voices) { v.held = false; v.sustained = false; v.p[0].noteOff(); v.p[1].noteOff(); }
    }
    else if (m.isAllSoundOff())
    {
        for (auto& v : voices) { v.held = false; v.sustained = false; v.p[0].kill(); v.p[1].kill(); }
    }
}

void Engine::renderVoices (int start, int num, const EngineParams& p) noexcept
{
    if (num <= 0) return;
    juce::AudioBuffer<float>* buses[2] { &busA, &busB };
    for (auto& v : voices)
        for (int l = 0; l < 2; ++l)
            if (v.p[l].isActive())
                v.p[l].render (buses[l]->getWritePointer (0) + start, buses[l]->getWritePointer (1) + start, num,
                               p.layer[l], p.bpm);
}

void Engine::process (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const EngineParams& p) noexcept
{
    if (! prepared)
    {
        out.clear();
        return;
    }
    const int total = out.getNumSamples();
    for (int offset = 0; offset < total; offset += blockSize)
        processChunk (out, offset, juce::jmin (blockSize, total - offset), midi, p);
}

void Engine::processChunk (juce::AudioBuffer<float>& out, int offset, int n, const juce::MidiBuffer& midi,
                           const EngineParams& p) noexcept
{
    for (auto* b : { &busA, &busB, &sendD, &sendR })
        b->clear (0, n);

    // 0) Wprowadzenie sygnalu ze sciezki audio do Layer A
    const int inCh = out.getNumChannels();
    if (inCh > 0)
    {
        busA.copyFrom (0, 0, out, 0, offset, n);
        busA.copyFrom (1, 0, out, inCh > 1 ? 1 : 0, offset, n);
    }

    // 1) voices (sample accurate MIDI)
    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = meta.samplePosition - offset;
        if (t < 0) continue;
        if (t >= n) break;
        if (t > pos) { renderVoices (pos, t - pos, p); pos = t; }
        handleMidi (meta.getMessage(), p);
    }
    if (pos < n) renderVoices (pos, n - pos, p);
    // 2) per-layer FX + sends
    const double inc1 = 2.0 * kPiD * p.motionSpeed / sr;
    const double inc2 = inc1 * 0.77;
    juce::AudioBuffer<float>* buses[2] { &busA, &busB };
    for (int l = 0; l < 2; ++l)
    {
        layerFx[l].process (buses[l]->getWritePointer (0), buses[l]->getWritePointer (1),
                            sendD.getWritePointer (0), sendD.getWritePointer (1),
                            sendR.getWritePointer (0), sendR.getWritePointer (1), n, p.layer[l],
                            lfo1 + l * kPiD * 0.5, lfo2 + l * kPiD * 0.5, inc1, inc2);
        const float lvl = buses[l]->getMagnitude (0, n);
        layerLevel[l].store (juce::jmax (lvl, layerLevel[l].load() * 0.9f));
    }
    lfo1 = std::fmod (lfo1 + inc1 * n, 2.0 * kPiD);
    lfo2 = std::fmod (lfo2 + inc2 * n, 2.0 * kPiD);

    // 3) spectral Blend / Morph
    float* mL = mix.getWritePointer (0);
    float* mR = mix.getWritePointer (1);
    mixer.process (busA.getReadPointer (0), busA.getReadPointer (1), busB.getReadPointer (0), busB.getReadPointer (1),
                   mL, mR, n, p.blend, p.morph, p.blendMotion, bmPhase, inc1 * 0.5);
    blendNow.store (mixer.getCurrentBlend());

    // 4) Transform (convolution) with wet / dry
    wet.copyFrom (0, 0, mix, 0, 0, n);
    wet.copyFrom (1, 0, mix, 1, 0, n);
    {
        juce::dsp::AudioBlock<float> wb (wet.getArrayOfWritePointers(), 2, (size_t) n);
        conv.process (juce::dsp::ProcessContextReplacing<float> (wb));
    }
    wetS.setTargetValue (p.tfWet);
    dryS.setTargetValue (p.tfDry);
    const float* wL = wet.getReadPointer (0);
    const float* wR = wet.getReadPointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float gw = wetS.getNextValue(), gd = dryS.getNextValue();
        mL[i] = mL[i] * gd + wL[i] * gw;
        mR[i] = mR[i] * gd + wR[i] * gw;
    }

    // 5) shared delay + reverb returns
    float* fL = fxOut.getWritePointer (0);
    float* fR = fxOut.getWritePointer (1);
    delay.process (sendD.getReadPointer (0), sendD.getReadPointer (1), fL, fR, n,
                   delayBeats (p.delayRate) * 60.0 / juce::jmax (20.0, p.bpm), p.feedback);
    for (int i = 0; i < n; ++i) { mL[i] += fL[i]; mR[i] += fR[i]; }
    reverb.process (sendR.getReadPointer (0), sendR.getReadPointer (1), fL, fR, n, p.revType, p.revSize, p.revDamp);
    for (int i = 0; i < n; ++i) { mL[i] += fL[i]; mR[i] += fR[i]; }

    // 6) character + master
    character.process (mL, mR, n, p.character);
    master.process (mL, mR, n, p.drive, p.bright, p.smooth, p.chorus);

    // 7) output
    outS.setTargetValue (dbToGain (p.outputDb) * 0.7f);   // -3 dB internal headroom
    const int outCh = out.getNumChannels();
    float peakL = 0.0f, peakR = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = outS.getNextValue();
        const float l = sanitize (mL[i] * g), r = sanitize (mR[i] * g);
        peakL = juce::jmax (peakL, std::abs (l));
        peakR = juce::jmax (peakR, std::abs (r));
        if (outCh >= 2)
        {
            out.setSample (0, offset + i, l);
            out.setSample (1, offset + i, r);
        }
        else if (outCh == 1)
            out.setSample (0, offset + i, 0.5f * (l + r));
    }
    outLevel[0].store (juce::jmax (peakL, outLevel[0].load() * 0.92f));
    outLevel[1].store (juce::jmax (peakR, outLevel[1].load() * 0.92f));

    // playhead of the newest sounding voice per layer
    for (int l = 0; l < 2; ++l)
    {
        const Voice* newest = nullptr;
        for (const auto& v : voices)
            if (v.p[l].isActive() && (newest == nullptr || v.age > newest->age)) newest = &v;
        playhead[l].store (newest != nullptr ? newest->p[l].getNormPos() : -1.0f);
    }
}
} // namespace mvp
