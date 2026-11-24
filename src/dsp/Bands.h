#pragma once

#include <JuceHeader.h>
#include <cmath>

// Complementary LR24 three-way. Glow = tanh drive + mix vs the dry band.
struct Bands
{
    static constexpr float kMinHz = 20.f;
    static constexpr float kMaxHz = 20000.f;
    static constexpr float kMinRatio = 1.122462048f; // 2^(1/6)

    juce::dsp::LinkwitzRileyFilter<float> split1, split2;

    void prepare (double sr, int block)
    {
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, block), 2 };
        split1.prepare (spec);
        split2.prepare (spec);
    }

    static void clampSplits (float& f1, float& f2)
    {
        f1 = juce::jlimit (kMinHz, kMaxHz / kMinRatio, f1);
        f2 = juce::jlimit (f1 * kMinRatio, kMaxHz, f2);
    }

    void setCuts (float f1, float f2)
    {
        clampSplits (f1, f2);
        split1.setCutoffFrequency (f1);
        split2.setCutoffFrequency (f2);
    }

    static float glow (float x, float driveLin, float mix)
    {
        const float wet = std::tanh (x * driveLin);
        return x + mix * (wet - x);
    }

    void processSample (int ch, float in, float drive[3], float mix[3], float& out)
    {
        float lo = 0.f, rest = 0.f;
        split1.processSample (ch, in, lo, rest);
        float mid = 0.f, hi = 0.f;
        split2.processSample (ch, rest, mid, hi);
        out = glow (lo, drive[0], mix[0])
            + glow (mid, drive[1], mix[1])
            + glow (hi, drive[2], mix[2]);
    }
};
