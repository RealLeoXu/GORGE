// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include "DualRingKnob.h"
#include "GorgeFont.h"
#include "GorgeTheme.h"

namespace
{
    constexpr float kStartAngle  = juce::MathConstants<float>::pi * 1.25f;
    constexpr float kEndAngle    = juce::MathConstants<float>::pi * 2.75f;

    // functions so they follow the theme
    juce::Colour kTrack()       { return GorgeTheme::isDark.load() ? juce::Colour(0xff45433e) : juce::Colour(0xffc6c2b9); }
    juce::Colour kGreen()       { return GorgeTheme::isDark.load() ? juce::Colour(0xff6f9277) : juce::Colour(0xff5e7a64); }
    juce::Colour kGreenHot()    { return GorgeTheme::isDark.load() ? juce::Colour(0xff8bb894) : juce::Colour(0xff79997f); }
    juce::Colour kWhite()       { return juce::Colour(0xfff5f3ef); } // near-white reads fine on both bg tones
    juce::Colour kLabelColour() { return GorgeTheme::isDark.load() ? juce::Colour(0xffb0aca2) : juce::Colour(0xff726f68); }

    // geometry as fractions of the available radius
    constexpr float kOuterR2Frac      = 0.844f; // outer ring's path radius
    constexpr float kOuterWidthFrac   = 0.222f; // outer ring stroke width
    constexpr float kInnerRadiusFrac  = 0.60f;  // inner disc radius
    constexpr float kHoverWidthBoost  = 1.3f;   // thicker ring while dragging over

    constexpr float kLabelHeight = 30.0f;
}

DualRingKnob::DualRingKnob(const juce::String& lbl,
                            juce::RangedAudioParameter* inner,
                            juce::RangedAudioParameter* outer,
                            int steps)
    : label(lbl), innerParamPtr(inner), outerParamPtr(outer), innerSteps(steps)
{
    addAndMakeVisible(innerSlider);
    addAndMakeVisible(outerSlider);

    innerSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    innerSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    innerSlider.setAlpha(0.0f);
    innerSlider.setInterceptsMouseClicks(false, false);

    outerSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    outerSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    outerSlider.setAlpha(0.0f);
    outerSlider.setInterceptsMouseClicks(false, false);

    if (innerSteps > 0)
        innerSlider.setNumDecimalPlacesToDisplay(0);
}

void DualRingKnob::resized()
{
    auto b = getLocalBounds().toFloat();
    float knobH = b.getHeight() - kLabelHeight;
    float diameter = juce::jmin(b.getWidth(), knobH);
    float rAvail = diameter * 0.5f;

    centre = { b.getCentreX(), b.getY() + knobH * 0.5f };

    outerRingR2 = rAvail * kOuterR2Frac;
    outerRingR1 = outerRingR2 - rAvail * kOuterWidthFrac;
    innerRadius = rAvail * kInnerRadiusFrac;

    // invisible sliders cover the whole component for mouse interaction
    innerSlider.setBounds(getLocalBounds());
    outerSlider.setBounds(getLocalBounds());
}

void DualRingKnob::paint(juce::Graphics& g)
{
    paintOuterRing(g, centre, outerRingR1, outerRingR2);
    paintInnerKnob(g, centre, innerRadius);

    // label
    g.setColour(kLabelColour());
    g.setFont(gorgeFont(18.0f, GorgeWeight::Bold));
    auto labelRect = getLocalBounds().removeFromBottom((int)kLabelHeight).toFloat();
    g.drawText(label, labelRect, juce::Justification::centredTop, false);
}

