#pragma once

#include "ParameterIDs.h"
#include <JuceHeader.h>

inline juce::NormalisableRange<float> logHzRange()
{
    return { 20.f, 20000.f, 0.1f, 0.3f };
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto dbText = [] (float v, int) { return juce::String (v, 1) + " dB"; };
    auto hzText = [] (float v, int)
    {
        if (v >= 1000.f)
            return juce::String (v / 1000.f, 2) + " kHz";
        return juce::String (v, 1) + " Hz";
    };
    auto mixText = [] (float v, int) { return juce::String (juce::roundToInt (v * 100.f)) + "%"; };

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::out_db, 1 },
        "Out",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f),
        0.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbText)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::xover1_hz, 1 },
        "Split 1",
        logHzRange(),
        200.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzText)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::xover2_hz, 1 },
        "Split 2",
        logHzRange(),
        2000.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzText)));

    const char* driveNames[] { "Lo Drive", "Mid Drive", "Hi Drive" };
    const char* mixNames[]   { "Lo Mix", "Mid Mix", "Hi Mix" };
    for (int i = 0; i < 3; ++i)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamID::kDriveIds[i], 1 },
            driveNames[i],
            juce::NormalisableRange<float> (0.f, 36.f, 0.1f),
            0.f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbText)));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamID::kMixIds[i], 1 },
            mixNames[i],
            juce::NormalisableRange<float> (0.f, 1.f, 0.01f),
            1.f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (mixText)));
    }

    return { p.begin(), p.end() };
}
