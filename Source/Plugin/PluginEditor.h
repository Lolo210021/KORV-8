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
#include "UI/Components/PixelIndicator.h"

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
    void toggleFavoriteSelected();
    void flashPresetDisplay();
    void showMessage (const juce::String& title, const juce::String& message);

    // ---- Drum page helpers ------------------------------------------------------
    void bindDrumTrack (int track);
    void cycleDrumSound();
    void updateDrumSoundButton();
    void chooseSampleFile();
    void updateSampleDisplay();

    // ---- Synth oscillator bank helpers --------------------------------------------
    void bindOscillator (int osc);

    // ---- Sequencer page helpers ---------------------------------------------------
    void refreshSequencerGrid();
    void updateSequencerStatus();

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

    // ---- Top bar (design system v0.7.0) ------------------------------------------
    juce::Label subtitleLabel, masterLabel;
    PixelDisplay topBarPresetDisplay;   // current preset name + category
    PixelDisplay bpmDisplay;            // host or internal BPM, pixel font
    PixelDisplay patternDisplay;        // current pattern, pixel font
    PixelButton playButton { "PLAY" }, stopButton { "STOP" };
    PixelButton tempoMinusButton { "-" }, tempoPlusButton { "+" };
    PixelButton patternPrevButton { "<" }, patternNextButton { ">" };
    PixelButton presetsNavButton { "PRESETS" };
    PixelButton presetPrevButton { "PRV" }, presetNextButton { "NXT" };
    PixelFader masterFader { false };
    PixelMeter meterL { true, 16 }, meterR { true, 16 };

    /** Mini-screen above the pages: current engine + key info. */
    PixelDisplay engineDisplay;

    // ---- Navigation (hardware engine selector, under the engine screen) --------
    juce::OwnedArray<PixelButton> navButtons;
    PixelDisplay voiceDisplay;
    std::array<Korv::UI::PixelIndicator, Korv::Drums::numTracks> trackLeds;
    juce::Label statusLabel;

    // ---- SYNTH page ------------------------------------------------------------
    juce::Component synthPage;
    PixelPanel oscPanel    { "Oscillator" };
    PixelPanel fmPanel     { "FM Engine" };
    PixelPanel filterPanel { "Filter" };
    PixelPanel envPanel    { "Amplifier Envelope" };
    PixelPanel outputPanel { "Output" };

    juce::OwnedArray<PixelButton> waveformButtons, filterTypeButtons, noiseColorButtons;
    juce::OwnedArray<PixelButton> oscSelectorButtons;
    juce::Label waveformLabel, filterTypeLabel, noiseColorLabel;

    PixelWaveform waveformDisplay;
    PixelEnvelope envelopeDisplay;
    PixelDisplay voiceDisplaySynth;

    PixelKnob oscLevelKnob, subKnob, noiseKnob, glideKnob;
    PixelKnob oscTuneKnob, oscFineKnob;
    PixelKnob fmLevelKnob, fmRatioKnob, fmIndexKnob;
    PixelKnob fmFeedbackKnob, fmEnvAmountKnob, fmEnvDecayKnob;
    PixelKnob cutoffKnob, resonanceKnob, driveKnob;
    PixelKnob filterEnvAmountKnob, filterEnvDecayKnob;
    PixelKnob attackKnob, decayKnob, sustainKnob, releaseKnob;
    PixelKnob volumeKnob;
    PixelKnob wtLevelKnob, wtPositionKnob, wtScanKnob;

    juce::Label oscLevelLabel, subLabel, noiseLabel, glideLabel;
    juce::Label oscTuneLabel, oscFineLabel;
    juce::Label fmLevelLabel, fmRatioLabel, fmIndexLabel;
    juce::Label fmFeedbackLabel, fmEnvAmountLabel, fmEnvDecayLabel;
    juce::Label cutoffLabel, resonanceLabel, driveLabel;
    juce::Label filterEnvAmountLabel, filterEnvDecayLabel;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;
    juce::Label volumeLabel;
    juce::Label wtLevelLabel, wtPositionLabel, wtScanLabel;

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

            // User presets get a small white square marker on the left.
            if (! e->isFactory)
            {
                g.setColour (rowIsSelected ? activeInvert : active);
                g.fillRect (8, height / 2 - 3, 6, 6);
            }

            // Favorites get a marker on the right.
            if (processor.getPresetManager().isFavorite (*e))
            {
                g.setColour (rowIsSelected ? activeInvert : active);
                g.fillRect (width - 16, height / 2 - 3, 6, 6);
            }

            g.setColour (rowIsSelected ? activeInvert
                                       : (e->isFactory ? textSecondary : textPrimary));
            g.setFont (Korv::Theme::uiFont (14.0f, rowIsSelected));
            g.drawText (e->name, 24, 0, width - 44, height,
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
    PixelButton saveButton { "SAVE" }, deleteButton { "DEL" }, favButton { "FAV" };
    juce::TextEditor presetNameEditor;
    PixelDisplay currentPresetDisplay;
    juce::Label presetNameLabel;

    juce::String currentCategory { "Bass" };
    bool suppressPresetLoad = false;
    int presetFlashFrames = 0;

    // ---- DRUMS page ---------------------------------------------------------------
    juce::Component drumPage;
    PixelPanel drumTrackPanel { "Track" };
    PixelPanel drumSoundPanel { "Sound" };
    Korv::UI::PixelTrackSelector trackSelector { Korv::Drums::numTracks,
        juce::StringArray { "KICK", "BASS", "CLAP", "HAT-C", "PAD", "LEAD", "LEAD 2", "BASS 2" } };
    PixelButton triggerButton { "TRIGGER" }, drumSoundButton { "SOUND >" };
    PixelButton drumMuteButton { "MUTE" }, drumSoloButton { "SOLO" };
    PixelButton loadSampleButton { "LOAD" };
    juce::OwnedArray<PixelButton> drumSourceButtons; // SYNTH / SAMPLE
    PixelDisplay sampleDisplay;
    PixelKnob drumSampPitchKnob;
    juce::Label drumSampPitchLabel;
    PixelKnob drumVolumeKnob, drumPanKnob;
    juce::Label drumVolumeLabel, drumPanLabel;
    PixelMeter drumTrackMeter { false, 24 };

    std::array<PixelKnob, Korv::Drums::maxSynthParamsPerTrack> synthKnobs;
    std::array<juce::Label, Korv::Drums::maxSynthParamsPerTrack> synthLabels;

    int selectedDrumTrack = 0;
    /** Per-track one-shot sound index (-1 = custom/no sound chosen yet). */
    std::array<int, Korv::Drums::numTracks> drumSoundIndices {};

    std::array<std::unique_ptr<SliderAttachment>, Korv::Drums::maxSynthParamsPerTrack> synthAttachments;
    std::unique_ptr<SliderAttachment> drumVolumeAttachment, drumPanAttachment;
    std::unique_ptr<ButtonAttachment> drumMuteAttachment, drumSoloAttachment;
    std::unique_ptr<SliderAttachment> drumSampPitchAttachment;

    // ---- SEQUENCER strip (always visible at the bottom, 16 steps) -------------------
    juce::Component seqPage;
    Korv::UI::PixelTrackSelector seqTrackSelector { Korv::Groovebox::numLanes,
        juce::StringArray { "KICK", "BASS", "CLAP", "HAT-C", "PAD", "LEAD", "LEAD 2", "BASS 2", "SYNTH" } };
    PixelButton seqLockButton { "P-LOCK" }, seqClearButton { "CLEAR" };
    PixelDisplay seqStatusDisplay;
    std::array<Korv::UI::PixelStepButton, Korv::Groovebox::maxSteps> seqSteps;

    int seqSelectedTrack = 0;
    bool seqLockMode = false;

    std::unique_ptr<SliderAttachment> masterAttachment;
    std::unique_ptr<SliderAttachment> oscLevelAttachment;
    std::unique_ptr<SliderAttachment> oscTuneAttachment, oscFineAttachment;
    int selectedOsc = 0;
    std::unique_ptr<SliderAttachment> subAttachment, noiseAttachment, glideAttachment;
    std::unique_ptr<SliderAttachment> fmLevelAttachment, fmRatioAttachment, fmIndexAttachment;
    std::unique_ptr<SliderAttachment> fmFeedbackAttachment, fmEnvAmountAttachment, fmEnvDecayAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttachment, resonanceAttachment, driveAttachment;
    std::unique_ptr<SliderAttachment> filterEnvAmountAttachment, filterEnvDecayAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment, decayAttachment;
    std::unique_ptr<SliderAttachment> sustainAttachment, releaseAttachment;
    std::unique_ptr<SliderAttachment> volumeAttachment;
    std::unique_ptr<SliderAttachment> wtLevelAttachment, wtPositionAttachment, wtScanAttachment;

    int currentPage = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Korv8AudioProcessorEditor)
};
