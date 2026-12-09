#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using NR  = juce::NormalisableRange<float>;

const juce::StringArray DirteezyVocalChainProcessor::delayDivisions
    { "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" };

static const float kDivisionBeats[] = { 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 2.0f / 3.0f, 1.0f, 1.5f, 2.0f };

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DirteezyVocalChainProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    int v = 1;

    auto fmt = [] (int decimals, juce::String unit)
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([decimals, unit] (float x, int) { return juce::String (x, decimals) + unit; })
            .withLabel (unit.trim());
    };

    auto addF = [&] (const char* id, const char* name, NR range, float def, juce::AudioParameterFloatAttributes a)
    {
        layout.add (std::make_unique<APF> (juce::ParameterID { id, v }, name, range, def, a));
    };
    auto addB = [&] (const char* id, const char* name, bool def)
    {
        layout.add (std::make_unique<APB> (juce::ParameterID { id, v }, name, def));
    };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NR r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

    // Gate
    addB ("gate_on", "Gate On", true);
    addF ("gate_thresh", "Gate Threshold", NR (-80.0f, 0.0f, 0.1f), -55.0f, fmt (1, " dB"));
    addF ("gate_release", "Gate Release", skewed (10.0f, 500.0f, 100.0f), 120.0f, fmt (0, " ms"));

    // Tuner
    addB ("tune_on", "Tuner On", true);
    layout.add (std::make_unique<APC> (juce::ParameterID { "tune_key", v }, "Key",
        juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (std::make_unique<APC> (juce::ParameterID { "tune_scale", v }, "Scale",
        juce::StringArray { "Chromatic", "Major", "Minor" }, 0));
    addF ("tune_speed", "Retune Speed", skewed (0.0f, 200.0f, 40.0f), 25.0f, fmt (0, " ms"));
    addF ("tune_strength", "Tune Amount", NR (0.0f, 100.0f, 1.0f), 100.0f, fmt (0, "%"));

    // EQ
    addB ("eq_on", "EQ On", true);
    addF ("eq_lowcut", "Low Cut", skewed (20.0f, 500.0f, 120.0f), 90.0f, fmt (0, " Hz"));
    addF ("eq_mud", "Mud", NR (-12.0f, 6.0f, 0.1f), -2.0f, fmt (1, " dB"));
    addF ("eq_presence", "Presence", NR (-6.0f, 12.0f, 0.1f), 2.0f, fmt (1, " dB"));
    addF ("eq_air", "Air", NR (-6.0f, 12.0f, 0.1f), 2.0f, fmt (1, " dB"));
    addF ("eq_tone", "Tone (High Cut)", skewed (2000.0f, 20000.0f, 8000.0f), 20000.0f, fmt (0, " Hz"));

    // Compressor
    addB ("comp_on", "Compressor On", true);
    addF ("comp_thresh", "Comp Threshold", NR (-48.0f, 0.0f, 0.1f), -18.0f, fmt (1, " dB"));
    addF ("comp_ratio", "Ratio", skewed (1.0f, 20.0f, 4.0f), 3.0f, fmt (1, ":1"));
    addF ("comp_attack", "Attack", skewed (0.1f, 100.0f, 10.0f), 8.0f, fmt (1, " ms"));
    addF ("comp_release", "Release", skewed (10.0f, 1000.0f, 150.0f), 120.0f, fmt (0, " ms"));
    addF ("comp_makeup", "Makeup", NR (0.0f, 24.0f, 0.1f), 4.0f, fmt (1, " dB"));

    // De-esser
    addB ("deess_on", "De-Esser On", true);
    addF ("deess_freq", "De-Ess Freq", skewed (3000.0f, 12000.0f, 6500.0f), 6500.0f, fmt (0, " Hz"));
    addF ("deess_thresh", "De-Ess Threshold", NR (-60.0f, 0.0f, 0.1f), -30.0f, fmt (1, " dB"));

    // Saturation
    addB ("sat_on", "Saturation On", false);
    addF ("sat_drive", "Drive", NR (0.0f, 100.0f, 1.0f), 20.0f, fmt (0, "%"));
    addF ("sat_mix", "Sat Mix", NR (0.0f, 100.0f, 1.0f), 30.0f, fmt (0, "%"));

    // Radio
    addB ("radio_on", "Radio On", false);
    addF ("radio_band", "Radio Band", NR (0.0f, 100.0f, 1.0f), 50.0f, fmt (0, "%"));
    addF ("radio_drive", "Radio Drive", NR (0.0f, 100.0f, 1.0f), 30.0f, fmt (0, "%"));
    addF ("radio_noise", "Radio Noise", NR (0.0f, 100.0f, 1.0f), 15.0f, fmt (0, "%"));
    addF ("radio_mix", "Radio Mix", NR (0.0f, 100.0f, 1.0f), 100.0f, fmt (0, "%"));

    // Doubler
    addB ("dbl_on", "Doubler On", false);
    addF ("dbl_width", "Double Width", NR (0.0f, 100.0f, 1.0f), 35.0f, fmt (0, "%"));
    addF ("dbl_detune", "Double Detune", NR (0.0f, 100.0f, 1.0f), 40.0f, fmt (0, "%"));

    // Delay
    addB ("dly_on", "Delay On", false);
    layout.add (std::make_unique<APC> (juce::ParameterID { "dly_time", v }, "Delay Time", delayDivisions, 5));
    addF ("dly_feedback", "Feedback", NR (0.0f, 95.0f, 1.0f), 30.0f, fmt (0, "%"));
    addF ("dly_tone", "Delay Tone", skewed (1000.0f, 20000.0f, 5000.0f), 5000.0f, fmt (0, " Hz"));
    addF ("dly_mix", "Delay Mix", NR (0.0f, 100.0f, 1.0f), 15.0f, fmt (0, "%"));
    addB ("dly_pingpong", "Ping-Pong", true);

    // Reverb
    addB ("verb_on", "Reverb On", false);
    addF ("verb_size", "Size", NR (0.0f, 100.0f, 1.0f), 50.0f, fmt (0, "%"));
    addF ("verb_damp", "Damping", NR (0.0f, 100.0f, 1.0f), 50.0f, fmt (0, "%"));
    addF ("verb_predelay", "Pre-Delay", NR (0.0f, 150.0f, 1.0f), 20.0f, fmt (0, " ms"));
    addF ("verb_mix", "Reverb Mix", NR (0.0f, 100.0f, 1.0f), 15.0f, fmt (0, "%"));

    // Output
    addF ("out_gain", "Output", NR (-24.0f, 12.0f, 0.1f), 0.0f, fmt (1, " dB"));

    return layout;
}

//==============================================================================
DirteezyVocalChainProcessor::DirteezyVocalChainProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DVC", createLayout()),
      presets (apvts)
{
    for (auto* param : getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param))
            params[withId->getParameterID()] = apvts.getRawParameterValue (withId->getParameterID());

    const char* onIds[numModules] = { "gate_on", "tune_on", "eq_on", "comp_on", "deess_on",
                                      "sat_on", "radio_on", "dbl_on", "dly_on", "verb_on" };
    for (int i = 0; i < numModules; ++i)
        mods[(size_t) i].onParam = params.at (onIds[i]);
}

