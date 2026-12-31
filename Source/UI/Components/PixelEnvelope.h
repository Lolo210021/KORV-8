#pragma once

#include <JuceHeader.h>
#include "../Theme.h"

namespace Korv::UI
{

/**
    PixelEnvelope — draws an ADSR envelope shape as a pixel polyline.
    Feed it real parameter values (seconds / 0..1) from a UI timer.
*/
class PixelEnvelope final : public juce::Component
{
public:
    PixelEnvelope()
    {
        setInterceptsMouseClicks (false, false);
    }

    void setADSR (float attackSec, float decaySec, float sustainLevel, float releaseSec)
    {
        attack = juce::jmax (0.001f, attackSec);
        decay = juce::jmax (0.001f, decaySec);
        sustain = juce::jlimit (0.0f, 1.0f, sustainLevel);
        release = juce::jmax (0.001f, releaseSec);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().reduced (2);
        g.setColour (Theme::background);
        g.fillRect (bounds);
        g.setColour (Theme::border);
        g.drawRect (bounds, 1);

        // Normalize times so the whole envelope fits the width.
        const float total = attack + decay + 0.35f + release;
        const float wA = bounds.getWidth() * attack / total;
        const float wD = bounds.getWidth() * decay / total;
        const float wS = bounds.getWidth() * 0.35f / total;
        const float wR = bounds.getWidth() - wA - wD - wS;

        const float top = (float) bounds.getY() + 4.0f;
        const float bottom = (float) bounds.getBottom() - 4.0f;
        const float susY = bottom - (bottom - top) * sustain;
        const float x0 = (float) bounds.getX();
        const float x1 = x0 + wA;
        const float x2 = x1 + wD;
        const float x3 = x2 + wS;
        const float x4 = x3 + wR;

        // Pixel polyline: attack up, decay down, sustain flat, release down.
        g.setColour (Theme::active);
        drawPixelLine (g, { x0, bottom }, { x1, top });
        drawPixelLine (g, { x1, top }, { x2, susY });
        drawPixelLine (g, { x2, susY }, { x3, susY });
        drawPixelLine (g, { x3, susY }, { x4, bottom });

        // Stage separators (dotted).
        g.setColour (Theme::border);
        for (float x : { x1, x2, x3 })
            for (float y = top; y < bottom; y += 6.0f)
                g.fillRect (x, y, 1.0f, 3.0f);
    }

private:
    static void drawPixelLine (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b)
    {
        constexpr float px = 3.0f;
        const float length = a.getDistanceFrom (b);
        const int steps = juce::jmax (1, (int) (length / px));
        for (int i = 0; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps;
            const auto p = a + (b - a) * t;
            g.fillRect (p.x - px * 0.5f, p.y - px * 0.5f, px, px);
        }
    }

    float attack = 0.01f, decay = 0.25f, sustain = 0.75f, release = 0.4f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelEnvelope)
};

} // namespace Korv::UI
