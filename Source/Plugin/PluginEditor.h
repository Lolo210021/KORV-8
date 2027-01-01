#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Core/PresetManager.h"
#include "Drums/DrumParams.h"
#include "UI/Theme.h"
#include "UI/PixelFont.h"
#include "UI/MonoLookAndFeel.h"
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
    void styleLabel (juce::Label&, const juce::String& text, juce::Component& parent);
    void styleKnob (Korv::UI::PixelKnob&, const juce::String& name, double defaultValue);
    void createChoiceButtons (juce::OwnedArray<Korv::UI::PixelButton>& group,
                              const juce::StringArray& labels,
                              const juce::String& paramID,
                              juce::Component& parent);
    void updateChoiceGroup (juce::OwnedArray<Korv::UI::PixelButton>& group,
                            const juce::String& paramID);

    // ---- Preset page helpers --------------------------------------------------
    void selectCategory (const juce::String& category, bool loadFirst = false);
    void refreshPresetList (int selectRow = -1);
    void loadPresetRow (int row);
    void stepPreset (int direction);
    void saveCurrentPreset();
    void deleteSelectedPreset();
    void showMessage (const juce::String& title, const juce::String& message);

    // ---- Drum page helpers ------------------------------------------------------
    void bindDrumTrack (int track);

    Korv8AudioProcessor& processor;

    using PixelButton = Korv::UI::PixelButton;
    using PixelDisplay = Korv::UI::PixelDisplay;
    using PixelEnvelope = Korv::UI::PixelEnvelope;
    using PixelFader = Korv::UI::PixelFader;
    using PixelKnob = Korv::UI::PixelKnob;
    using PixelMeter = Korv::UI::PixelMeter;
    using PixelPanel = Korv::UI::PixelPanel;
    using PixelWaveform = Korv::UI::PixelWaveform;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    // Declared first: outlives every component that references it.
    Korv::UI::MonoLookAndFeel monoLookAndFeel;

    // ---- Top bar ------------------------------------------------------------
    juce::Label subtitleLabel, masterLabel;
    PixelDisplay statusDisplay;
    PixelDisplay topBarPresetDisplay;
    PixelFader masterFader { false };
    PixelMeter meterL { true, 16 }, meterR { true, 16 };

    // ---- Navigation -----------------------------------------------------------
    juce::OwnedArray<PixelButton> navButtons;

    // ---- SYNTH page ------------------------------------------------------------
    juce::Component synthPage;
    PixelPanel oscPanel    { "Oscillator" };
    PixelPanel fmPanel     { "FM Engine" };
    PixelPanel filterPanel { "Filter" };
    PixelPanel envPanel    { "Amplifier Envelope" };
    PixelPanel outputPanel { "Output" };

    juce::OwnedArray<PixelButton> waveformButtons, filterTypeButtons, noiseColorButtons;
    juce::Label waveformLabel, filterTypeLabel, noiseColorLabel;

    PixelWaveform waveformDisplay;
    PixelEnvelope envelopeDisplay;
    PixelDisplay voiceDisplay;

    PixelKnob oscLevelKnob, subKnob, noiseKnob, glideKnob;
    PixelKnob fmLevelKnob, fmRatioKnob, fmIndexKnob;
    PixelKnob fmFeedbackKnob, fmEnvAmountKnob, fmEnvDecayKnob;
    PixelKnob cutoffKnob, resonanceKnob, driveKnob;
    PixelKnob filterEnvAmountKnob, filterEnvDecayKnob;
    PixelKnob attackKnob, decayKnob, sustainKnob, releaseKnob;
    PixelKnob volumeKnob;

    juce::Label oscLevelLabel, subLabel, noiseLabel, glideLabel;
    juce::Label fmLevelLabel, fmRatioLabel, fmIndexLabel;
    juce::Label fmFeedbackLabel, fmEnvAmountLabel, fmEnvDecayLabel;
    juce::Label cutoffLabel, resonanceLabel, driveLabel;
    juce::Label filterEnvAmountLabel, filterEnvDecayLabel;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;
    juce::Label volumeLabel;

    // ---- PRESETS page ------------------------------------------------------------
    juce::Component presetsPage;
    PixelPanel categoriesPanel { "Categories" };
    PixelPanel presetsPanel    { "Presets" };
    juce::OwnedArray<PixelButton> categoryButtons;

    /** List model drawing preset rows in the pixel style. */
    class PresetListModel final : public juce::ListBoxModel
    {
    public:
        explicit PresetListModel (Korv8AudioProcessor& p) : processor (p) {}

        void setCategory (const juce::String& c) { category = c; }
        juce::String getCategory() const { return category; }

        int getNumRows() override
        {
            return processor.getPresetManager().getNumEntriesInCategory (category);
        }

        void paintListBoxItem (int row, juce::Graphics& g, int width, int height,
                               bool rowIsSelected) override
        {
            const auto* e = processor.getPresetManager().getEntryInCategory (category, row);
            if (e == nullptr)
                return;

            using namespace Korv::Theme;
            g.setColour (rowIsSelected ? active : panel);
            g.fillRect (0, 0, width, height);

            if (rowIsSelected)
            {
                g.setColour (active);
                g.drawRect (0, 0, width, height, 1);
            }

            // User presets get a small white square marker.
            if (! e->isFactory)
            {
                g.setColour (rowIsSelected ? activeInvert : active);
                g.fillRect (8, height / 2 - 3, 6, 6);
            }

            g.setColour (rowIsSelected ? activeInvert
                                       : (e->isFactory ? textSecondary : textPrimary));
            g.setFont (Korv::Theme::uiFont (13.0f, rowIsSelected));
            g.drawText (e->name, 24, 0, width - 28, height,
                        juce::Justification::centredLeft, true);
        }

        juce::String category;
        Korv8AudioProcessor& processor;

        /** Selection changes are delivered to the model in JUCE 9. */
        std::function<void (int)> onSelectionChange;

    private:
        void selectedRowsChanged (int lastRowSelected) override
        {
            if (onSelectionChange != nullptr)
                onSelectionChange (lastRowSelected);
        }
    };

    PresetListModel presetListModel;
    juce::ListBox presetList;
    PixelButton prevButton { "PREV" }, nextButton { "NEXT" };
    PixelButton saveButton { "SAVE" }, deleteButton { "DEL" };
    juce::TextEditor presetNameEditor;
    PixelDisplay currentPresetDisplay;
    juce::Label presetNameLabel;

    juce::String currentCategory { "Bass" };
    bool suppressPresetLoad = false;

    // ---- DRUMS page ---------------------------------------------------------------
    juce::Component drumPage;
    PixelPanel drumTrackPanel { "Track" };
    PixelPanel drumSoundPanel { "Sound" };
    Korv::UI::PixelTrackSelector trackSelector { Korv::Drums::numTracks,
        juce::StringArray { "KICK", "SNARE", "CLAP", "HAT-C", "HAT-O", "PERC-A", "PERC-B", "FLEX" } };
    PixelButton triggerButton { "TRIGGER" };
    PixelButton drumMuteButton { "MUTE" }, drumSoloButton { "SOLO" };
    PixelKnob drumVolumeKnob, drumPanKnob;
    juce::Label drumVolumeLabel, drumPanLabel;
    PixelMeter drumTrackMeter { false, 24 };

    std::array<PixelKnob, Korv::Drums::maxSynthParamsPerTrack> synthKnobs;
    std::array<juce::Label, Korv::Drums::maxSynthParamsPerTrack> synthLabels;

    int selectedDrumTrack = 0;

    std::array<std::unique_ptr<SliderAttachment>, Korv::Drums::maxSynthParamsPerTrack> synthAttachments;
    std::unique_ptr<SliderAttachment> drumVolumeAttachment, drumPanAttachment;
    std::unique_ptr<ButtonAttachment> drumMuteAttachment, drumSoloAttachment;

    // ---- Placeholder for not-yet-implemented pages ------------------------------
    PixelPanel placeholderPanel { "Module" };
    PixelDisplay placeholderDisplay;

    std::unique_ptr<SliderAttachment> masterAttachment;
    std::unique_ptr<SliderAttachment> oscLevelAttachment;
    std::unique_ptr<SliderAttachment> subAttachment, noiseAttachment, glideAttachment;
    std::unique_ptr<SliderAttachment> fmLevelAttachment, fmRatioAttachment, fmIndexAttachment;
    std::unique_ptr<SliderAttachment> fmFeedbackAttachment, fmEnvAmountAttachment, fmEnvDecayAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttachment, resonanceAttachment, driveAttachment;
    std::unique_ptr<SliderAttachment> filterEnvAmountAttachment, filterEnvDecayAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment, decayAttachment;
    std::unique_ptr<SliderAttachment> sustainAttachment, releaseAttachment;
    std::unique_ptr<SliderAttachment> volumeAttachment;

    int currentPage = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Korv8AudioProcessorEditor)
};