void DualRingKnob::paintInnerKnob(juce::Graphics& g, juce::Point<float> c, float r)
{
    float norm = innerParamPtr
        ? innerParamPtr->getValue()
        : (innerSlider.getValue() - innerSlider.getMinimum())
          / (innerSlider.getMaximum() - innerSlider.getMinimum());

    // disc takes the mod source colour when modulated
    juce::Colour discCol = innerMod.sourceIndex >= 0 ? innerMod.colour : kGreen();
    if (hoverZone == HoverZone::Inner)
        discCol = innerMod.sourceIndex >= 0 ? innerMod.colour.brighter(0.25f) : kGreenHot();

    g.setColour(discCol);
    g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    float angle = kStartAngle + norm * (kEndAngle - kStartAngle);

    // pointer + centre dot
    juce::Point<float> p1(c.x + r * 0.18f * std::sin(angle), c.y - r * 0.18f * std::cos(angle));
    juce::Point<float> p2(c.x + r * 0.78f * std::sin(angle), c.y - r * 0.78f * std::cos(angle));
    g.setColour(kWhite());
    g.drawLine({ p1, p2 }, r * 0.055f);
    g.fillEllipse(c.x - r * 0.07f, c.y - r * 0.07f, r * 0.14f, r * 0.14f);

    // mod depth arc
    if (innerMod.sourceIndex >= 0)
        paintModArc(g, c, r * 0.86f, r * 0.09f, kWhite(), innerMod, norm);

    // drop target glow
    if (modDropInner)
    {
        juce::Colour glowCol = dropHoverColour.isTransparent() ? kGreenHot() : dropHoverColour;
        g.setColour(glowCol.withAlpha(0.95f));
        g.drawEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f, 3.5f);
    }
}

