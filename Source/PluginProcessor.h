#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP.h"
#include "PresetManager.h"

class DirteezyVocalChainProcessor : public juce::AudioProcessor
{
public:
    DirteezyVocalChainProcessor();
    ~DirteezyVocalChainProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Dirteezy Vocal Chain"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;

    dvc::PitchCorrector tuner;
    dvc::Compressor     comp;

    static const juce::StringArray delayDivisions;

private:
    enum Module { mGate, mTune, mEq, mComp, mDeess, mSat, mRadio, mDbl, mDly, mVerb, numModules };

    struct ModuleState
    {
        juce::SmoothedValue<float> fade;
        std::atomic<float>* onParam = nullptr;
        bool active = false;      // currently being processed
        int  tailLeft = 0;        // samples left to keep processing after switching off
    };

    float p (const char* id) const { return params.at (id)->load(); }
    void updateEq();
    bool beginModule (ModuleState& m, int numSamples, int tailSamples);

    std::map<juce::String, std::atomic<float>*> params;
    std::array<ModuleState, numModules> mods;

    dvc::Gate        gate;
    dvc::Biquad      eqLow1, eqLow2, eqMud, eqPres, eqAir, eqTone;
    dvc::DeEsser     deess;
    dvc::Saturator   sat;
    dvc::RadioFX     radio;
    dvc::Doubler     dbl;
    dvc::StereoDelay delay;
    dvc::ReverbFX    verb;

    juce::AudioBuffer<float> mono, scratch, stereo, fadeBuf;
    juce::SmoothedValue<float> outGain;
    double sr = 44100.0;
    float eqCache[6] = { -1, -1, -1, -1, -1, -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DirteezyVocalChainProcessor)
};
