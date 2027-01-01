#pragma once

#include <JuceHeader.h>
#include "../Theme.h"
#include "../PixelFont.h"

namespace Korv::UI
{

/**
    PixelButton — square hardware-style button. Crisp edges, 1 px border,
    inverted (white on black / black on white) active state, subtle pressed
    offset. Used for navigation, waveform/filter selection, transport, etc.
*/
class PixelButton final : public juce::TextButton
{
public:
    explicit PixelButton (const juce::String& label = {})
        : juce::TextButton (label)
    {
        setLookAndFeel (&lookAndFeel);
    }

    ~PixelButton() override { setLookAndFeel (nullptr); }

    /** Draws the label with the 3x5 pixel font instead of the UI font
        (used for the big transport buttons). */
    bool pixelText = false;

    /** Pixel icon drawn instead of the label (transport / navigation). */
    enum IconType { iconNone = 0, iconPlayTriangle, iconStopSquare,
                    iconArrowLeft, iconArrowRight };
    int iconType = iconNone;

    /** Draws a 5x5 pixel icon centred in the button. */
    static void drawPixelIcon (juce::Graphics& g, juce::Button& button,
                               int icon, juce::Colour colour)
    {
        const int ps = (icon == iconArrowLeft || icon == iconArrowRight) ? 3 : 4;
        const int x0 = (button.getWidth() - 5 * ps) / 2;
        const int y0 = (button.getHeight() - 5 * ps) / 2;
        g.setColour (colour);
        const auto px = [&] (int col, int row)
        {
            g.fillRect (x0 + col * ps, y0 + row * ps, ps, ps);
        };

        switch (icon)
        {
            case iconPlayTriangle: // right-pointing triangle, widths 1-2-3-2-1
                for (int row = 0; row < 5; ++row)
                {
                    const int width = row < 3 ? row + 1 : 5 - row;
                    for (int col = 0; col < width; ++col)
                        px (col, row);
                }
                break;
            case iconStopSquare:   // filled 3x3 square
                for (int row = 1; row <= 3; ++row)
                    for (int col = 1; col <= 3; ++col)
                        px (col, row);
                break;
            case iconArrowLeft:    // tail-less chevron <
                for (int row = 0; row < 5; ++row)
                    px (row < 3 ? 2 - row : row - 2, row);
                break;
            case iconArrowRight:   // tail-less chevron >
                for (int row = 0; row < 5; ++row)
                    px (row < 3 ? 2 + row : 6 - row, row);
                break;
            default:
                break;
        }
    }

private:
    class Look final : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::TextButton::textColourOffId, Theme::textSecondary);
            setColour (juce::TextButton::textColourOnId, Theme::activeInvert);
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool isMouseOverButton, bool isButtonDown) override
        {
            auto& b = static_cast<juce::TextButton&> (button);
            auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);

            const bool on = b.getToggleState();
            const auto bg = on ? Theme::active
                               : (isButtonDown ? Theme::border
                                               : (isMouseOverButton ? Theme::panelAlt
                                                                    : Theme::panel));
            juce::ignoreUnused (backgroundColour);

            g.setColour (bg);
            g.fillRect (bounds);

            // Crisp square border; white when hovered or active.
            g.setColour (on || isMouseOverButton ? Theme::active : Theme::border);
            g.drawRect (bounds, 1.0f);

            // Pressed-state: 1 px inset shadow line.
            if (isButtonDown && ! on)
            {
                g.setColour (Theme::background);
                g.drawLine (bounds.getX() + 1.0f, bounds.getBottom() - 1.5f,
                            bounds.getRight() - 1.0f, bounds.getBottom() - 1.5f);
            }
        }

        void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                             bool isMouseOverButton, bool isButtonDown) override
        {
            juce::ignoreUnused (isMouseOverButton, isButtonDown);
            const auto textColour = button.getToggleState() ? Theme::activeInvert
                                                          : button.findColour (juce::TextButton::textColourOffId);
            auto& pb = static_cast<PixelButton&> (button);
            if (pb.iconType != PixelButton::iconNone)
            {
                drawPixelIcon (g, button, pb.iconType, textColour);
                return;
            }
            if (pb.pixelText)
            {
                PixelFont::drawTextCentred (g, button.getButtonText(),
                                            button.getLocalBounds(), 3, textColour);
                return;
            }
            g.setFont (Theme::uiFont (13.0f));
            g.setColour (textColour);
            g.drawText (button.getButtonText(), button.getLocalBounds().reduced (4, 0),
                        juce::Justification::centred, false);
        }
    };

    Look lookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelButton)
};

} // namespace Korv::UI
