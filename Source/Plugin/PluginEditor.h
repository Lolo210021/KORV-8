#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/SectionPanel.h"

class Korv8AudioProcessorEditor final : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit Korv8AudioProcessorEditor (Korv8AudioProcessor&);
    ~Korv8AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPage (int pageIndex);
    void styleLabel (juce::Label&, const juce::String& text);
    void styleKnob (juce::Slider&, const juce::String& name, double defaultValue);

    Korv8AudioProcessor& processor;
    Korv::Theme::LookAndFeel korvLookAndFeel;

    // Top bar
    juce::Label titleLabel, statusLabel;

    // Navigation
    juce::OwnedArray<juce::TextButton> navButtons;

    // SYNTH page
    juce::Component synthPage;
    Korv::UI::SectionPanel oscPanel    { "Oscillator" };
    Korv::UI::SectionPanel filterPanel { "Filter" };
    Korv::UI::SectionPanel envPanel    { "Amplifier Envelope" };
    Korv::UI::SectionPanel outputPanel { "Output" };

    juce::ComboBox waveformBox;
    juce::Label waveformLabel;

    juce::Slider cutoffSlider, resonanceSlider;
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;
    juce::Slider volumeSlider;

    juce::Label cutoffLabel, resonanceLabel;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;
    juce::Label volumeLabel, voiceCountLabel;

    // Placeholder shown on pages not yet implemented
    juce::Label placeholderLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboAttachment> waveformAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttachment, resonanceAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment, decayAttachment;
    std::unique_ptr<SliderAttachment> sustainAttachment, releaseAttachment;
    std::unique_ptr<SliderAttachment> volumeAttachment;

    int currentPage = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Korv8AudioProcessorEditor)
};
