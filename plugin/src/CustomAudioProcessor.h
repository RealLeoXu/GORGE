#pragma once
// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include <JuceHeader.h>
#include "RNBO_JuceAudioProcessor.h"
#include <array>
#include <atomic>

class GORGEAudioProcessor : public RNBO::JuceAudioProcessor
{
public:
    GORGEAudioProcessor(
        const nlohmann::json& desc,
        const nlohmann::json& presets,
        const RNBO::BinaryData& data
    );
    ~GORGEAudioProcessor() override = default;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GORGE"; }

    juce::RangedAudioParameter* findParam(const juce::String& id)
    {
        for (auto* p : getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(p))
                if (rp->getParameterID() == id)
                    return rp;
        return nullptr;
    }

    // User preset folder. Seeded from inside the plugin because Logic's
    // sandbox can redirect this path.
    static juce::File presetsDirectory();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    // output limiter, coeffs set in prepareToPlay
    float limiterGain         = 1.0f;
    float limiterAttackCoeff  = 0.977f;   // overwritten in prepareToPlay
    float limiterReleaseCoeff = 0.99989f;

    // Waveform tap for VizView. Lock-free on purpose, a torn read only
    // affects the display. Fixed size (power of 2) so it never reallocates
    // and wraps with a bitmask.
    static constexpr int kVizRingSize = 262144;  // 2^18

    // peak per bin over the last ~1s
    int   getVizSnapshot(float* dest, int numBins) const;
    float getVizLevel() const { return vizLevel.load(std::memory_order_relaxed); }

private:
    std::array<float, kVizRingSize> vizRing {};
    std::atomic<int>   vizWritePos      { 0 };
    std::atomic<int>   vizWindowSamples { 44100 };  // ~1s, recomputed in prepareToPlay
    std::atomic<float> vizLevel    { 0.0f };
    float vizLevelAttackCoeff  = 0.6f;    // overwritten in prepareToPlay
    float vizLevelReleaseCoeff = 0.999f;  // overwritten in prepareToPlay

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GORGEAudioProcessor)
};
