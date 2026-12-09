#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <cmath>
#include <vector>

namespace dvc
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }

/** Time-constant coefficient for a one-pole smoother (ms -> per-sample coefficient). */
inline float onePoleCoef (float ms, double fs)
{
    if (ms <= 0.0f) return 1.0f;
    return 1.0f - (float) std::exp (-1.0 / (ms * 0.001 * fs));
}

//==============================================================================
/** RBJ-cookbook biquad, transposed direct form II, mono. */
class Biquad
{
public:
    enum class Type { LowPass, HighPass, Peak, HighShelf, BandPass };

    void set (Type t, double fs, double freq, double q, double gainDb = 0.0)
    {
        freq = juce::jlimit (10.0, fs * 0.49, freq);
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freq / fs;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / (2.0 * q);
        double b0 = 1, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0;

        switch (t)
        {
            case Type::LowPass:
                b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = (1 - cw) / 2;
                a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::HighPass:
                b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = (1 + cw) / 2;
                a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::BandPass:
                b0 = alpha; b1 = 0; b2 = -alpha;
                a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::Peak:
                b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
                a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A; break;
            case Type::HighShelf:
            {
                const double sq = 2.0 * std::sqrt (A) * alpha;
                b0 =      A * ((A + 1) + (A - 1) * cw + sq);
                b1 = -2 * A * ((A - 1) + (A + 1) * cw);
                b2 =      A * ((A + 1) + (A - 1) * cw - sq);
                a0 =           (A + 1) - (A - 1) * cw + sq;
                a1 =      2 * ((A - 1) - (A + 1) * cw);
                a2 =           (A + 1) - (A - 1) * cw - sq;
                break;
            }
        }
        c0 = b0 / a0; c1 = b1 / a0; c2 = b2 / a0; d1 = a1 / a0; d2 = a2 / a0;
    }

    inline float process (float x) noexcept
    {
        const double y = c0 * x + z1;
        z1 = c1 * x - d1 * y + z2;
        z2 = c2 * x - d2 * y;
        return (float) y;
    }

    void reset() { z1 = z2 = 0.0; }

private:
    double c0 = 1, c1 = 0, c2 = 0, d1 = 0, d2 = 0, z1 = 0, z2 = 0;
};

//==============================================================================
/** Simple circular delay line with linear-interpolated reads. */
class DelayLine
{
public:
    void prepare (int maxSamples)
    {
        int size = 1;
        while (size < maxSamples + 4) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1;
        w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    inline void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }

    /** Read `d` samples behind the most recently pushed sample (d >= 0). */
    inline float read (float d) const noexcept
    {
        const float pos = (float) (w - 1) - d;
        const int   i0  = (int) std::floor (pos);
        const float fr  = pos - (float) i0;
        const float a   = buf[(size_t) (i0 & mask)];
        const float b   = buf[(size_t) ((i0 + 1) & mask)];
        return a + fr * (b - a);
    }
    int capacity() const { return mask + 1; }

private:
    std::vector<float> buf { 0.0f };
    int mask = 0, w = 0;
};

//==============================================================================
class Gate
{
public:
    void prepare (double sampleRate) { fs = sampleRate; reset(); }
    void reset() { env = 0.0f; gain = 1.0f; holdCounter = 0; open = true; }

    void process (float* x, int n, float threshDb, float releaseMs)
    {
        const float thrOpen  = dbToGain (threshDb);
        const float thrClose = dbToGain (threshDb - 4.0f);
        const float envRel   = onePoleCoef (60.0f, fs);
        const float atk      = onePoleCoef (1.0f, fs);
        const float rel      = onePoleCoef (releaseMs, fs);
        const int   hold     = (int) (0.03 * fs);
        const float floorG   = dbToGain (-40.0f);

        for (int i = 0; i < n; ++i)
        {
            const float a = std::abs (x[i]);
            env = a > env ? a : env + (a - env) * envRel;

            if (env > thrOpen)       { open = true; holdCounter = hold; }
            else if (env < thrClose) { if (holdCounter > 0) --holdCounter; else open = false; }

            const float target = open ? 1.0f : floorG;
            gain += (target - gain) * (target > gain ? atk : rel);
            x[i] *= gain;
        }
    }

private:
    double fs = 44100.0;
    float env = 0.0f, gain = 1.0f;
    int holdCounter = 0;
    bool open = true;
};

//==============================================================================
/** Real-time pitch correction: YIN pitch detection on a decimated copy of the
    signal + pitch-synchronous two-tap delay-line pitch shifter. */
class PitchCorrector
{
public:
    void prepare (double sampleRate);
    void reset();

    /** key: 0=C..11=B, scale: 0=chromatic 1=major 2=minor, speedMs: 0 = instant (robotic). */
    void process (float* x, int n, int key, int scale, float speedMs, float strength01);

    std::atomic<float> detectedMidi { -1.0f };  // for the UI (-1 = no pitch)
    std::atomic<float> targetMidi   { -1.0f };

private:
    void analyse (int key, int scale, float strength01);
    int  nearestAllowed (float midi, int key, int scale) const;