void DualRingKnob::paintOuterRing(juce::Graphics& g, juce::Point<float> c,
                                   float r1, float r2)
{
    float rMid  = (r1 + r2) * 0.5f;
    float width = r2 - r1;
    if (hoverZone == HoverZone::Outer)
        width *= kHoverWidthBoost;

    float norm = outerParamPtr
        ? outerParamPtr->getValue()
        : (outerSlider.getValue() - outerSlider.getMinimum())
          / (outerSlider.getMaximum() - outerSlider.getMinimum());

    // Track
    juce::Path track;
    track.addArc(c.x - rMid, c.y - rMid, rMid * 2.0f, rMid * 2.0f,
                 kStartAngle, kEndAngle, true);
    g.setColour(kTrack());
    g.strokePath(track, juce::PathStrokeType(width,
                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    bool isModulated = outerMod.sourceIndex >= 0;

    if (!isModulated)
    {
        // value arc
        juce::Path val;
        val.addArc(c.x - rMid, c.y - rMid, rMid * 2.0f, rMid * 2.0f,
                   kStartAngle, kStartAngle + norm * (kEndAngle - kStartAngle), true);
        g.setColour(hoverZone == HoverZone::Outer ? kGreenHot() : kGreen());
        g.strokePath(val, juce::PathStrokeType(width,
                     juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    else
    {
        // modulated: bar from the base value out to base + depth
        juce::Colour barCol = hoverZone == HoverZone::Outer
            ? outerMod.colour.brighter(0.25f) : outerMod.colour;
        paintModArc(g, c, rMid, width, barCol, outerMod, norm);
    }

    // drop target glow
    if (modDropOuter)
    {
        juce::Colour glowCol = dropHoverColour.isTransparent() ? kGreenHot() : dropHoverColour;
        juce::Path glow;
        glow.addArc(c.x - rMid, c.y - rMid, rMid * 2.0f, rMid * 2.0f,
                    kStartAngle, kEndAngle, true);
        g.setColour(glowCol.withAlpha(0.95f));
        g.strokePath(glow, juce::PathStrokeType(width + 3.0f,
                     juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void DualRingKnob::paintModArc(juce::Graphics& g, juce::Point<float> c,
                                float radius, float ringWidth, juce::Colour colour,
                                const ModAssignment& mod, float currentNorm)
{
    float baseAngle = kStartAngle + currentNorm * (kEndAngle - kStartAngle);
    float span      = mod.depth * (kEndAngle - kStartAngle);

    float a0 = baseAngle;
    float a1 = baseAngle + span;
    if (a0 > a1) std::swap(a0, a1);

    // keep it inside the track
    a0 = juce::jlimit(kStartAngle, kEndAngle, a0);
    a1 = juce::jlimit(kStartAngle, kEndAngle, a1);

    if (a1 <= a0) return;

    juce::Path arc;
    arc.addArc(c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f,
               a0, a1, true);

    g.setColour(colour.withAlpha(0.85f));
    g.strokePath(arc, juce::PathStrokeType(ringWidth,
                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

namespace
{
    bool sameMod(const ModAssignment& a, const ModAssignment& b)
    {
        return a.sourceIndex == b.sourceIndex && a.depth == b.depth && a.colour == b.colour;
    }
}

void DualRingKnob::setInnerMod(const ModAssignment& mod)
{
    if (sameMod(innerMod, mod)) return;
    innerMod = mod;
    repaint();
}
void DualRingKnob::setOuterMod(const ModAssignment& mod)
{
    if (sameMod(outerMod, mod)) return;
    outerMod = mod;
    repaint();
}
void DualRingKnob::clearInnerMod()
{
    if (innerMod.sourceIndex < 0) return;
    innerMod = {};
    repaint();
}
void DualRingKnob::clearOuterMod()
{
    if (outerMod.sourceIndex < 0) return;
    outerMod = {};
    repaint();
}

void DualRingKnob::checkForExternalValueChange()
{
    const float in  = innerParamPtr ? innerParamPtr->getValue() : lastInnerNorm;
    const float out = outerParamPtr ? outerParamPtr->getValue() : lastOuterNorm;
    if (in != lastInnerNorm || out != lastOuterNorm)
    {
        lastInnerNorm = in;
        lastOuterNorm = out;
        repaint();
    }
}

void DualRingKnob::setModDropHover(bool inner, bool outer, juce::Colour dragColour)
{
    if (modDropInner != inner || modDropOuter != outer || dropHoverColour != dragColour)
    {
        modDropInner    = inner;
        modDropOuter    = outer;
        dropHoverColour = dragColour;
        repaint();
    }
}

void DualRingKnob::setParams(juce::RangedAudioParameter* inner, juce::RangedAudioParameter* outer)
{
    innerParamPtr = inner;
    outerParamPtr = outer;
    repaint();
}

void DualRingKnob::setDragHover(HoverZone zone)
{
    if (hoverZone != zone) { hoverZone = zone; repaint(); }
}

void DualRingKnob::mouseDown(const juce::MouseEvent& e)
{
    float dist = e.position.getDistanceFrom(centre);

    // right-click removes the mod. 20px extra outside the ring so the
    // edge of the knob still counts.
    if (e.mods.isRightButtonDown())
    {
        if (dist <= innerRadius && onRightClickRing)
            onRightClickRing(true);
        else if (dist >= outerRingR1 - 4.0f && dist <= outerRingR2 + 20.0f && onRightClickRing)
            onRightClickRing(false);
        return;
    }

    if (dist <= innerRadius)
        activeDragZone = DragZone::Inner;
    else if (dist >= outerRingR1 - 4.0f && dist <= outerRingR2 + 20.0f)
        activeDragZone = DragZone::Outer;
    else
        activeDragZone = DragZone::None;

    dragStartPos = e.position;
    auto* p = (activeDragZone == DragZone::Inner) ? innerParamPtr : outerParamPtr;
    dragStartValue = p ? (double)p->getValue() : 0.0;
}

void DualRingKnob::mouseDrag(const juce::MouseEvent& e)
{
    if (activeDragZone == DragZone::None) return;

    auto* p = (activeDragZone == DragZone::Inner) ? innerParamPtr : outerParamPtr;
    if (!p) return;

    float dy       = dragStartPos.y - e.position.y;
    double newNorm = juce::jlimit(0.0, 1.0, dragStartValue + dy * 0.004);

    if (activeDragZone == DragZone::Inner && innerSteps > 0)
    {
        double step = 1.0 / (innerSteps - 1);
        newNorm = std::round(newNorm / step) * step;
    }

    p->setValueNotifyingHost((float)newNorm);
    repaint();
}

void DualRingKnob::mouseUp(const juce::MouseEvent& e)
{
    // click without drag = select this ring's mod
    constexpr float kClickMoveThreshold = 4.0f;
    if (activeDragZone != DragZone::None
        && e.position.getDistanceFrom(dragStartPos) < kClickMoveThreshold
        && onRingClicked)
    {
        onRingClicked(activeDragZone == DragZone::Inner);
    }

    activeDragZone = DragZone::None;
}
