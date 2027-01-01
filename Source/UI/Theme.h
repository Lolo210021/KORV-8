#pragma once

#include <JuceHeader.h>

namespace Korv::Theme
{

// Strictly monochrome palette (design system v0.7.0).
inline const juce::Colour background    { 0xff080808 };  // deep black
inline const juce::Colour panel         { 0xff111111 };  // near-black
inline const juce::Colour panelAlt      { 0xff1c1c1c };  // secondary panel
inline const juce::Colour border        { 0xff454545 };  // border grey
inline const juce::Colour textPrimary   { 0xfff2f2f2 };  // main text
inline const juce::Colour textSecondary { 0xffb0b0b0 };  // secondary text
inline const juce::Colour labelText     { 0xffd0d0d0 };  // parameter labels (readability)
inline const juce::Colour disabled      { 0xff666666 };  // dark grey
inline const juce::Colour active        { 0xffffffff };  // white accent
inline const juce::Colour activeInvert  { 0xff080808 };  // black on white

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
