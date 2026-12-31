#pragma once

#include <JuceHeader.h>

namespace Korv::Theme
{

// Strictly monochrome palette (product spec: "no random accent colors").
inline const juce::Colour background    { 0xff080808 };  // deep black
inline const juce::Colour panel         { 0xff111111 };  // near-black
inline const juce::Colour panelAlt      { 0xff191919 };  // secondary panel
inline const juce::Colour border        { 0xff444444 };  // medium grey
inline const juce::Colour textPrimary   { 0xffffffff };  // white
inline const juce::Colour textSecondary { 0xffaaaaaa };  // light grey
inline const juce::Colour disabled      { 0xff666666 };  // dark grey
inline const juce::Colour active        { 0xffffffff };  // white
inline const juce::Colour activeInvert  { 0xff080808 };  // black on white

// Pixel metrics shared by all pixel components.
inline constexpr int pixelSize      = 3;   // base pixel edge in px
inline constexpr int cornerAccent   = 6;   // pixel corner accent size

} // namespace Korv::Theme
