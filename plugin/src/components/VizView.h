#pragma once
// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include <JuceHeader.h>
#include "../CustomAudioProcessor.h"

// Plain 2D painting, not OpenGL: a GL context draws on top of everything,
// which hid the dragged mod pill.
class VizView : public juce::Component,
                private juce::Timer
{
public:
    explicit VizView(GORGEAudioProcessor& processor);
    ~VizView() override;

    void paint(juce::Graphics& g) override;

private:
    void timerCallback() override;

    GORGEAudioProcessor& processorRef;

    // smoothed waveform bins
    static constexpr int kWaveBins = 512;
    std::array<float, kWaveBins> waveBins {};

    float smoothedLevel = 0.0f;
    float peakEnvelope  = 0.0f;   // for auto-gain

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VizView)
};