bool DirteezyVocalChainProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in  != juce::AudioChannelSet::mono() && in  != juce::AudioChannelSet::stereo()) return false;
    return true;
}

void DirteezyVocalChainProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    const int n = std::max (1, samplesPerBlock);
    mono.setSize (1, n);
    scratch.setSize (1, n);
    stereo.setSize (2, n);
    fadeBuf.setSize (1, n);

    gate.prepare (sr);
    tuner.prepare (sr);
    comp.prepare (sr);
    deess.prepare (sr);
    radio.prepare (sr);
    dbl.prepare (sr);
    delay.prepare (sr);
    verb.prepare (sr, n);
    for (auto* b : { &eqLow1, &eqLow2, &eqMud, &eqPres, &eqAir, &eqTone }) b->reset();
    std::fill (std::begin (eqCache), std::end (eqCache), -1.0f);

    for (auto& m : mods)
    {
        m.fade.reset (sr, 0.02);
        const bool on = m.onParam->load() > 0.5f;
        m.fade.setCurrentAndTargetValue (on ? 1.0f : 0.0f);
        m.active = on;
        m.tailLeft = 0;
    }

    outGain.reset (sr, 0.05);
    outGain.setCurrentAndTargetValue (dvc::dbToGain (p ("out_gain")));
}

