// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include "VizView.h"
#include "GorgeTheme.h"

namespace
{
    // same colours as the mod pills
    const juce::Colour kPalette[5] = {
        juce::Colour (0xffA6886E), // PITCH  orange
        juce::Colour (0xff6E8EA6), // AMP    blue
        juce::Colour (0xff8E6EA6), // BPF-L  purple
        juce::Colour (0xff6EA6A0), // BPF-M  teal
        juce::Colour (0xffA66E80), // BPF-H  pink
    };

    juce::Colour paletteAt (float t)
    {
        t = juce::jlimit (0.0f, 1.0f, t) * 4.0f;
        int seg = juce::jmin (3, (int) t);
        float f = t - (float) seg;
        return kPalette[(size_t) seg].interpolatedWith (kPalette[(size_t) seg + 1], f);
    }

    juce::Colour scaleColour (juce::Colour c, float s)
    {
        return juce::Colour::fromFloatRGBA (
            juce::jlimit (0.0f, 1.0f, c.getFloatRed()   * s),
            juce::jlimit (0.0f, 1.0f, c.getFloatGreen() * s),
            juce::jlimit (0.0f, 1.0f, c.getFloatBlue()  * s),
            1.0f);
    }
}

VizView::VizView (GORGEAudioProcessor& processor)
    : processorRef (processor)
{
    startTimerHz (30);
}

VizView::~VizView()
{
    stopTimer();
}

void VizView::timerCallback()
{
    repaint();
}

void VizView::paint (juce::Graphics& g)
{
    const juce::Colour bg = GorgeTheme::isDark.load() ? juce::Colour(0xff2a2926) : juce::Colour(0xffd3d0c9);
    g.fillAll (bg);

    const float w = (float) getWidth();
    const float h = (float) getHeight();
    if (w <= 0.0f || h <= 0.0f)
        return;

    // smooth frame to frame so the bars don't jump
    std::array<float, kWaveBins> freshBins {};
    processorRef.getVizSnapshot (freshBins.data(), kWaveBins);
    constexpr float kWaveSmoothCoeff = 0.14f;
    float rawPeak = 0.0f;
    for (size_t i = 0; i < kWaveBins; ++i)
    {
        waveBins[i] += (freshBins[i] - waveBins[i]) * kWaveSmoothCoeff;
        rawPeak = std::max (rawPeak, std::abs (freshBins[i]));
    }

    // auto-gain so quiet input still fills the display
    constexpr float kPeakAttack  = 0.15f;
    constexpr float kPeakRelease = 0.04f;
    constexpr float kPeakFloor   = 0.02f;
    constexpr float kAmpGainMax  = 40.0f;
    const float peakCoeff = rawPeak > peakEnvelope ? kPeakAttack : kPeakRelease;
    peakEnvelope += (rawPeak - peakEnvelope) * peakCoeff;
    const float ampGain = juce::jlimit (1.0f, kAmpGainMax, 1.0f / std::max (peakEnvelope, kPeakFloor));

    const float targetLevel = processorRef.getVizLevel();
    smoothedLevel += (targetLevel - smoothedLevel) * 0.25f;
    const float levelBoost = 0.94f + 0.10f * smoothedLevel;

    constexpr int kNumBars = 44;
    const float cellW = w / (float) kNumBars;

    auto ampAt = [this] (float idx) -> float
    {
        // linear interpolation
        const float cx  = juce::jlimit (0.0f, 1.0f, (idx + 0.5f) / (float) kNumBars);
        const float pos = cx * (float) (kWaveBins - 1);
        const int   i0  = (int) pos;
        const int   i1  = juce::jmin (i0 + 1, kWaveBins - 1);
        const float frac = pos - (float) i0;
        return std::abs (waveBins[(size_t) i0] * (1.0f - frac) + waveBins[(size_t) i1] * frac);
    };

    for (int i = 0; i < kNumBars; ++i)
    {
        const float barCX = ((float) i + 0.5f) / (float) kNumBars;

        // 3-tap smoothing
        float amp = (ampAt ((float) i - 1.0f) + ampAt ((float) i) * 2.0f + ampAt ((float) i + 1.0f)) * 0.25f;
        amp = juce::jlimit (0.0f, 1.0f, amp * ampGain);
        amp = std::pow (amp, 0.65f);

        const float restHalf = 0.014f * h; // min height
        const float halfH    = restHalf + amp * 0.34f * h;

        const float barW    = cellW * 0.72f;
        const float cx      = barCX * w;
        const float cy      = h * 0.5f;
        const float cornerR = juce::jmin (barW * 0.5f, halfH) * 0.9f;

        // bright at the tips, dim in the middle
        const juce::Colour hue    = paletteAt (barCX);
        const juce::Colour dimHue = scaleColour (hue, 0.72f);
        const juce::Colour dim    = bg.interpolatedWith (dimHue, 0.55f);

        juce::ColourGradient grad (
            scaleColour (hue, levelBoost), cx, cy - halfH,
            scaleColour (hue, levelBoost), cx, cy + halfH,
            false);
        grad.addColour (0.5, scaleColour (dim, levelBoost));

        g.setGradientFill (grad);
        g.fillRoundedRectangle (cx - barW * 0.5f, cy - halfH, barW, halfH * 2.0f, cornerR);
    }
}
