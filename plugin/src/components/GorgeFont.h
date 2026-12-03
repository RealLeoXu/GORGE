#pragma once
// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include <JuceHeader.h>
#include <BinaryData.h>

// Archivo (OFL), embedded so the UI looks the same on every machine
enum class GorgeWeight { Regular, Bold, Black };

inline juce::Typeface::Ptr gorgeTypeface(GorgeWeight weight)
{
    static juce::Typeface::Ptr regular = juce::Typeface::createSystemTypefaceFor(
        GorgeFonts::ArchivoRegular_ttf, (size_t)GorgeFonts::ArchivoRegular_ttfSize);
    static juce::Typeface::Ptr bold = juce::Typeface::createSystemTypefaceFor(
        GorgeFonts::ArchivoBold_ttf, (size_t)GorgeFonts::ArchivoBold_ttfSize);
    static juce::Typeface::Ptr black = juce::Typeface::createSystemTypefaceFor(
        GorgeFonts::ArchivoBlack_ttf, (size_t)GorgeFonts::ArchivoBlack_ttfSize);

    switch (weight)
    {
        case GorgeWeight::Bold:  return bold;
        case GorgeWeight::Black: return black;
        default:                 return regular;
    }
}

inline juce::Font gorgeFont(float size, GorgeWeight weight = GorgeWeight::Regular)
{
    return juce::Font(gorgeTypeface(weight)).withHeight(size);
}
