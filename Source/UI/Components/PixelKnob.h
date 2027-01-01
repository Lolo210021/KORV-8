#pragma once

#include <JuceHeader.h>
#include "../Theme.h"
#include "../PixelFont.h"

namespace Korv::UI
{

/**
    PixelKnob — rotary control with a pixelated circular outline, segmented
    pixel value arc, square pointer and a pixel-font numeric readout.

    Built on juce::Slider so APVTS attachments, DAW automation, mouse wheel
    and double-click reset all keep working. The numeric readout is drawn
    with the custom 3x5 PixelFont (hardware readout style) instead of the
    default JUCE text box.
    Interaction: vertical drag; hold SHIFT for fine adjustment (15% rate);
    double-click resets to the default value.
*/
class PixelKnob final : public juce::Slider
{
public:
    PixelKnob()
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setLookAndFeel (&lookAndFeel);
        setDoubleClickReturnValue (true, 0.0);
    }

    ~PixelKnob() override { setLookAndFeel (nullptr); }

    void setDefaultValue (double value) { setDoubleClickReturnValue (true, value); }

    /** Paints the rotary in pixel style + the value in the pixel font. */
    void paint (juce::Graphics& g) override
    {
        auto area = getLocalBounds();
        auto valueArea = area.removeFromBottom (18);

        const auto params = getRotaryParameters();
        const float sliderPos = (float) valueToProportionOfLength (getValue());
        lookAndFeel.drawRotarySlider (g, area.getX(), area.getY(),
                                      area.getWidth(), area.getHeight(),
                                      sliderPos, params.startAngleRadians,
                                      params.endAngleRadians, *this);

        PixelFont::drawTextCentred (g, formatValue (getValue()), valueArea,
                                    2, Theme::textPrimary);
    }

    /** Compact hardware-style value formatting (pixel font charset). */
    static juce::String formatValue (double v)
    {
        if (std::abs (v) < 0.005) v = 0.0; // avoid "-0.00" float epsilon
        const double a = std::abs (v);
        if (a >= 1000.0) return juce::String ((juce::int64) std::llround (v));
        if (a >= 100.0)  return juce::String (v, 1);
        return juce::String (v, 2);
    }

    // ---- Fine adjustment: fully manual drag so SHIFT works mid-gesture ----
    void mouseDown (const juce::MouseEvent& e) override
    {
        juce::Slider::mouseDown (e);
        dragStartY = e.y;
        dragStartValue = getValue();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const double range = getRange().getLength();
        const double rate = e.mods.isShiftDown() ? 0.15 : 1.0;
        const double delta = (dragStartY - e.y) / 150.0 * range * rate;
        setValue (dragStartValue + delta, juce::sendNotificationSync);
    }

private:
    /** Pixel look: ring of square pixels, segmented arc, square pointer. */
    class Look final : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::Slider::textBoxTextColourId, Theme::textPrimary);
            setColour (juce::Slider::textBoxBackgroundColourId, Theme::panelAlt);
            setColour (juce::Slider::textBoxOutlineColourId, Theme::border);
            setColour (juce::Slider::textBoxHighlightColourId, Theme::active);
            setColour (juce::Label::textColourId, Theme::textPrimary);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                               juce::Slider&) override
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                                  (float) width, (float) height).reduced (4.0f);
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto centre = bounds.getCentre();
            const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            constexpr int px = 3;          // pixel edge
            constexpr int ringSegments = 24;

            // Pixelated circular outline (unlit ring).
            g.setColour (Theme::border);
            for (int i = 0; i < ringSegments; ++i)
            {
                const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle)
                                    * (float) i / (float) (ringSegments - 1);
                const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
                const auto p = centre + dir * (radius - 2.0f);
                g.fillRect (juce::Rectangle<float> ((float) px, (float) px).withCentre (p));
            }

            // Segmented pixel value arc (lit portion in white).
            constexpr int arcSegments = 16;
            for (int i = 0; i < arcSegments; ++i)
            {
                const float t = (float) i / (float) (arcSegments - 1);
                if (t > sliderPos + 1.0e-6f)
                    break;
                const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * t;
                const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
                const auto p = centre + dir * (radius - 8.0f);
                g.setColour (Theme::active);
                g.fillRect (juce::Rectangle<float> (4.0f, 4.0f).withCentre (p));
            }

            // Knob body: dark disc with pixel corner ticks.
            const float bodyRadius = juce::jmax (6.0f, radius - 13.0f);
            g.setColour (Theme::panelAlt);
            g.fillEllipse (centre.x - bodyRadius, centre.y - bodyRadius,
                           bodyRadius * 2.0f, bodyRadius * 2.0f);
            g.setColour (Theme::border);
            g.drawEllipse (centre.x - bodyRadius, centre.y - bodyRadius,
                           bodyRadius * 2.0f, bodyRadius * 2.0f, 1.0f);

            // Square pointer: stack of pixels from centre towards the angle.
            const auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
            g.setColour (Theme::active);
            for (float d = bodyRadius * 0.25f; d < bodyRadius * 0.95f; d += 5.0f)
            {
                const auto p = centre + dir * d;
                g.fillRect (juce::Rectangle<float> (4.0f, 4.0f).withCentre (p));
            }

            // Centre pixel.
            g.fillRect (juce::Rectangle<float> (3.0f, 3.0f).withCentre (centre));
        }
    };

    Look lookAndFeel;
    int dragStartY = 0;
    double dragStartValue = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelKnob)
};

} // namespace Korv::UI
