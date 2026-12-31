#pragma once

#include <JuceHeader.h>
#include "../Theme.h"
#include "../PixelFont.h"
#include "PixelButton.h"

namespace Korv::UI
{

/**
    PixelTrackSelector — row of N hardware-style track select buttons with
    pixel-font numbers. Used by the DRUMS and SEQUENCER pages (Phases 2/4).
    Reports selection changes via onSelect; the owner decides what a track
    selection means.
*/
class PixelTrackSelector final : public juce::Component
{
public:
    explicit PixelTrackSelector (int numTracks = 8, const juce::StringArray& names = {})
    {
        for (int i = 0; i < numTracks; ++i)
        {
            auto* b = buttons.add (new PixelButton());
            b->setClickingTogglesState (true);
            b->setRadioGroupId (7300);
            b->onClick = [this, i] { selectTrack (i); };
            addAndMakeVisible (b);
        }
        trackNames = names;
        selectTrack (0);
    }

    void selectTrack (int index)
    {
        selectedIndex = juce::jlimit (0, buttons.size() - 1, index);
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState (i == selectedIndex, juce::dontSendNotification);
        if (onSelect != nullptr)
            onSelect (selectedIndex);
        repaint();
    }

    int getSelectedTrack() const { return selectedIndex; }

    std::function<void (int)> onSelect;

    void paint (juce::Graphics& g) override
    {
        // Pixel-font track numbers above the buttons.
        const int w = getWidth() / juce::jmax (1, buttons.size());
        for (int i = 0; i < buttons.size(); ++i)
        {
            const juce::String label = (i < trackNames.size() && trackNames[i].isNotEmpty())
                                           ? trackNames[i]
                                           : juce::String (i + 1);
            PixelFont::drawTextCentred (g, label,
                                        juce::Rectangle<int> (i * w, 0, w, 12), 2,
                                        i == selectedIndex ? Theme::active
                                                            : Theme::textSecondary);
        }
    }

    void resized() override
    {
        const int w = getWidth() / juce::jmax (1, buttons.size());
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setBounds (i * w + 2, 14, w - 4, getHeight() - 16);
    }

private:
    juce::OwnedArray<PixelButton> buttons;
    juce::StringArray trackNames;
    int selectedIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelTrackSelector)
};

} // namespace Korv::UI
