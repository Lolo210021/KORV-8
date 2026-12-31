#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace Korv::UI
{

/** Bordered graphite panel with a small caption, used to group controls
    on every page. Visual only: children are positioned by the page. */
class SectionPanel final : public juce::Component
{
public:
    explicit SectionPanel (const juce::String& title)
    {
        caption.setText (title.toUpperCase(), juce::dontSendNotification);
        caption.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        caption.setColour (juce::Label::textColourId, Theme::textSecondary);
        caption.setJustificationType (juce::Justification::left);
        addAndMakeVisible (caption);
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (Theme::panel);
        g.fillRect (getLocalBounds());
        g.setColour (Theme::border);
        g.drawRect (getLocalBounds(), 1);
    }

    void resized() override
    {
        caption.setBounds (8, 5, getWidth() - 16, 16);
    }

private:
    juce::Label caption;
};

} // namespace Korv::UI
