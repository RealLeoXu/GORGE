// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include "CustomAudioProcessor.h"
#include "CustomAudioEditor.h"

juce::File GORGEAudioProcessor::presetsDirectory()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("GORGE").getChildFile("Presets");
    dir.createDirectory();
    return dir;
}

GORGEAudioProcessor::GORGEAudioProcessor(
    const nlohmann::json& desc,
    const nlohmann::json& presets,
    const RNBO::BinaryData& data
) : RNBO::JuceAudioProcessor(desc, presets, data)
{
    // first run: copy factory presets into the user preset folder
    auto dir = presetsDirectory();
    if (dir.getNumberOfChildFiles(juce::File::findFiles, "*.json") == 0 && presets.is_array())
    {
        for (auto& entry : presets)
        {
            if (!entry.contains("name") || !entry.contains("preset")) continue;
            juce::String safe = juce::File::createLegalFileName(
                juce::String(entry["name"].get<std::string>()));
            if (safe.isEmpty()) continue;
            dir.getChildFile(safe + ".json").replaceWithText(entry["preset"].dump());
        }
    }
}

void GORGEAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    RNBO::JuceAudioProcessor::prepareToPlay(sampleRate, samplesPerBlock);
    // no lookahead on purpose: live vocal input, latency matters more
    limiterAttackCoeff  = (float)std::exp(-1.0 / (0.0001 * sampleRate));  // 0.1 ms attack
    limiterReleaseCoeff = (float)std::exp(-1.0 / (0.150 * sampleRate));  // 150 ms release
    limiterGain = 1.0f;

    vizLevelAttackCoeff  = (float)std::exp(-1.0 / (0.005 * sampleRate));  // 5 ms attack
    vizLevelReleaseCoeff = (float)std::exp(-1.0 / (0.200 * sampleRate));  // 200 ms release

    // ~1s of history for the waveform display
    const int oneSecond = (int)std::min((double)kVizRingSize, sampleRate * 1.0);
    vizWindowSamples.store(oneSecond, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* GORGEAudioProcessor::createEditor()
{
    return new GORGEAudioEditor(*this);
}

void GORGEAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Max turns on FTZ/DAZ but a JUCE plugin doesn't. Without this the
    // filters decay into denormals and the sound gets muffled over time.
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    if (buffer.getNumChannels() > 0)
    {
        RNBO::JuceAudioProcessor::processBlock(buffer, midi);

        // peak limiter, 0.1ms / 150ms, -0.5 dBFS
        const float kThresh = 0.944f;  // -0.5 dBFS
        const int   numCh   = buffer.getNumChannels();
        auto* const* channelData = buffer.getArrayOfWritePointers();

        int   writeIdx = vizWritePos.load(std::memory_order_relaxed);
        float curLevel = vizLevel.load(std::memory_order_relaxed);

        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                peak = std::max(peak, std::abs(channelData[ch][i]));

            float targetGain = peak > kThresh ? kThresh / peak : 1.0f;
            float coeff      = targetGain < limiterGain ? limiterAttackCoeff : limiterReleaseCoeff;
            limiterGain      = coeff * limiterGain + (1.0f - coeff) * targetGain;
            limiterGain      = std::min(limiterGain, 1.0f);

            // mono tap + level envelope for the viz
            float monoSample = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const float s = channelData[ch][i] * limiterGain;
                channelData[ch][i] = s;
                monoSample += s;
            }
            monoSample /= (float)numCh;

            vizRing[(size_t)writeIdx & (kVizRingSize - 1)] = monoSample;
            ++writeIdx;

            const float absSample = std::abs(monoSample);
            const float lvlCoeff  = absSample > curLevel ? vizLevelAttackCoeff : vizLevelReleaseCoeff;
            curLevel = lvlCoeff * curLevel + (1.0f - lvlCoeff) * absSample;
        }

        vizWritePos.store(writeIdx, std::memory_order_relaxed);
        vizLevel.store(curLevel, std::memory_order_relaxed);
    }
    else
    {
        RNBO::JuceAudioProcessor::processBlock(buffer, midi);
    }
}

int GORGEAudioProcessor::getVizSnapshot(float* dest, int numBins) const
{
    if (numBins <= 0)
        return 0;

    const int windowSamples = std::min(vizWindowSamples.load(std::memory_order_relaxed), kVizRingSize);
    const int writePos      = vizWritePos.load(std::memory_order_relaxed);
    const int bucketSize    = std::max(1, windowSamples / numBins);

    for (int b = 0; b < numBins; ++b)
    {
        const int start = b * bucketSize;
        const int end   = std::min(windowSamples, start + bucketSize);
        float peak = 0.0f;
        for (int i = start; i < end; ++i)
        {
            int idx = (writePos - windowSamples + i) & (kVizRingSize - 1);
            const float s = vizRing[(size_t)idx];
            if (std::abs(s) > std::abs(peak))
                peak = s;
        }
        dest[b] = peak;
    }
    return numBins;
}


