#include "SpectrumView.h"

namespace
{
constexpr float kFMin = 20.f;
constexpr float kFMax = 20000.f;
}

SpectrumView::SpectrumView (fD1STAudioProcessor& p)
    : proc (p)
{
    startTimerHz (24);
}

SpectrumView::~SpectrumView()
{
    stopTimer();
}

void SpectrumView::visibilityChanged()
{
    if (isShowing())
        startTimerHz (24);
    else
        stopTimer();
}

float SpectrumView::xToHz (float x) const
{
    const float w = (float) juce::jmax (1, getWidth());
    return kFMin * std::pow (kFMax / kFMin, juce::jlimit (0.f, 1.f, x / w));
}

float SpectrumView::hzToX (float hz) const
{
    const float w = (float) juce::jmax (1, getWidth());
    const float n = std::log (juce::jlimit (kFMin, kFMax, hz) / kFMin) / std::log (kFMax / kFMin);
    return n * w;
}

int SpectrumView::hitSplit (float x) const
{
    const float x1 = hzToX (proc.apvts.getRawParameterValue (ParamID::xover1_hz)->load());
    const float x2 = hzToX (proc.apvts.getRawParameterValue (ParamID::xover2_hz)->load());
    if (std::abs (x - x1) <= 8.f)
        return 0;
    if (std::abs (x - x2) <= 8.f)
        return 1;
    return -1;
}

int SpectrumView::bandAtX (float x) const
{
    const float x1 = hzToX (proc.apvts.getRawParameterValue (ParamID::xover1_hz)->load());
    const float x2 = hzToX (proc.apvts.getRawParameterValue (ParamID::xover2_hz)->load());
    if (x < x1)
        return 0;
    if (x < x2)
        return 1;
    return 2;
}

void SpectrumView::setSplitHz (int which, float hz)
{
    float f1 = proc.apvts.getRawParameterValue (ParamID::xover1_hz)->load();
    float f2 = proc.apvts.getRawParameterValue (ParamID::xover2_hz)->load();
    if (which == 0)
        f1 = hz;
    else
        f2 = hz;
    Bands::clampSplits (f1, f2);
    auto set = [&] (const char* id, float v)
    {
        if (auto* p = proc.apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    set (ParamID::xover1_hz, f1);
    set (ParamID::xover2_hz, f2);
}

void SpectrumView::copyProbe()
{
    const int w = proc.probeWrite.load (std::memory_order_acquire);
    const int mask = fD1STAudioProcessor::kProbeCap - 1;
    for (int i = 0; i < kN; ++i)
    {
        const int idx = (w - kN + i) & mask;
        inTime[(size_t) i] = proc.probeIn[(size_t) idx];
        outTime[(size_t) i] = proc.probeOut[(size_t) idx];
    }

    inFft.fill (0.f);
    outFft.fill (0.f);
    for (int i = 0; i < kN; ++i)
    {
        const float win = 0.5f * (1.f - std::cos (6.28318530718f * (float) i / (float) (kN - 1)));
        inFft[(size_t) i] = inTime[(size_t) i] * win;
        outFft[(size_t) i] = outTime[(size_t) i] * win;
    }

    fft.performFrequencyOnlyForwardTransform (inFft.data(), true);
    fft.performFrequencyOnlyForwardTransform (outFft.data(), true);

    const int bins = kN / 2;
    // Hann coherent gain 0.5; unnormalised bin ~ A*N/4 for a 0 dBFS sine.
    const float norm = 4.f / (float) kN;
    for (int i = 0; i < bins; ++i)
    {
        const float inN = inFft[(size_t) i] * norm;
        const float outN = outFft[(size_t) i] * norm;
        inMag[(size_t) i] = juce::jmax (inN, inMag[(size_t) i] * 0.82f);
        outMag[(size_t) i] = juce::jmax (outN, outMag[(size_t) i] * 0.82f);
    }
}

void SpectrumView::timerCallback()
{
    copyProbe();
    repaint();
}

void SpectrumView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (fd1st::kWell);
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (fd1st::kBlack.withAlpha (0.55f));
    g.fillRoundedRectangle (r.reduced (1.f), 5.f);

    const float w = r.getWidth();
    const float h = r.getHeight();
    const float sr = (float) juce::jmax (1.0, proc.getSampleRate());
    const int bins = kN / 2;

    auto magY = [h] (float mag)
    {
        const float db = juce::Decibels::gainToDecibels (mag, -72.f);
        return juce::jmap (db, -72.f, 0.f, h - 2.f, 3.f);
    };

    const float x1 = hzToX (proc.apvts.getRawParameterValue (ParamID::xover1_hz)->load());
    const float x2 = hzToX (proc.apvts.getRawParameterValue (ParamID::xover2_hz)->load());
    const float selL[] { 0.f, x1, x2 };
    const float selR[] { x1, x2, w };
    g.setColour (fd1st::kEmerald.withAlpha (0.10f));
    g.fillRect (selL[selectedBand], 0.f, juce::jmax (1.f, selR[selectedBand] - selL[selectedBand]), h);

    juce::Path dryFill, wetFill, wetLine;
    bool first = true;
    float lastX = 0.f;
    for (int i = 1; i < bins; ++i)
    {
        const float hz = (float) i * sr / (float) kN;
        if (hz < kFMin || hz > kFMax)
            continue;
        const float x = hzToX (hz);
        const float yIn = magY (inMag[(size_t) i]);
        const float yOut = magY (outMag[(size_t) i]);
        lastX = x;
        if (first)
        {
            dryFill.startNewSubPath (x, h);
            dryFill.lineTo (x, yIn);
            wetFill.startNewSubPath (x, h);
            wetFill.lineTo (x, yOut);
            wetLine.startNewSubPath (x, yOut);
            first = false;
        }
        else
        {
            dryFill.lineTo (x, yIn);
            wetFill.lineTo (x, yOut);
            wetLine.lineTo (x, yOut);
        }
    }
    if (! first)
    {
        dryFill.lineTo (lastX, h);
        dryFill.closeSubPath();
        wetFill.lineTo (lastX, h);
        wetFill.closeSubPath();
        // Dry sits dark underneath; wet is a lighter wash with a sharp edge.
        g.setColour (fd1st::kForest.withAlpha (0.92f));
        g.fillPath (dryFill);
        g.setColour (fd1st::kSage.withAlpha (0.45f));
        g.fillPath (wetFill);
        g.setColour (fd1st::kWhite);
        g.strokePath (wetLine, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    auto drawSplit = [&] (float x)
    {
        g.setColour (fd1st::kSage.withAlpha (0.85f));
        const float dash[] { 4.f, 4.f };
        g.drawDashedLine ({ x, 4.f, x, h - 4.f }, dash, 2, 1.2f);
        g.setColour (fd1st::kWhite.withAlpha (0.9f));
        g.fillRoundedRectangle (x - 5.f, 6.f, 10.f, 8.f, 2.f);
    };
    drawSplit (x1);
    drawSplit (x2);
}

void SpectrumView::mouseDown (const juce::MouseEvent& e)
{
    dragSplit = hitSplit ((float) e.x);
    if (dragSplit < 0)
    {
        selectedBand = bandAtX ((float) e.x);
        if (onBandPicked)
            onBandPicked (selectedBand);
        repaint();
    }
}

void SpectrumView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragSplit >= 0)
        setSplitHz (dragSplit, xToHz ((float) e.x));
}

void SpectrumView::mouseUp (const juce::MouseEvent&)
{
    dragSplit = -1;
}
