#pragma once

#include "dsp/Bands.h"
#include "parameters/ParameterLayout.h"
#include <JuceHeader.h>
#include <array>
#include <atomic>

class fD1STAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kProbeN   = 2048;
    static constexpr int kProbeCap = 4096;

    fD1STAudioProcessor();
    ~fD1STAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { prepared = false; }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "fD1ST"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    int runSelfTest();

    std::array<float, kProbeCap> probeIn {}, probeOut {};
    std::atomic<int> probeWrite { 0 };

private:
    void maybeSelfTest();
    float loadParam (const char* id, float fallback) const;

    Bands bands;
    juce::SmoothedValue<float> outSmooth;
    juce::SmoothedValue<float> driveSmooth[3];
    juce::SmoothedValue<float> mixSmooth[3];
    bool selfTestRan = false;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (fD1STAudioProcessor)
};
