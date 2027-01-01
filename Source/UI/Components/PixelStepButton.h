#pragma once

#include <JuceHeader.h>
#include "../Theme.h"
#include "../PixelFont.h"

namespace Korv::UI
{

/**
    PixelStepButton — sequencer step control (used by the SEQUENCER page,
    Phase 4). Square pixel button with distinct visual states:
      - inactive / active (white fill with black pixel glyph)
      - accent (double border)
      - currently playing (animated outer frame)
      - selected (white frame)
      - parameter-lock present (corner dot)
      - probability < 100% (corner marker)

    Pure component: the sequencer engine owns the state; this class only
    renders it and reports clicks via onClick.
*/
class PixelStepButton final : public juce::Component
{
public:
    PixelStepButton()
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setActive (bool b) { if (active != b) { active = b; repaint(); } }
    void setAccent (bool b) { if (accent != b) { accent = b; repaint(); } }
    void setPlaying (bool b) { if (playing != b) { playing = b; repaint(); } }
    void setSelected (bool b) { if (selected != b) { selected = b; repaint(); } }
    void setHasParameterLocks (bool b) { if (hasLocks != b) { hasLocks = b; repaint(); } }
    void setProbability (float p) { p = juce::jlimit (0.0f, 1.0f, p);
        if (probability != p) { probability = p; repaint(); } }
    void setStepNumber (int n) { if (stepNumber != n) { stepNumber = n; repaint(); } }

    /** Beat marker: small tick on top of every 4th step (orientation). */
    void setBeatMarker (bool b) { if (beatMarker != b) { beatMarker = b; repaint(); } }

    /** Small footer readout (e.g. the MIDI note of a synth step). */
    void setFooterText (const juce::String& t)
    {
        if (footer != t) { footer = t; repaint(); }
    }

    std::function<void()> onClick;
    /** Mouse wheel: +1 / -1 (used to edit synth step notes). */
    std::function<void (int)> onWheel;

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().reduced (1);

        // Base fill.
        g.setColour (active ? Theme::active : Theme::panelAlt);
        g.fillRect (bounds);

        // Border: selected > playing > accent > default.
        if (selected)
        {
            g.setColour (Theme::active);
            g.drawRect (bounds, 2);
        }
        else if (playing)
        {
            g.setColour (Theme::active);
            g.drawRect (bounds.reduced (2), 2);
            g.setColour (Theme::border);
            g.drawRect (bounds, 1);
        }
        else if (accent)
        {
            g.setColour (active ? Theme::activeInvert : Theme::active);
            g.drawRect (bounds.reduced (2), 1);
            g.setColour (Theme::border);
            g.drawRect (bounds, 1);
        }
        else
        {
            g.setColour (Theme::border);
            g.drawRect (bounds, 1);
        }

        const auto fg = active ? Theme::activeInvert : Theme::textSecondary;

        // Beat marker tick (every 4th step), hardware-style orientation.
        if (beatMarker)
        {
            g.setColour (playing ? Theme::active : Theme::textSecondary);
            const int cx = bounds.getCentreX();
            g.fillRect (cx - 4, bounds.getY() + 2, 8, 2);
        }

        // Step number (pixel font, hardware readout style).
        if (stepNumber > 0)
        {
            PixelFont::drawText (g, juce::String (stepNumber),
                                 bounds.getX() + 5, bounds.getY() + 7, 2, fg);
        }

        // Active glyph: black pixel square pattern in the centre.
        if (active)
        {
            g.setColour (Theme::activeInvert);
            const auto c = bounds.getCentre();
            g.fillRect (c.x - 5, c.y - 5, 4, 4);
            g.fillRect (c.x + 1, c.y - 5, 4, 4);
            g.fillRect (c.x - 5, c.y + 1, 4, 4);
            g.fillRect (c.x + 1, c.y + 1, 4, 4);
        }

        // Parameter-lock indicator: corner dot.
        if (hasLocks)
        {
            g.setColour (active ? Theme::activeInvert : Theme::active);
            g.fillRect (bounds.getRight() - 7, bounds.getY() + 3, 4, 4);
        }

        // Probability marker: corner tick when < 100%.
        if (probability < 0.999f)
        {
            g.setColour (active ? Theme::activeInvert : Theme::textSecondary);
            g.fillRect (bounds.getX() + 3, bounds.getBottom() - 7, 4, 4);
        }

        // Footer readout (synth step note), bottom-right in pixel font.
        if (footer.isNotEmpty())
        {
            PixelFont::drawText (g, footer,
                                 bounds.getRight() - 6 - PixelFont::textWidth (footer, 2),
                                 bounds.getBottom() - 7 - PixelFont::glyphHeight (2), 2, fg);
        }
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        if (onClick != nullptr)
            onClick();
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& details) override
    {
        if (onWheel != nullptr)
            onWheel (details.deltaY > 0.0f ? 1 : -1);
    }

private:
    bool active = false, accent = false, playing = false, selected = false, hasLocks = false;
    float probability = 1.0f;
    int stepNumber = 0;
    bool beatMarker = false;
    juce::String footer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelStepButton)
};

} // namespace Korv::UI
