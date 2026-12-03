#pragma once
// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include <JuceHeader.h>
#include <functional>

class ModPill : public juce::Component
{
public:
    ModPill(const juce::String& label, int sourceIndex, juce::Colour colour);

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

    float          getDepth()        const { return (float)depthSlider.getValue(); }
    juce::Slider&  getDepthSlider()        { return depthSlider; }

    // shows which destination the depth slider is editing, e.g. "RM MIX"
    void setDepthLabel(const juce::String& text);

    std::function<void(int, juce::Point<float>)> onDragStarted;
    std::function<void(juce::Point<float>)>      onDragMoved;
    std::function<void(juce::Point<float>)>      onDragEnded;
    std::function<void(float)>                   onDepthChanged;

    const int          sourceIndex;
    const juce::Colour colour;

private:
    juce::String label;
    juce::Slider depthSlider;
    bool         dragging = false;
    juce::String depthLabel;

    static constexpr float kPillFrac = 0.54f;

    juce::Rectangle<float> pillBody() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModPill)
};
