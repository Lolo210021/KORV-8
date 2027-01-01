#pragma once

#include <JuceHeader.h>

namespace Korv::Theme
{

// Strictly monochrome palette (design system v0.7.0).
inline const juce::Colour background    { 0xff000000 };  // pure black
inline const juce::Colour panel         { 0xff000000 };  // pure black
inline const juce::Colour panelAlt      { 0xff000000 };  // pure black
inline const juce::Colour border        { 0xffffffff };  // pure white
inline const juce::Colour textPrimary   { 0xffffffff };  // pure white
inline const juce::Colour textSecondary { 0xffffffff };  // pure white
inline const juce::Colour labelText     { 0xffffffff };  // pure white
inline const juce::Colour disabled      { 0xffffffff };  // pure white
inline const juce::Colour active        { 0xffffffff };  // white accent
inline const juce::Colour activeInvert  { 0xff000000 };  // pure black on white

// Pixel metrics shared by all pixel components.
inline constexpr int pixelSize      = 3;   // base pixel edge in px
inline constexpr int cornerAccent   = 6;   // pixel corner accent size

// Typography. Elektron's typefaces are proprietary and are NOT copied;
// KORV-8 uses an industrial condensed system stack instead (Avenir Next
// Condensed on macOS, Arial Narrow on Windows, default sans elsewhere),
// plus the custom 3x5 PixelFont for numeric/status displays.
inline juce::Font uiFont (float height, bool bold = true)
{
    auto options = juce::FontOptions (height,
                                      bold ? juce::Font::bold : juce::Font::plain);
   #if JUCE_MAC
    options = options.withName ("Avenir Next Condensed");
   #elif JUCE_WINDOWS
    options = options.withName ("Arial Narrow");
   #endif
    return juce::Font (options);
}

/** Middle dot separator for status texts. JUCE's String (const char*)
    constructor is ASCII-only (it asserts on non-ASCII bytes), so non-ASCII
    literals must go through String::fromUTF8 — otherwise UTF-8 bytes are
    misinterpreted one byte per character (mojibake). */
inline juce::String middot() { return juce::String::fromUTF8 ("\u00B7"); }

} // namespace Korv::Theme
