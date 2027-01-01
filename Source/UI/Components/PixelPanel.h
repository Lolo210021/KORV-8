#pragma once

#include <JuceHeader.h>
#include "../Theme.h"

namespace Korv::UI
{

/**
    PixelPanel — bordered graphite panel with a caption and pixel corner
    accents. Groups controls on every page. Visual only: the page positions
    the children. Caption uses the modern font (readability rule).
*/
class PixelPanel final : public juce::Component
{
public:
    explicit PixelPanel (const juce::String& title)
    {
        caption.setText (title.toUpperCase(), juce::dontSendNotification);
        caption.setFont (Theme::uiFont (11.0f));
        caption.setColour (juce::Label::textColourId, Theme::textSecondary);
        caption.setJustificationType (juce::Justification::left);
        addAndMakeVisible (caption);
        setInterceptsMouseClicks (false, false);
    }

    /** Updates the panel caption (e.g. show the selected drum track name). */
    void setCaption (const juce::String& title)
    {
        caption.setText (title.toUpperCase(), juce::dontSendNotification);
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds();
        g.setColour (Theme::panel);
        g.fillRect (bounds);
        g.setColour (Theme::border);
        g.drawRect (bounds, 1);

        // Pixel corner accents (top-left + bottom-right L-shaped ticks).
        g.setColour (Theme::textSecondary);
        constexpr int a = Theme::cornerAccent;
        constexpr int px = 2;
        // top-left
        g.fillRect (bounds.getX(), bounds.getY(), a, px);
        g.fillRect (bounds.getX(), bounds.getY(), px, a);
        // bottom-right
        g.fillRect (bounds.getRight() - a, bounds.getBottom() - px, a, px);
        g.fillRect (bounds.getRight() - px, bounds.getBottom() - a, px, a);
    }

    void resized() override
    {
        caption.setBounds (10, 6, getWidth() - 20, 16);
    }

private:
    juce::Label caption;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelPanel)
};

} // namespace Korv::UI