    double fs = 44100.0, fsA = 22050.0;
    int decim = 2, decimCount = 0;
    Biquad aa1, aa2;

    std::vector<float> ring, frame, diff;
    int ringMask = 0, ringW = 0;
    int W = 512, tauMin = 20, tauMax = 300, hop = 128, hopCount = 0;

    DelayLine shiftBuf;
    float phase = 0.0f;
    float win = 600.0f, winTarget = 600.0f;
    float corr = 0.0f, corrTarget = 0.0f;
    int currentTarget = -1;
};

//==============================================================================
class Compressor
{
public:
    void prepare (double sampleRate) { fs = sampleRate; reset(); }
    void reset() { grDb = 0.0f; }

    void process (float* x, int n, float threshDb, float ratio, float attackMs, float releaseMs, float makeupDb)
    {
        const float atk = onePoleCoef (attackMs, fs);
        const float rel = onePoleCoef (releaseMs, fs);
        const float knee = 6.0f;
        const float slope = 1.0f / ratio - 1.0f;
        float maxGr = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            const float lvl  = gainToDb (std::abs (x[i]));
            const float over = lvl - threshDb;
            float target = 0.0f;
            if (over >= knee * 0.5f)       target = slope * over;
            else if (over > -knee * 0.5f)  target = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);

            grDb += (target - grDb) * (target < grDb ? atk : rel);
            maxGr = std::min (maxGr, grDb);
            x[i] *= dbToGain (grDb + makeupDb);
        }
        gainReduction.store (maxGr);
    }

    std::atomic<float> gainReduction { 0.0f };

private:
    double fs = 44100.0;
    float grDb = 0.0f;
};

//==============================================================================
class DeEsser
{
public:
    void prepare (double sampleRate) { fs = sampleRate; lastFreq = -1.0f; reset(); }
    void reset() { hp.reset(); env = 0.0f; redDb = 0.0f; }

    void process (float* x, int n, float freq, float threshDb)
    {
        if (freq != lastFreq) { hp.set (Biquad::Type::HighPass, fs, freq, 0.707); lastFreq = freq; }
        const float envAtk = onePoleCoef (0.5f, fs), envRel = onePoleCoef (40.0f, fs);
        const float gAtk = onePoleCoef (1.0f, fs), gRel = onePoleCoef (60.0f, fs);

        for (int i = 0; i < n; ++i)
        {
            const float high = hp.process (x[i]);
            const float a = std::abs (high);
            env += (a - env) * (a > env ? envAtk : envRel);

            const float lvl = gainToDb (env);
            const float target = lvl > threshDb ? std::max (-18.0f, (threshDb - lvl) * 0.75f) : 0.0f;
            redDb += (target - redDb) * (target < redDb ? gAtk : gRel);

            const float g = dbToGain (redDb);
            x[i] -= high * (1.0f - g);   // x = low + high  ->  low + high*g
        }
    }

private:
    double fs = 44100.0;
    Biquad hp;
    float lastFreq = -1.0f, env = 0.0f, redDb = 0.0f;
};

//==============================================================================
class Saturator
{
public:
    void process (float* x, int n, float drive01, float mix01)
    {
        const float g = dbToGain (drive01 * 30.0f);
        const float comp = 1.0f / std::sqrt (g);
        for (int i = 0; i < n; ++i)
        {
            // small asymmetric bias adds a touch of even harmonics (tube-ish warmth)
            const float in  = x[i] * g;
            const float wet = (std::tanh (in + 0.15f) - std::tanh (0.15f)) * comp;
            x[i] += (wet - x[i]) * mix01;
        }
    }
};

//==============================================================================
/** Telephone / 2-way radio transmission. */
class RadioFX
{
public:
    void prepare (double sampleRate) { fs = sampleRate; lastBand = -1.0f; reset(); }
    void reset() { for (auto* f : { &hp1, &hp2, &lp1, &lp2 }) f->reset(); env = 0.0f; }

    void process (float* x, int n, float band01, float drive01, float noise01, float mix01)
    {
        if (band01 != lastBand)
        {
            const double lo = 300.0 + band01 * 500.0;    // 300 .. 800 Hz
            const double hi = 3800.0 - band01 * 1800.0;  // 3800 .. 2000 Hz
            hp1.set (Biquad::Type::HighPass, fs, lo, 0.707); hp2.set (Biquad::Type::HighPass, fs, lo, 0.9);
            lp1.set (Biquad::Type::LowPass,  fs, hi, 0.707); lp2.set (Biquad::Type::LowPass,  fs, hi, 1.1);
            lastBand = band01;
        }
        const float g = 1.0f + drive01 * 15.0f;
        const float comp = 1.0f / (0.5f + 0.5f * std::sqrt (g));
        const float envRel = onePoleCoef (150.0f, fs);

        for (int i = 0; i < n; ++i)
        {
            const float dry = x[i];
            const float a = std::abs (dry);
            env = a > env ? a : env + (a - env) * envRel;

            const float hiss = (rng.nextFloat() * 2.0f - 1.0f) * noise01 * 0.25f * std::min (1.0f, env * 4.0f + 0.02f);
            float y = dry + hiss;
            y = hp2.process (hp1.process (y));
            y = std::tanh (y * g) * comp;
            y = lp2.process (lp1.process (y)) * 1.2f;
            x[i] = dry + (y - dry) * mix01;
        }
    }

private:
    double fs = 44100.0;
    Biquad hp1, hp2, lp1, lp2;
    float lastBand = -1.0f, env = 0.0f;
    juce::Random rng;
};

