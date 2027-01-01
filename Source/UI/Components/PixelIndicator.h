#pragma once

#include <JuceHeader.h>
#include "../Theme.h"

namespace Korv::UI
{

/**
    PixelIndicator — small monochrome LED. Square pixel cell, sharply
    bordered: dark when off, solid white when on. Optionally driven by an
    analog level (0..1) so meters can reuse it. Purely visual.
*/
class PixelIndicator final : public juce::Component
{
public:
    PixelIndicator() { setInterceptsMouseClicks (false, false); }

    void setOn (bool shouldBeOn)
    {
        if (on != shouldBeOn) { on = shouldBeOn; repaint(); }
    }

    /** Analog level 0..1; lights the LED above a small threshold. */
    void setLevel (float level)
    {
        setOn (level > 0.02f);
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().reduced (2);
        g.setColour (on ? Theme::active : Theme::panelAlt);
        g.fillRect (b);
        g.setColour (on ? Theme::active : Theme::border);
        g.drawRect (b, 1);

        if (! on)
        {
            // Unlit pixel core.
            g.setColour (Theme::disabled);
            const auto c = b.getCentre();
            g.fillRect (c.x - 2, c.y - 2, 4, 4);
        }
    }

private:
    bool on = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelIndicator)
};

} // namespace Korv::UI