void DirteezyVocalChainProcessor::updateEq()
{
    const float vals[6] = { p ("eq_lowcut"), p ("eq_mud"), p ("eq_presence"), p ("eq_air"), p ("eq_tone"), (float) sr };
    if (std::equal (std::begin (vals), std::end (vals), std::begin (eqCache))) return;

    using T = dvc::Biquad::Type;
    eqLow1.set (T::HighPass, sr, vals[0], 0.54);
    eqLow2.set (T::HighPass, sr, vals[0], 1.31);     // 4th-order Butterworth low cut
    eqMud.set  (T::Peak, sr, 300.0, 1.0, vals[1]);
    eqPres.set (T::Peak, sr, 3200.0, 0.8, vals[2]);
    eqAir.set  (T::HighShelf, sr, 10000.0, 0.7, vals[3]);
    eqTone.set (T::LowPass, sr, vals[4], 0.707);
    std::copy (std::begin (vals), std::end (vals), std::begin (eqCache));
}

/** Updates a module's on/off ramp. Returns true if it should be processed this block,
    and resets its state (via the caller) when it has just been switched on. */
bool DirteezyVocalChainProcessor::beginModule (ModuleState& m, int numSamples, int tailSamples)
{
    const bool on = m.onParam->load() > 0.5f;
    m.fade.setTargetValue (on ? 1.0f : 0.0f);

    if (on)
    {
        m.tailLeft = tailSamples;
    }
    else if (! m.fade.isSmoothing() && m.fade.getCurrentValue() <= 0.0f)
    {
        if (m.tailLeft <= 0) { m.active = false; return false; }
        m.tailLeft -= numSamples;
    }

    auto* f = fadeBuf.getWritePointer (0);
    for (int i = 0; i < numSamples; ++i) f[i] = m.fade.getNextValue();
    return true;
}

void DirteezyVocalChainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n > mono.getNumSamples())
    {
        // host sent a larger block than promised - grow (rare)
        mono.setSize (1, n, false, false, true);
        scratch.setSize (1, n, false, false, true);
        stereo.setSize (2, n, false, false, true);
        fadeBuf.setSize (1, n, false, false, true);
    }

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();

    // --- sum input to mono: a vocal chain works on one voice ---
    auto* m = mono.getWritePointer (0);
    juce::FloatVectorOperations::clear (m, n);
    for (int ch = 0; ch < numIn; ++ch)
        juce::FloatVectorOperations::addWithMultiply (m, buffer.getReadPointer (ch), 1.0f / (float) numIn, n);

    auto* s = scratch.getWritePointer (0);
    const float* f = fadeBuf.getReadPointer (0);

    auto runInline = [&] (Module id, auto&& resetFn, auto&& processFn)
    {
        auto& ms = mods[(size_t) id];
        const bool wasActive = ms.active;
        if (! beginModule (ms, n, 0)) return;
        if (! wasActive) { resetFn(); ms.active = true; }

        juce::FloatVectorOperations::copy (s, m, n);
        processFn (s);
        for (int i = 0; i < n; ++i)
            m[i] += f[i] * (s[i] - m[i]);
    };

    runInline (mGate, [&] { gate.reset(); },
               [&] (float* x) { gate.process (x, n, p ("gate_thresh"), p ("gate_release")); });

    runInline (mTune, [&] { tuner.reset(); },
               [&] (float* x) { tuner.process (x, n, (int) p ("tune_key"), (int) p ("tune_scale"),
                                               p ("tune_speed"), p ("tune_strength") * 0.01f); });

    updateEq();
    runInline (mEq, [&] { for (auto* b : { &eqLow1, &eqLow2, &eqMud, &eqPres, &eqAir, &eqTone }) b->reset(); },
               [&] (float* x)
               {
                   const bool tone = p ("eq_tone") < 19900.0f;
                   for (int i = 0; i < n; ++i)
                   {
                       float y = eqLow2.process (eqLow1.process (x[i]));
                       y = eqAir.process (eqPres.process (eqMud.process (y)));
                       x[i] = tone ? eqTone.process (y) : y;
                   }
               });

    runInline (mComp, [&] { comp.reset(); },
               [&] (float* x) { comp.process (x, n, p ("comp_thresh"), p ("comp_ratio"), p ("comp_attack"),
                                              p ("comp_release"), p ("comp_makeup")); });
    if (! mods[mComp].active) comp.gainReduction.store (0.0f);

    runInline (mDeess, [&] { deess.reset(); },
               [&] (float* x) { deess.process (x, n, p ("deess_freq"), p ("deess_thresh")); });

    runInline (mSat, [] {},
               [&] (float* x) { sat.process (x, n, p ("sat_drive") * 0.01f, p ("sat_mix") * 0.01f); });

    runInline (mRadio, [&] { radio.reset(); },
               [&] (float* x) { radio.process (x, n, p ("radio_band") * 0.01f, p ("radio_drive") * 0.01f,
                                               p ("radio_noise") * 0.01f, p ("radio_mix") * 0.01f); });

    // --- stereo section ---
    auto* L = stereo.getWritePointer (0);
    auto* R = stereo.getWritePointer (1);
    juce::FloatVectorOperations::copy (L, m, n);
    juce::FloatVectorOperations::copy (R, m, n);

    auto runSend = [&] (Module id, int tail, auto&& resetFn, auto&& processFn)
    {
        auto& ms = mods[(size_t) id];
        const bool wasActive = ms.active;
        if (! beginModule (ms, n, tail)) return;
        if (! wasActive) { resetFn(); ms.active = true; }
        processFn();
    };

    runSend (mDbl, 0, [&] { dbl.reset(); },
             [&] { dbl.process (m, L, R, n, p ("dbl_width") * 0.01f, p ("dbl_detune") * 0.01f, f); });

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                bpm = juce::jlimit (30.0, 300.0, *b);

    const int div = juce::jlimit (0, (int) std::size (kDivisionBeats) - 1, (int) p ("dly_time"));
    const float delaySamples = (float) (kDivisionBeats[div] * 60.0 / bpm * sr);
    runSend (mDly, (int) (sr * 8.0), [&] { delay.reset(); },
             [&] { delay.process (L, R, n, delaySamples, p ("dly_feedback") * 0.01f, p ("dly_tone"),
                                  p ("dly_mix") * 0.01f, p ("dly_pingpong") > 0.5f, f); });

    runSend (mVerb, (int) (sr * 6.0), [&] { verb.reset(); },
             [&] { verb.process (L, R, n, p ("verb_size") * 0.01f, p ("verb_damp") * 0.01f,
                                 p ("verb_predelay"), p ("verb_mix") * 0.01f, f); });

    // --- output ---
    outGain.setTargetValue (dvc::dbToGain (p ("out_gain")));
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        L[i] *= g; R[i] *= g;
    }

    if (numOut >= 2)
    {
        buffer.copyFrom (0, 0, L, n);
        buffer.copyFrom (1, 0, R, n);
        for (int ch = 2; ch < numOut; ++ch) buffer.clear (ch, 0, n);
    }
    else if (numOut == 1)
    {
        auto* o = buffer.getWritePointer (0);
        for (int i = 0; i < n; ++i) o[i] = 0.5f * (L[i] + R[i]);
    }
}

//==============================================================================
void DirteezyVocalChainProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DirteezyVocalChainProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DirteezyVocalChainProcessor::createEditor()
{
    return new DirteezyVocalChainEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DirteezyVocalChainProcessor();
}