//==============================================================================
/** Mono in -> adds two slightly detuned, delayed copies hard-ish left and right. */
class Doubler
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        line.prepare ((int) (0.05 * fs));
        reset();
    }
    void reset() { line.reset(); phL = 0.0; phR = 0.37; hp.reset(); hp.set (Biquad::Type::HighPass, fs, 160.0, 0.707); }

    /** mono: source, L/R: outputs to add into, fade: 0..1 module enable ramp */
    void process (const float* mono, float* L, float* R, int n, float width01, float detune01, const float* fade)
    {
        const double incL = 0.71 / fs, incR = 0.53 / fs;
        const float base1 = (float) (0.011 * fs), base2 = (float) (0.0175 * fs);
        const float depth = (float) (detune01 * 0.0018 * fs) + 1.0f;

        for (int i = 0; i < n; ++i)
        {
            line.push (hp.process (mono[i]));
            const float dL = base1 + depth * (float) std::sin (2.0 * kPi * phL);
            const float dR = base2 + depth * (float) std::sin (2.0 * kPi * phR);
            phL += incL; if (phL >= 1.0) phL -= 1.0;
            phR += incR; if (phR >= 1.0) phR -= 1.0;

            const float amt = width01 * 0.8f * fade[i];
            L[i] += line.read (dL) * amt;
            R[i] += line.read (dR) * amt;
        }
    }

private:
    double fs = 44100.0, phL = 0.0, phR = 0.37;
    DelayLine line;
    Biquad hp;
};

//==============================================================================
class StereoDelay
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        lineL.prepare ((int) (4.0 * fs));
        lineR.prepare ((int) (4.0 * fs));
        reset();
    }
    void reset() { lineL.reset(); lineR.reset(); lpL = lpR = 0.0f; outL = outR = 0.0f; timeSm = -1.0f; }

    void process (float* L, float* R, int n, float delaySamples, float feedback01, float toneHz,
                  float mix01, bool pingPong, const float* fade)
    {
        delaySamples = juce::jlimit (1.0f, (float) lineL.capacity() - 8.0f, delaySamples);
        if (timeSm < 0.0f) timeSm = delaySamples;
        const float lpc = (float) (1.0 - std::exp (-2.0 * kPi * toneHz / fs));
        const float tsm = onePoleCoef (80.0f, fs);

        for (int i = 0; i < n; ++i)
        {
            timeSm += (delaySamples - timeSm) * tsm;
            const float in = 0.5f * (L[i] + R[i]) * fade[i];

            if (pingPong)
            {
                lineL.push (in + outR * feedback01);
                lineR.push (outL * feedback01);
            }
            else
            {
                lineL.push (in + outL * feedback01);
                lineR.push (in + outR * feedback01);
            }

            float dl = lineL.read (timeSm), dr = lineR.read (timeSm);
            lpL += (dl - lpL) * lpc; lpR += (dr - lpR) * lpc;
            outL = lpL; outR = lpR;

            L[i] += outL * mix01;
            R[i] += outR * mix01;
        }
    }

private:
    double fs = 44100.0;
    DelayLine lineL, lineR;
    float lpL = 0, lpR = 0, outL = 0, outR = 0, timeSm = -1.0f;
};

//==============================================================================
class ReverbFX
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        verb.setSampleRate (sampleRate);
        pre.prepare ((int) (0.2 * fs));
        wetL.assign ((size_t) maxBlock, 0.0f);
        wetR.assign ((size_t) maxBlock, 0.0f);
        reset();
    }
    void reset() { verb.reset(); pre.reset(); }

    void process (float* L, float* R, int n, float size01, float damp01, float preMs, float mix01, const float* fade)
    {
        juce::Reverb::Parameters p;
        p.roomSize = 0.3f + 0.68f * size01;
        p.damping  = damp01;
        p.wetLevel = 0.5f;
        p.dryLevel = 0.0f;
        p.width    = 1.0f;
        verb.setParameters (p);

        const float preS = (float) (preMs * 0.001 * fs);
        for (int i = 0; i < n; ++i)
        {
            pre.push (0.5f * (L[i] + R[i]) * fade[i]);
            wetL[(size_t) i] = wetR[(size_t) i] = pre.read (preS);
        }
        verb.processStereo (wetL.data(), wetR.data(), n);
        for (int i = 0; i < n; ++i)
        {
            L[i] += wetL[(size_t) i] * mix01;
            R[i] += wetR[(size_t) i] * mix01;
        }
    }

private:
    double fs = 44100.0;
    juce::Reverb verb;
    DelayLine pre;
    std::vector<float> wetL, wetR;
};

} // namespace dvc
