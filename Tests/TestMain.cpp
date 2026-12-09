// Offline test: runs synthetic "vocals" through the plugin and checks pitch correction,
// stability of every factory preset, and user preset save/load/delete.
#include "../Source/PluginProcessor.h"
#include <cstdio>

static float estimatePitch (const float* x, int n, double fs)
{
    int bestLag = 0; double best = -1e9;
    for (int lag = (int) (fs / 1000); lag < (int) (fs / 70); ++lag)
    {
        double s = 0, e = 0;
        for (int i = 0; i + lag < n; ++i) { s += x[i] * x[i + lag]; e += x[i + lag] * x[i + lag]; }
        double norm = s / std::sqrt (e + 1e-9);
        if (norm > best) { best = norm; bestLag = lag; }
    }
    // refine with parabolic interpolation on raw correlation
    auto corr = [&] (int lag) { double s = 0; for (int i = 0; i + lag < n; ++i) s += x[i] * x[i + lag]; return s; };
    double a = corr (bestLag - 1), b = corr (bestLag), c = corr (bestLag + 1);
    double off = 0.5 * (a - c) / (a - 2 * b + c);
    return (float) (fs / (bestLag + off));
}

static void render (DirteezyVocalChainProcessor& p, float freq, double fs, int seconds, std::vector<float>& outL, float& peak, bool& bad)
{
    const int block = 512;
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    double ph = 0; peak = 0; bad = false;
    outL.clear();
    for (int b = 0; b < (int) (fs * seconds / block); ++b)
    {
        for (int i = 0; i < block; ++i)
        {
            // band-limited-ish buzzy source with a little vibrato = crude voice
            float s = 0;
            for (int h = 1; h <= 12; ++h) s += std::sin ((float) (ph * h)) / (float) h;
            ph += 2 * juce::MathConstants<double>::pi * freq / fs;
            buf.setSample (0, i, 0.15f * s);
            buf.setSample (1, i, 0.15f * s);
        }
        p.processBlock (buf, midi);
        for (int i = 0; i < block; ++i)
        {
            float l = buf.getSample (0, i), r = buf.getSample (1, i);
            if (! std::isfinite (l) || ! std::isfinite (r)) bad = true;
            peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
            outL.push_back (l);
        }
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    int failures = 0;
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        DirteezyVocalChainProcessor p;
        p.setPlayConfigDetails (2, 2, fs, 512);
        p.prepareToPlay (fs, 512);

        // isolate the tuner: everything else off
        p.presets.loadFactory (0);
        for (auto id : { "gate_on", "eq_on", "comp_on", "deess_on" })
            p.apvts.getParameter (id)->setValueNotifyingHost (0.0f);
        p.apvts.getParameter ("tune_speed")->setValueNotifyingHost (0.0f);

        for (float f : { 226.0f, 213.0f, 300.0f, 116.0f, 128.0f, 520.0f })
        {
            std::vector<float> out; float peak; bool bad;
            render (p, f, fs, 2, out, peak, bad);
            const int n = (int) out.size();
            const float pitch = estimatePitch (out.data() + n / 2, 8192, fs);
            const float inMidi = 69 + 12 * std::log2 (f / 440.0f);
            const float expect = 440.0f * std::pow (2.0f, (std::round (inMidi) - 69) / 12.0f);
            const float cents = 1200 * std::log2 (pitch / expect);
            std::printf ("det=%.2f tgt=%.0f ", p.tuner.detectedMidi.load(), p.tuner.targetMidi.load()); std::printf ("fs=%6.0f  in=%6.1f Hz -> out=%7.2f Hz  (target %7.2f, %+5.1f cents)  peak=%.2f %s\n",
                         fs, f, pitch, expect, cents, peak, bad ? "NaN!" : "");
            if (std::abs (cents) > 15 || bad) ++failures;
        }

        // every factory preset must be stable
        for (int i = 0; i < p.presets.getFactoryNames().size(); ++i)
        {
            p.presets.loadFactory (i);
            std::vector<float> out; float peak; bool bad;
            render (p, 196.0f, fs, 3, out, peak, bad);
            std::printf ("   preset %-20s peak=%.2f %s\n", p.presets.getFactoryNames()[i].toRawUTF8(), peak, bad ? "NaN!" : "");
            if (bad || peak > 4.0f || peak < 0.01f) ++failures;
        }
    }

    // user presets round-trip
    DirteezyVocalChainProcessor p;
    p.presets.loadFactory (3);
    p.apvts.getParameter ("verb_mix")->setValueNotifyingHost (0.77f);
    bool ok = p.presets.saveUser ("Test Preset/1");
    auto names = p.presets.getUserNames();
    p.presets.loadFactory (0);
    ok = ok && p.presets.loadUser (names[0]);
    const float vm = p.apvts.getRawParameterValue ("verb_mix")->load();
    ok = ok && std::abs (vm - 77.0f) < 0.6f;
    ok = ok && p.presets.deleteUser (names[0]) && p.presets.getUserNames().isEmpty();
    std::printf ("user preset save/load/delete (%s): %s\n", names.joinIntoString (",").toRawUTF8(), ok ? "OK" : "FAIL");
    if (! ok) ++failures;

    // session state round-trip keeps the preset name
    juce::MemoryBlock mb; p.presets.loadFactory (2); p.getStateInformation (mb);
    DirteezyVocalChainProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    std::printf ("session restore preset name: %s\n", q.presets.getCurrentName().toRawUTF8());
    if (q.presets.getCurrentName() != p.presets.getCurrentName()) ++failures;

    std::printf ("%s (%d failures)\n", failures ? "FAILED" : "ALL PASSED", failures);
    return failures ? 1 : 0;
}
