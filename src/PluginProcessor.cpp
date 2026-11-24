#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <cstdlib>

fD1STAudioProcessor::fD1STAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    maybeSelfTest();
}

float fD1STAudioProcessor::loadParam (const char* id, float fallback) const
{
    if (auto* p = apvts.getRawParameterValue (id))
        return p->load();
    return fallback;
}

void fD1STAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ScopedNoDenormals noDenormals;
    bands.prepare (sampleRate, samplesPerBlock);

    const double sr = sampleRate;
    outSmooth.reset (sr, 0.02);
    outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (loadParam (ParamID::out_db, 0.f)));

    for (int i = 0; i < 3; ++i)
    {
        driveSmooth[i].reset (sr, 0.02);
        mixSmooth[i].reset (sr, 0.02);
        driveSmooth[i].setCurrentAndTargetValue (
            juce::Decibels::decibelsToGain (loadParam (ParamID::kDriveIds[i], 0.f)));
        mixSmooth[i].setCurrentAndTargetValue (loadParam (ParamID::kMixIds[i], 1.f));
    }

    float f1 = loadParam (ParamID::xover1_hz, 200.f);
    float f2 = loadParam (ParamID::xover2_hz, 2000.f);
    bands.setCuts (f1, f2);
    prepared = true;
}

bool fD1STAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void fD1STAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (! prepared)
        return;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const int n = buffer.getNumSamples();
    const int nCh = juce::jmin (2, buffer.getNumChannels());

    float f1 = loadParam (ParamID::xover1_hz, 200.f);
    float f2 = loadParam (ParamID::xover2_hz, 2000.f);
    bands.setCuts (f1, f2);

    outSmooth.setTargetValue (juce::Decibels::decibelsToGain (loadParam (ParamID::out_db, 0.f)));
    for (int i = 0; i < 3; ++i)
    {
        driveSmooth[i].setTargetValue (
            juce::Decibels::decibelsToGain (loadParam (ParamID::kDriveIds[i], 0.f)));
        mixSmooth[i].setTargetValue (loadParam (ParamID::kMixIds[i], 1.f));
    }

    auto* L = nCh > 0 ? buffer.getWritePointer (0) : nullptr;
    auto* R = nCh > 1 ? buffer.getWritePointer (1) : nullptr;
    int w = probeWrite.load (std::memory_order_relaxed);

    for (int i = 0; i < n; ++i)
    {
        const float inL = L != nullptr ? L[i] : 0.f;
        const float inR = R != nullptr ? R[i] : inL;
        probeIn[(size_t) w] = 0.5f * (inL + inR);

        float drive[3], mix[3];
        for (int b = 0; b < 3; ++b)
        {
            drive[b] = driveSmooth[b].getNextValue();
            mix[b] = mixSmooth[b].getNextValue();
        }

        float outL = 0.f, outR = 0.f;
        bands.processSample (0, inL, drive, mix, outL);
        if (nCh > 1)
            bands.processSample (1, inR, drive, mix, outR);
        else
            outR = outL;

        const float g = outSmooth.getNextValue();
        outL *= g;
        outR *= g;
        if (L != nullptr) L[i] = outL;
        if (R != nullptr) R[i] = outR;

        probeOut[(size_t) w] = 0.5f * (outL + outR);
        w = (w + 1) & (kProbeCap - 1);
    }

    probeWrite.store (w, std::memory_order_release);
}

void fD1STAudioProcessor::maybeSelfTest()
{
    if (selfTestRan)
        return;
    const auto args = juce::JUCEApplicationBase::getCommandLineParameterArray();
    if (! args.contains ("--self-test"))
        return;
    selfTestRan = true;
    std::exit (runSelfTest());
}

static void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float v)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (v));
}

static float rmsOf (const juce::AudioBuffer<float>& b)
{
    double s = 0.0;
    const int n = b.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float x = b.getSample (0, i);
        s += (double) x * (double) x;
    }
    return n > 0 ? (float) std::sqrt (s / (double) n) : 0.f;
}

static void fillSine (juce::AudioBuffer<float>& b, double sr, float hz, float amp)
{
    const int n = b.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float s = amp * std::sin (6.28318530718f * hz * (float) i / (float) sr);
        b.setSample (0, i, s);
        b.setSample (1, i, s);
    }
}

int fD1STAudioProcessor::runSelfTest()
{
    const double sr = 48000.0;
    const int n = 2048;
    prepareToPlay (sr, n);
    juce::MidiBuffer midi;

    auto settle = [&] (juce::AudioBuffer<float>& b)
    {
        for (int k = 0; k < 4; ++k)
            processBlock (b, midi);
    };

    {
        juce::AudioBuffer<float> b (2, n);
        b.clear();
        processBlock (b, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
                if (std::abs (b.getSample (ch, i)) > 1.0e-6f)
                    return 1;
    }

    setParam (apvts, ParamID::out_db, 0.f);
    setParam (apvts, ParamID::xover1_hz, 200.f);
    setParam (apvts, ParamID::xover2_hz, 2000.f);
    for (int i = 0; i < 3; ++i)
    {
        setParam (apvts, ParamID::kDriveIds[i], 0.f);
        setParam (apvts, ParamID::kMixIds[i], 1.f);
    }
    prepareToPlay (sr, n);

    {
        juce::AudioBuffer<float> b (2, n);
        fillSine (b, sr, 440.f, 0.1f);
        const float inRms = rmsOf (b);
        settle (b);
        fillSine (b, sr, 440.f, 0.1f);
        processBlock (b, midi);
        const float outRms = rmsOf (b);
        if (! std::isfinite (outRms) || std::abs (juce::Decibels::gainToDecibels (outRms / inRms)) > 1.5f)
            return 2;
    }

    {
        juce::AudioBuffer<float> b (2, n);
        for (int i = 0; i < n; ++i)
        {
            b.setSample (0, i, 0.5f);
            b.setSample (1, i, 0.5f);
        }
        processBlock (b, midi);
        for (int i = 0; i < n; ++i)
            if (! std::isfinite (b.getSample (0, i)) || std::abs (b.getSample (0, i)) > 2.f)
                return 3;
    }

    setParam (apvts, ParamID::b1_drive_db, 24.f);
    prepareToPlay (sr, n);

    float rms100 = 0.f, rms1k = 0.f;
    {
        juce::AudioBuffer<float> b (2, n);
        fillSine (b, sr, 100.f, 0.2f);
        settle (b);
        fillSine (b, sr, 100.f, 0.2f);
        processBlock (b, midi);
        rms100 = rmsOf (b);
    }
    {
        juce::AudioBuffer<float> b (2, n);
        fillSine (b, sr, 1000.f, 0.2f);
        settle (b);
        fillSine (b, sr, 1000.f, 0.2f);
        processBlock (b, midi);
        rms1k = rmsOf (b);
    }
    if (! (rms1k > rms100 * 1.5f))
        return 4;

    return 0;
}

void fD1STAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void fD1STAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto s = juce::ValueTree::fromXml (*xml);
        if (s.hasType (apvts.state.getType()))
            apvts.replaceState (s);
    }
}

juce::AudioProcessorEditor* fD1STAudioProcessor::createEditor()
{
    return new fD1STAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new fD1STAudioProcessor();
}
