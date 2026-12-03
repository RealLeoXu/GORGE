// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include "ModPill.h"
#include "GorgeFont.h"
#include "GorgeTheme.h"

ModPill::ModPill(const juce::String& lbl, int srcIdx, juce::Colour col)
    : label(lbl), sourceIndex(srcIdx), colour(col)
{
    depthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    depthSlider.setRange(-1.0, 1.0);
    depthSlider.setValue(1.0, juce::dontSendNotification);
    depthSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    depthSlider.onValueChange = [this]() {
        if (onDepthChanged) onDepthChanged(getDepth());
    };
    addAndMakeVisible(depthSlider);
}

void ModPill::setDepthLabel(const juce::String& text)
{
    if (depthLabel != text)
    {
        depthLabel = text;
        repaint();
    }
}

juce::Rectangle<float> ModPill::pillBody() const
{
    return getLocalBounds().toFloat()
        .removeFromTop(getHeight() * kPillFrac)
        .reduced(4.0f, 3.0f);
}

void ModPill::resized()
{
    int pillH = (int)(getHeight() * kPillFrac);
    depthSlider.setBounds(2, pillH, getWidth() - 4, getHeight() - pillH - 2);
}

void ModPill::paint(juce::Graphics& g)
{
    auto  pb    = pillBody();
    float r     = pb.getHeight() * 0.28f;
    float alpha = dragging ? 0.5f : (isMouseOver(true) ? 1.0f : 0.9f);

    juce::Path pillPath;
    pillPath.addRoundedRectangle(pb, r);
    juce::DropShadow shadow(juce::Colour(0x30000000), 6, { 0, 3 });
    shadow.drawForPath(g, pillPath);

    g.setColour(colour.withAlpha(alpha));
    g.fillPath(pillPath);

    g.setColour(juce::Colour(0xfff5f3ef));
    g.setFont(gorgeFont(16.0f, GorgeWeight::Bold));
    g.drawFittedText(label, pb.toNearestInt(), juce::Justification::centred, 1);

    // destination label under the slider thumb
    if (depthLabel.isNotEmpty())
    {
        auto sliderArea = getLocalBounds().toFloat().removeFromBottom(getHeight() * (1.0f - kPillFrac));
        auto labelArea  = sliderArea.withTrimmedTop(11.0f);
        g.setColour((GorgeTheme::isDark.load() ? juce::Colour(0xffe8e4dc) : juce::Colour(0xff2a2822)).withAlpha(0.4f));
        g.setFont(gorgeFont(8.5f, GorgeWeight::Bold));
        g.drawFittedText(depthLabel, labelArea.toNearestInt(), juce::Justification::centred, 1);
    }
}

void ModPill::mouseDown(const juce::MouseEvent& e)
{
    if (pillBody().contains(e.position))
    {
        dragging = true;
        repaint();
        if (onDragStarted)
            onDragStarted(sourceIndex, localPointToGlobal(e.position));
    }
}

void ModPill::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging) return;
    if (onDragMoved)
        onDragMoved(localPointToGlobal(e.position));
    repaint();
}

void ModPill::mouseUp(const juce::MouseEvent& e)
{
    if (!dragging) return;
    dragging = false;
    repaint();
    if (onDragEnded)
        onDragEnded(localPointToGlobal(e.position));
}
