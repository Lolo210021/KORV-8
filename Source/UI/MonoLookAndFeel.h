#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace Korv::UI
{

/**
    Editor-level monochrome look and feel for standard JUCE components
    (ListBox, TextEditor, PopupMenu, AlertWindow). Pixel components keep
    their own dedicated looks; this covers everything else so no default
    grey JUCE widget ever shows through.
*/
class MonoLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    MonoLookAndFeel()
    {
        setColour (juce::ListBox::backgroundColourId, Theme::panel);
        setColour (juce::ListBox::outlineColourId, Theme::border);
        setColour (juce::ListBox::textColourId, Theme::textPrimary);

        setColour (juce::TextEditor::backgroundColourId, Theme::panelAlt);
        setColour (juce::TextEditor::textColourId, Theme::textPrimary);
        setColour (juce::TextEditor::highlightColourId, Theme::border);
        setColour (juce::TextEditor::highlightedTextColourId, Theme::textPrimary);
        setColour (juce::TextEditor::outlineColourId, Theme::border);
        setColour (juce::TextEditor::focusedOutlineColourId, Theme::active);
        setColour (juce::TextEditor::shadowColourId, Theme::background);

        setColour (juce::PopupMenu::backgroundColourId, Theme::panelAlt);
        setColour (juce::PopupMenu::textColourId, Theme::textPrimary);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::border);
        setColour (juce::PopupMenu::highlightedTextColourId, Theme::textPrimary);

        setColour (juce::AlertWindow::backgroundColourId, Theme::panel);
        setColour (juce::AlertWindow::textColourId, Theme::textPrimary);
        setColour (juce::AlertWindow::outlineColourId, Theme::border);

        setColour (juce::TextButton::buttonColourId, Theme::panelAlt);
        setColour (juce::TextButton::buttonOnColourId, Theme::active);
        setColour (juce::TextButton::textColourOffId, Theme::textPrimary);
        setColour (juce::TextButton::textColourOnId, Theme::activeInvert);

        setColour (juce::Label::textColourId, Theme::textSecondary);
        setColour (juce::CaretComponent::caretColourId, Theme::active);
    }
};

} // namespace Korv::UI
