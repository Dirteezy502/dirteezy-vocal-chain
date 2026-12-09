#include "DSP.h"

namespace dvc
{
static const int kMajor[7] = { 0, 2, 4, 5, 7, 9, 11 };
static const int kMinor[7] = { 0, 2, 3, 5, 7, 8, 10 };

void PitchCorrector::prepare (double sampleRate)
{
    fs = sampleRate;
    decim = std::max (1, (int) std::lround (fs / 24000.0));
    fsA = fs / decim;

    aa1.set (Biquad::Type::LowPass, fs, 3500.0, 0.707);
    aa2.set (Biquad::Type::LowPass, fs, 3500.0, 0.707);

    W      = (int) (0.030 * fsA);         // ~30 ms integration window
    tauMax = (int) (fsA / 70.0);          // lowest pitch ~70 Hz
    tauMin = std::max (2, (int) (fsA / 1100.0));
    hop    = std::max (32, W / 4);

    int ringSize = 1;
    while (ringSize < (W + tauMax + 8) * 2) ringSize <<= 1;
    ring.assign ((size_t) ringSize, 0.0f);
    ringMask = ringSize - 1;
    frame.assign ((size_t) (W + tauMax + 2), 0.0f);
    diff.assign ((size_t) (tauMax + 2), 0.0f);

    shiftBuf.prepare ((int) (0.12 * fs));
    reset();
}

void PitchCorrector::reset()
{
    aa1.reset(); aa2.reset();
    std::fill (ring.begin(), ring.end(), 0.0f);
    ringW = 0; decimCount = 0; hopCount = 0;
    shiftBuf.reset();
    phase = 0.0f;
    win = winTarget = (float) (0.012 * fs);
    corr = corrTarget = 0.0f;
    currentTarget = -1;
    detectedMidi.store (-1.0f);
    targetMidi.store (-1.0f);
}

int PitchCorrector::nearestAllowed (float midi, int key, int scale) const
{
    auto allowed = [&] (int note)
    {
        if (scale == 0) return true;
        const int deg = ((note - key) % 12 + 12) % 12;
        const int* s = scale == 1 ? kMajor : kMinor;
        for (int i = 0; i < 7; ++i) if (s[i] == deg) return true;
        return false;
    };

    const int centre = (int) std::lround (midi);
    int best = centre;
    float bestDist = 1.0e9f;
    for (int n = centre - 6; n <= centre + 6; ++n)
    {
        if (! allowed (n)) continue;
        const float d = std::abs ((float) n - midi);
        if (d < bestDist) { bestDist = d; best = n; }
    }

    // hysteresis: stick with the current note unless the new one is clearly closer
    if (currentTarget >= 0 && allowed (currentTarget))
    {
        const float dCur = std::abs ((float) currentTarget - midi);
        if (dCur < bestDist + 0.1f && dCur < 1.0f)
            return currentTarget;
    }
    return best;
}

void PitchCorrector::analyse (int key, int scale, float strength01)
{
    const int len = W + tauMax;
    double energy = 0.0;
    for (int i = 0; i < len; ++i)
    {
        const float v = ring[(size_t) ((ringW - len + i) & ringMask)];
        frame[(size_t) i] = v;
        energy += (double) v * v;
    }

    const float rms = (float) std::sqrt (energy / len);
    if (rms < 0.004f)   // silence / breath: let go of the correction
    {
        corrTarget = 0.0f;
        currentTarget = -1;
        detectedMidi.store (-1.0f);
        targetMidi.store (-1.0f);
        return;
    }

    // YIN difference function + cumulative mean normalised difference
    diff[0] = 1.0f;
    double running = 0.0;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        double s = 0.0;
        const float* a = frame.data();
        const float* b = frame.data() + tau;
        for (int j = 0; j < W; ++j)
        {
            const float d = a[j] - b[j];
            s += (double) d * d;
        }
        running += s;
        diff[(size_t) tau] = running > 0.0 ? (float) (s * tau / running) : 1.0f;
    }

    int tauEst = -1;
    for (int tau = tauMin; tau < tauMax; ++tau)
    {
        if (diff[(size_t) tau] < 0.15f)
        {
            while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
            tauEst = tau;
            break;
        }
    }

    if (tauEst < 0)   // unvoiced (s, sh, t, breath) - ease off correction
    {
        corrTarget = 0.0f;
        detectedMidi.store (-1.0f);
        targetMidi.store (-1.0f);
        return;
    }

    float betterTau = (float) tauEst;
    if (tauEst > 1 && tauEst < tauMax - 1)
    {
        const float s0 = diff[(size_t) tauEst - 1], s1 = diff[(size_t) tauEst], s2 = diff[(size_t) tauEst + 1];
        const float denom = 2.0f * (2.0f * s1 - s2 - s0);
        if (std::abs (denom) > 1.0e-9f)
            betterTau = (float) tauEst + (s2 - s0) / denom;
    }

    const float f0 = (float) (fsA / betterTau);
    const float midi = 69.0f + 12.0f * std::log2 (f0 / 440.0f);
    const int target = nearestAllowed (midi, key, scale);
    currentTarget = target;

    corrTarget = juce::jlimit (-3.0f, 3.0f, ((float) target - midi) * strength01);
    detectedMidi.store (midi);
    targetMidi.store ((float) target);

    // pitch-synchronous grain: an even number of periods, >= ~10 ms, so the two
    // read taps (half a window apart) stay in phase on the voice's harmonics
    const float period = (float) (fs / f0);
    int k = std::max (2, (int) std::ceil (0.010 * fs / period));
    if (k % 2) ++k;
    winTarget = juce::jlimit ((float) (0.006 * fs), (float) (0.045 * fs), (float) k * period);
}

void PitchCorrector::process (float* x, int n, int key, int scale, float speedMs, float strength01)
{
    const float corrCoef = onePoleCoef (speedMs, fs);
    const float winCoef  = onePoleCoef (40.0f, fs);
    const float minDelay = 2.0f;

    for (int i = 0; i < n; ++i)
    {
        const float in = x[i];

        // --- analysis path (decimated) ---
        const float filt = aa2.process (aa1.process (in));
        if (++decimCount >= decim)
        {
            decimCount = 0;
            ring[(size_t) ringW] = filt;
            ringW = (ringW + 1) & ringMask;
            if (++hopCount >= hop) { hopCount = 0; analyse (key, scale, strength01); }
        }

        // --- shifting path ---
        corr += (corrTarget - corr) * corrCoef;
        win  += (winTarget - win) * winCoef;
        const float ratio = std::exp2 (corr / 12.0f);

        shiftBuf.push (in);
        phase += (1.0f - ratio) / win;
        phase -= std::floor (phase);

        float p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;

        const float s1 = std::sin ((float) kPi * phase);
        const float g1 = s1 * s1;
        const float g2 = 1.0f - g1;

        x[i] = shiftBuf.read (minDelay + phase * win) * g1
             + shiftBuf.read (minDelay + p2 * win) * g2;
    }
}

} // namespace dvc
