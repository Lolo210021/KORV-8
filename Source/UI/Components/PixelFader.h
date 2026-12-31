#pragma once

#include <JuceHeader.h>
#include "../Theme.h"

namespace Korv::UI
{

/**
    PixelFader — linear fader drawn as a dotted pixel track with a chunky
    square thumb and segmented fill. Built on juce::Slider (automation and
    attachments keep working). Horizontal or vertical.
*/
class PixelFader final : public juce::Slider
{
public:
    explicit PixelFader (bool vertical = false)
    {
        setSliderStyle (vertical ? juce::Slider::LinearVertical
                                 : juce::Slider::LinearHorizontal);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setLookAndFeel (&lookAndFeel);
    }

    ~PixelFader() override { setLookAndFeel (nullptr); }

private:
    class Look final : public juce::LookAndFeel_V4
    {
    public:
        void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float minSliderPos, float maxSliderPos,
                               juce::Slider::SliderStyle style, juce::Slider& slider) override
        {
            juce::ignoreUnused (minSliderPos, maxSliderPos);
            const bool vertical = (style == juce::Slider::LinearVertical
                                   || style == juce::Slider::LinearBarVertical);
            auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                                  (float) width, (float) height).reduced (2.0f);

            constexpr float px = 3.0f;

            if (vertical)
            {
                // Dotted pixel track.
                g.setColour (Theme::border);
                for (float yy = bounds.getY(); yy < bounds.getBottom(); yy += 6.0f)
                    g.fillRect (bounds.getCentreX() - px * 0.5f, yy, px, px);

                // Segmented fill below the thumb.
                const float thumbY = bounds.getBottom() - sliderPos * bounds.getHeight();
                g.setColour (Theme::active);
                for (float yy = thumbY; yy < bounds.getBottom(); yy += 6.0f)
                    g.fillRect (bounds.getCentreX() - px * 0.5f, yy, px, px);

                // Square thumb with black notch.
                juce::Rectangle<float> thumb (bounds.getWidth() * 0.7f, 10.0f);
                thumb = thumb.withCentre ({ bounds.getCentreX(), thumbY });
                g.setColour (Theme::active);
                g.fillRect (thumb);
                g.setColour (Theme::activeInvert);
                g.fillRect (thumb.getCentreX() - 6.0f, thumb.getCentreY() - 1.0f, 12.0f, 2.0f);
            }
            else
            {
                g.setColour (Theme::border);
                for (float xx = bounds.getX(); xx < bounds.getRight(); xx += 6.0f)
                    g.fillRect (xx, bounds.getCentreY() - px * 0.5f, px, px);

                const float thumbX = bounds.getX() + sliderPos * bounds.getWidth();
                g.setColour (Theme::active);
                for (float xx = bounds.getX(); xx < thumbX; xx += 6.0f)
                    g.fillRect (xx, bounds.getCentreY() - px * 0.5f, px, px);

                juce::Rectangle<float> thumb (10.0f, bounds.getHeight() * 0.7f);
                thumb = thumb.withCentre ({ thumbX, bounds.getCentreY() });
                g.setColour (Theme::active);
                g.fillRect (thumb);
                g.setColour (Theme::activeInvert);
                g.fillRect (thumb.getCentreX() - 1.0f, thumb.getCentreY() - 6.0f, 2.0f, 12.0f);
            }

            juce::ignoreUnused (slider);
        }
    };

    Look lookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelFader)
};

} // namespace Korv::UI
