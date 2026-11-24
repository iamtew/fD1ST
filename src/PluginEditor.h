#pragma once

#include "PluginProcessor.h"
#include "ui/SpectrumView.h"
#include "ui/Theme.h"

class fD1STAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit fD1STAudioProcessorEditor (fD1STAudioProcessor&);
    ~fD1STAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void attachBand (int band);
    void styleKnob (juce::Slider&);

    fD1STAudioProcessor& proc;
    juce::Image logo;
    juce::Label title, spoken;
    SpectrumView spectrum;
    juce::TextButton bandBtn[3];
    juce::Slider drive, mix, out;
    juce::Label driveLabel, mixLabel, outLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAtt, mixAtt, outAtt;
    int band = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (fD1STAudioProcessorEditor)
};
