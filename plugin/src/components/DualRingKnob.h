#pragma once
// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include <JuceHeader.h>

// One modulation assignment on a ring
struct ModAssignment
{
    int    sourceIndex = -1;   // 0-4, -1 = none
    float  depth       = 0.0f; // -1 to 1
    juce::Colour colour;
};

class DualRingKnob : public juce::Component
{
public:
    // innerParam / outerParam are the RNBO param indices (or -1 if unused)
    DualRingKnob(const juce::String& label,
                 juce::RangedAudioParameter* innerParam,
                 juce::RangedAudioParameter* outerParam,
                 int innerSteps = 0); // >0 = snap rotary (for Wave selector)

    ~DualRingKnob() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Modulation assignment (called by drag-drop system)
    void setInnerMod(const ModAssignment& mod);
    void setOuterMod(const ModAssignment& mod);
    void clearInnerMod();
    void clearOuterMod();

    // Hover feedback during drag (called by parent)
    enum class HoverZone { None, Inner, Outer };
    void setParams(juce::RangedAudioParameter* inner, juce::RangedAudioParameter* outer);
    void setDragHover(HoverZone zone);

    juce::Slider& getInnerSlider() { return innerSlider; }
    juce::Slider& getOuterSlider() { return outerSlider; }

    // Geometry accessors for drag-drop hit testing
    juce::Point<float> getCentrePoint()   const { return centre;      }
    float getInnerRadius()                const { return innerRadius;  }
    float getOuterRingInner()             const { return outerRingR1;  }
    float getOuterRingOuter()             const { return outerRingR2;  }

    // highlight while a mod pill is dragged over, in the pill's colour
    void setModDropHover(bool inner, bool outer,
                         juce::Colour dragColour = juce::Colours::transparentBlack);

    // repaint if automation / preset recall moved the value
    void checkForExternalValueChange();

    // Right-click on a ring to deassign: called with isInner=true/false
    std::function<void(bool isInner)> onRightClickRing;

    // plain click (no drag) on a ring
    std::function<void(bool isInner)> onRingClicked;

    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp  (const juce::MouseEvent&) override;

private:
    void paintInnerKnob(juce::Graphics& g, juce::Point<float> centre, float radius);
    void paintOuterRing(juce::Graphics& g, juce::Point<float> centre,
                        float innerRadius, float outerRadius);
    void paintModArc(juce::Graphics& g, juce::Point<float> centre,
                     float radius, float ringWidth, juce::Colour colour,
                     const ModAssignment& mod, float currentNorm);

    static float normToAngle(float norm)
    {
        constexpr float startAngle = juce::MathConstants<float>::pi * 1.25f;
        constexpr float endAngle   = juce::MathConstants<float>::pi * 2.75f;
        return startAngle + norm * (endAngle - startAngle);
    }

    juce::String           label;
    juce::RangedAudioParameter* innerParamPtr = nullptr;
    juce::RangedAudioParameter* outerParamPtr = nullptr;
    int innerSteps = 0;

    juce::Slider innerSlider { juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox };
    juce::Slider outerSlider { juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> innerAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outerAttach;

    ModAssignment innerMod, outerMod;
    HoverZone     hoverZone = HoverZone::None;
    bool          modDropInner = false, modDropOuter = false;
    juce::Colour  dropHoverColour = juce::Colours::transparentBlack;

    enum class DragZone { None, Inner, Outer };
    DragZone          activeDragZone = DragZone::None;
    juce::Point<float> dragStartPos;
    double            dragStartValue = 0.0;

    // Layout (computed in resized)
    juce::Point<float> centre;
    float innerRadius  = 0.0f;
    float outerRingR1  = 0.0f; // inner edge of outer ring
    float outerRingR2  = 0.0f; // outer edge of outer ring

    // Last-seen base param values, for checkForExternalValueChange()
    float lastInnerNorm = -1.0f;
    float lastOuterNorm = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DualRingKnob)
};
