#pragma once

#include "../PluginProcessor.h"
#include "Theme.h"
#include <array>
#include <functional>

class SpectrumView : public juce::Component, private juce::Timer
{
public:
    explicit SpectrumView (fD1STAudioProcessor&);
    ~SpectrumView() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void visibilityChanged() override;

    std::function<void (int)> onBandPicked;
    int selectedBand = 1;

private:
    void timerCallback() override;
    void copyProbe();
    float xToHz (float x) const;
    float hzToX (float hz) const;
    int hitSplit (float x) const;
    int bandAtX (float x) const;
    void setSplitHz (int which, float hz);

    fD1STAudioProcessor& proc;
    juce::dsp::FFT fft { 11 };
    static constexpr int kN = 2048;
    std::array<float, kN> inTime {}, outTime {}, inMag {}, outMag {}, peaks {};
    std::array<float, kN * 2> inFft {}, outFft {};
    int dragSplit = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumView)
};
