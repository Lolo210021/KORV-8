#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace Korv::UI
{

/**
    3x5 pixel font renderer.

    Used selectively for BPM, step/track numbers and status displays
    (product spec: pixel typography for hardware-style readouts).
    Parameter names and important values always use the modern sans-serif
    font for readability. Uppercase only; lowercase is mapped to uppercase.
*/
class PixelFont
{
public:
    /** Draws text with square pixels. Returns the width drawn. */
    static int drawText (juce::Graphics& g, const juce::String& text,
                         int x, int y, int pixelSize, juce::Colour colour)
    {
        g.setColour (colour);
        int cx = x;
        for (const auto ch : text)
        {
            const auto glyph = glyphFor (ch);
            for (int row = 0; row < 5; ++row)
            {
                const uint8_t bits = glyph[row];
                for (int col = 0; col < 3; ++col)
                    if ((bits & (4 >> col)) != 0)
                        g.fillRect (cx + col * pixelSize, y + row * pixelSize,
                                    pixelSize, pixelSize);
            }
            cx += 4 * pixelSize; // 3 px glyph + 1 px spacing
        }
        return cx - x - pixelSize;
    }

    static int textWidth (const juce::String& text, int pixelSize)
    {
        return juce::jmax (0, (int) text.length() * 4 * pixelSize - pixelSize);
    }

    static constexpr int glyphHeight (int pixelSize) { return 5 * pixelSize; }

    /** Draws text centred inside the given area. */
    static void drawTextCentred (juce::Graphics& g, const juce::String& text,
                                 juce::Rectangle<int> area, int pixelSize,
                                 juce::Colour colour)
    {
        const int w = textWidth (text, pixelSize);
        const int h = glyphHeight (pixelSize);
        drawText (g, text, area.getX() + (area.getWidth() - w) / 2,
                  area.getY() + (area.getHeight() - h) / 2, pixelSize, colour);
    }

private:
    using Glyph = std::array<uint8_t, 5>; // 5 rows, 3 bits per row (4=left,2=mid,1=right)

    static Glyph glyphFor (juce::juce_wchar ch)
    {
        if (ch >= 'a' && ch <= 'z')
            ch = (juce::juce_wchar) (ch - 'a' + 'A');

        switch (ch)
        {
            case '0': return { 0x7, 0x5, 0x5, 0x5, 0x7 };
            case '1': return { 0x2, 0x6, 0x2, 0x2, 0x7 };
            case '2': return { 0x7, 0x1, 0x7, 0x4, 0x7 };
            case '3': return { 0x7, 0x1, 0x7, 0x1, 0x7 };
            case '4': return { 0x5, 0x5, 0x7, 0x1, 0x1 };
            case '5': return { 0x7, 0x4, 0x7, 0x1, 0x7 };
            case '6': return { 0x7, 0x4, 0x7, 0x5, 0x7 };
            case '7': return { 0x7, 0x1, 0x2, 0x2, 0x2 };
            case '8': return { 0x7, 0x5, 0x7, 0x5, 0x7 };
            case '9': return { 0x7, 0x5, 0x7, 0x1, 0x7 };
            case 'A': return { 0x2, 0x5, 0x7, 0x5, 0x5 };
            case 'B': return { 0x6, 0x5, 0x6, 0x5, 0x6 };
            case 'C': return { 0x3, 0x4, 0x4, 0x4, 0x3 };
            case 'D': return { 0x6, 0x5, 0x5, 0x5, 0x6 };
            case 'E': return { 0x7, 0x4, 0x6, 0x4, 0x7 };
            case 'F': return { 0x7, 0x4, 0x6, 0x4, 0x4 };
            case 'G': return { 0x3, 0x4, 0x5, 0x5, 0x3 };
            case 'H': return { 0x5, 0x5, 0x7, 0x5, 0x5 };
            case 'I': return { 0x7, 0x2, 0x2, 0x2, 0x7 };
            case 'J': return { 0x1, 0x1, 0x1, 0x5, 0x2 };
            case 'K': return { 0x5, 0x5, 0x6, 0x5, 0x5 };
            case 'L': return { 0x4, 0x4, 0x4, 0x4, 0x7 };
            case 'M': return { 0x5, 0x7, 0x7, 0x5, 0x5 };
            case 'N': return { 0x5, 0x7, 0x5, 0x5, 0x5 };
            case 'O': return { 0x2, 0x5, 0x5, 0x5, 0x2 };
            case 'P': return { 0x6, 0x5, 0x6, 0x4, 0x4 };
            case 'Q': return { 0x2, 0x5, 0x5, 0x6, 0x3 };
            case 'R': return { 0x6, 0x5, 0x6, 0x5, 0x5 };
            case 'S': return { 0x3, 0x4, 0x2, 0x1, 0x6 };
            case 'T': return { 0x7, 0x2, 0x2, 0x2, 0x2 };
            case 'U': return { 0x5, 0x5, 0x5, 0x5, 0x7 };
            case 'V': return { 0x5, 0x5, 0x5, 0x5, 0x2 };
            case 'W': return { 0x5, 0x5, 0x7, 0x7, 0x5 };
            case 'X': return { 0x5, 0x5, 0x2, 0x5, 0x5 };
            case 'Y': return { 0x5, 0x5, 0x2, 0x2, 0x2 };
            case 'Z': return { 0x7, 0x1, 0x2, 0x4, 0x7 };
            case '-': return { 0x0, 0x0, 0x7, 0x0, 0x0 };
            case '.': return { 0x0, 0x0, 0x0, 0x0, 0x2 };
            case ':': return { 0x0, 0x2, 0x0, 0x2, 0x0 };
            case '/': return { 0x1, 0x1, 0x2, 0x4, 0x4 };
            case '%': return { 0x5, 0x1, 0x2, 0x4, 0x5 };
            case '+': return { 0x0, 0x2, 0x7, 0x2, 0x0 };
            default:  return { 0, 0, 0, 0, 0 };
        }
    }
};

} // namespace Korv::UI
