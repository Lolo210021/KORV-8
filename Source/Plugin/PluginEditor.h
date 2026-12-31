#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/PixelFont.h"
#include "UI/Components/PixelKnob.h"
#include "UI/Components/PixelButton.h"
#include "UI/Components/PixelFader.h"
#include "UI/Components/PixelMeter.h"
#include "UI/Components/PixelWaveform.h"
#include "UI/Components/PixelEnvelope.h"
#include "UI/Components/PixelDisplay.h"
#include "UI/Components/PixelPanel.h"
#include "UI/Components/PixelStepButton.h"
#include "UI/Components/PixelTrackSelector.h"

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
    void styleKnob (Korv::UI::PixelKnob&, const juce::String& name, double defaultValue);
    void createChoiceButtons (juce::OwnedArray<Korv::UI::PixelButton>& group,
                              const juce::StringArray& labels,
                              const juce::String& paramID,
                              juce::Component& parent);
    void updateChoiceGroup (juce::OwnedArray<Korv::UI::PixelButton>& group,
                            const juce::String& paramID);

    Korv8AudioProcessor& processor;

    using PixelButton = Korv::UI::PixelButton;
    using PixelDisplay = Korv::UI::PixelDisplay;
    using PixelEnvelope = Korv::UI::PixelEnvelope;
    using PixelFader = Korv::UI::PixelFader;
    using PixelKnob = Korv::UI::PixelKnob;
    using PixelMeter = Korv::UI::PixelMeter;
    using PixelPanel = Korv::UI::PixelPanel;
    using PixelWaveform = Korv::UI::PixelWaveform;

    // ---- Top bar ------------------------------------------------------------
    juce::Label subtitleLabel, masterLabel;
    PixelDisplay statusDisplay;
    PixelFader masterFader { false };
    PixelMeter meterL { true, 16 }, meterR { true, 16 };

    // ---- Navigation -----------------------------------------------------------
    juce::OwnedArray<PixelButton> navButtons;

    // ---- SYNTH page ------------------------------------------------------------
    juce::Component synthPage;
    PixelPanel oscPanel    { "Oscillator" };
    PixelPanel filterPanel { "Filter" };
    PixelPanel envPanel    { "Amplifier Envelope" };
    PixelPanel outputPanel { "Output" };

    juce::OwnedArray<PixelButton> waveformButtons, filterTypeButtons, noiseColorButtons;
    juce::Label waveformLabel, filterTypeLabel, noiseColorLabel;

    PixelWaveform waveformDisplay;
    PixelEnvelope envelopeDisplay;
    PixelDisplay voiceDisplay;

    PixelKnob subKnob, noiseKnob, glideKnob;
    PixelKnob cutoffKnob, resonanceKnob, driveKnob;
    PixelKnob attackKnob, decayKnob, sustainKnob, releaseKnob;
    PixelKnob volumeKnob;

    juce::Label subLabel, noiseLabel, glideLabel;
    juce::Label cutoffLabel, resonanceLabel, driveLabel;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;
    juce::Label volumeLabel;

    // ---- Placeholder for not-yet-implemented pages ------------------------------
    PixelPanel placeholderPanel { "Module" };
    PixelDisplay placeholderDisplay;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> masterAttachment;
    std::unique_ptr<SliderAttachment> subAttachment, noiseAttachment, glideAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttachment, resonanceAttachment, driveAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment, decayAttachment;
    std::unique_ptr<SliderAttachment> sustainAttachment, releaseAttachment;
    std::unique_ptr<SliderAttachment> volumeAttachment;

    int currentPage = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Korv8AudioProcessorEditor)
};
