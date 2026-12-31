#pragma once

#include <JuceHeader.h>

namespace Korv::Theme
{

// Strictly monochrome palette (product spec: "no random accent colors").
inline const juce::Colour background    { 0xff080808 };  // deep black
inline const juce::Colour panel         { 0xff111111 };  // near-black
inline const juce::Colour panelAlt      { 0xff1b1b1b };  // dark grey
inline const juce::Colour border        { 0xff444444 };  // medium grey
inline const juce::Colour textPrimary   { 0xfff2f2f2 };  // white
inline const juce::Colour textSecondary { 0xffaaaaaa };  // light grey
inline const juce::Colour disabled      { 0xff666666 };  // dark grey
inline const juce::Colour active        { 0xffffffff };  // white
inline const juce::Colour activeInvert  { 0xff080808 };  // black on white

/** Monochrome, pixel-flavoured look shared by every KORV-8 control.
    The final PixelKnob/PixelButton components (Phase 8) will build on
    this palette and interaction model. */
class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::Slider::rotarySliderFillColourId, active);
        setColour (juce::Slider::rotarySliderOutlineColourId, border);
        setColour (juce::Slider::thumbColourId, active);
        setColour (juce::Slider::textBoxTextColourId, textPrimary);
        setColour (juce::Slider::textBoxBackgroundColourId, panelAlt);
        setColour (juce::Slider::textBoxOutlineColourId, border);
        setColour (juce::Slider::textBoxHighlightColourId, active);
        setColour (juce::Slider::trackColourId, border);

        setColour (juce::Label::textColourId, textSecondary);

        setColour (juce::ComboBox::backgroundColourId, panelAlt);
        setColour (juce::ComboBox::textColourId, textPrimary);
        setColour (juce::ComboBox::outlineColourId, border);
        setColour (juce::ComboBox::arrowColourId, textSecondary);

        setColour (juce::PopupMenu::backgroundColourId, panelAlt);
        setColour (juce::PopupMenu::textColourId, textPrimary);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, border);
        setColour (juce::PopupMenu::highlightedTextColourId, textPrimary);

        setColour (juce::TextButton::buttonColourId, panelAlt);
        setColour (juce::TextButton::buttonOnColourId, active);
        setColour (juce::TextButton::textColourOffId, textSecondary);
        setColour (juce::TextButton::textColourOnId, activeInvert);
    }

    /** Rotary slider drawn as a segmented pixel arc around a dark knob
        body with a white pointer. Angles follow the JUCE convention:
        0 radians points up (12 o'clock), positive clockwise. */
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        juce::ignoreUnused (slider);

        auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                              (float) width, (float) height).reduced (6.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Segmented pixel arc.
        constexpr int segments = 21;
        for (int i = 0; i < segments; ++i)
        {
            const float t = (float) i / (float) (segments - 1);
            const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * t;
            const bool lit = t <= sliderPos + 1.0e-6f;

            g.setColour (lit ? active : border);
            const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
            const auto p = centre + dir * (radius - 1.5f);
            g.fillRect (juce::Rectangle<float> (3.0f, 3.0f).withCentre (p));
        }

        // Knob body.
        const float bodyRadius = juce::jmax (4.0f, radius - 8.0f);
        g.setColour (panelAlt);
        g.fillEllipse (centre.x - bodyRadius, centre.y - bodyRadius,
                       bodyRadius * 2.0f, bodyRadius * 2.0f);
        g.setColour (border);
        g.drawEllipse (centre.x - bodyRadius, centre.y - bodyRadius,
                       bodyRadius * 2.0f, bodyRadius * 2.0f, 1.0f);

        // Pointer.
        const auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
        g.setColour (active);
        g.drawLine (juce::Line<float> (centre + dir * (bodyRadius * 0.30f),
                                       centre + dir * (bodyRadius * 0.90f)), 2.0f);
    }
};

} // namespace Korv::Theme
