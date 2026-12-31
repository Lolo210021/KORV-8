#pragma once

#include <JuceHeader.h>
#include "../Theme.h"
#include "../PixelFont.h"

namespace Korv::UI
{

/**
    PixelDisplay — monochrome LCD-inspired readout panel. Renders one big
    pixel-font line (BPM, pattern numbers, status) plus an optional smaller
    modern-font line beneath. Optional inverted mode (white background).
*/
class PixelDisplay final : public juce::Component
{
public:
    PixelDisplay()
    {
        setInterceptsMouseClicks (false, false);
    }

    void setMainText (const juce::String& text, int pixelScale = 3)
    {
        if (mainText != text || mainPixelScale != pixelScale)
        {
            mainText = text;
            mainPixelScale = pixelScale;
            repaint();
        }
    }

    void setSubText (const juce::String& text)
    {
        if (subText != text)
        {
            subText = text;
            repaint();
        }
    }

    void setInverted (bool shouldInvert) { inverted = shouldInvert; repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds();
        g.setColour (inverted ? Theme::active : Theme::background);
        g.fillRect (bounds);
        g.setColour (inverted ? Theme::activeInvert : Theme::border);
        g.drawRect (bounds, 1);

        const auto fg = inverted ? Theme::activeInvert : Theme::active;
        const auto fgDim = inverted ? Theme::activeInvert : Theme::textSecondary;

        auto content = bounds.reduced (8, 4);
        if (subText.isNotEmpty())
            content.removeFromBottom (16);

        PixelFont::drawTextCentred (g, mainText, content, mainPixelScale, fg);

        if (subText.isNotEmpty())
        {
            auto subArea = bounds.reduced (8, 2).removeFromBottom (16);
            g.setColour (fgDim);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            g.drawText (subText, subArea, juce::Justification::centred, false);
        }
    }

private:
    juce::String mainText, subText;
    int mainPixelScale = 3;
    bool inverted = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelDisplay)
};

} // namespace Korv::UI
