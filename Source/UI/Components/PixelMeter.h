#pragma once

#include <JuceHeader.h>
#include "../Theme.h"

namespace Korv::UI
{

/**
    PixelMeter — segmented LED-style level meter (monochrome). Feed it with
    setLevel (0..1); it applies peak-hold and decay itself, so call it from
    a UI timer with the latest measured peak.
*/
class PixelMeter final : public juce::Component
{
public:
    explicit PixelMeter (bool vertical = true, int segments = 20)
        : isVertical (vertical), numSegments (segments)
    {
        setInterceptsMouseClicks (false, false);
    }

    void setLevel (float newLevel)
    {
        const float l = juce::jlimit (0.0f, 1.0f, newLevel);
        if (l >= level)
        {
            level = l;
            peakHold = l;
            holdCounter = 20; // ~1.3 s at 15 Hz
        }
        else
        {
            level = l;
            if (holdCounter > 0)
                --holdCounter;
            else
                peakHold *= 0.92f;
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().reduced (1);
        const float segLength = (isVertical ? (float) bounds.getHeight()
                                            : (float) bounds.getWidth()) / (float) numSegments;
        constexpr float gap = 2.0f;

        for (int i = 0; i < numSegments; ++i)
        {
            const float t = (float) i / (float) (numSegments - 1);
            const bool lit = t <= level + 1.0e-6f;
            const bool isPeak = std::abs (t - peakHold) < 1.0f / (float) numSegments;

            g.setColour (lit ? Theme::active
                             : (isPeak && peakHold > 0.01f ? Theme::textSecondary
                                                           : Theme::panelAlt));

            if (isVertical)
            {
                const float y = (float) bounds.getBottom() - (float) (i + 1) * segLength + gap * 0.5f;
                g.fillRect ((float) bounds.getX(), y, (float) bounds.getWidth(), segLength - gap);
            }
            else
            {
                const float x = (float) bounds.getX() + (float) i * segLength + gap * 0.5f;
                g.fillRect (x, (float) bounds.getY(), segLength - gap, (float) bounds.getHeight());
            }
        }

        g.setColour (Theme::border);
        g.drawRect (getLocalBounds(), 1);
    }

private:
    bool isVertical;
    int numSegments;
    float level = 0.0f;
    float peakHold = 0.0f;
    int holdCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelMeter)
};

} // namespace Korv::UI
