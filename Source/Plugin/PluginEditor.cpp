#include "PluginEditor.h"
#include "Core/Parameters.h"

using namespace Korv::UI;
using Korv::Theme::background;
using Korv::Theme::panel;
using Korv::Theme::border;
using Korv::Theme::textPrimary;
using Korv::Theme::textSecondary;

Korv8AudioProcessorEditor::Korv8AudioProcessorEditor (Korv8AudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      presetListModel (p),
      presetList ("presets", &presetListModel)
{
    setLookAndFeel (&monoLookAndFeel);
    drumSoundIndices.fill (-1);

    // ---- Top bar (design system v0.7.0) --------------------------------------
    subtitleLabel.setText ("V0.18.0", juce::dontSendNotification);
    subtitleLabel.setFont (Korv::Theme::uiFont (10.0f));
    subtitleLabel.setColour (juce::Label::textColourId, textSecondary);
    subtitleLabel.setJustificationType (juce::Justification::centredRight);
    seqPage.addAndMakeVisible (subtitleLabel); // version at bottom-right of the window

    addAndMakeVisible (topBarPresetDisplay);
    addAndMakeVisible (bpmDisplay);
    addAndMakeVisible (patternDisplay);

    // Tempo control: drag the BPM display up/down to adjust the internal
    // BPM (used when no host clock provides one, e.g. standalone).
    bpmDisplay.enableVerticalDrag();
    bpmDisplay.onVerticalDrag = [this] (int dir)
    {
        auto& gb = processor.groovebox;
        gb.setInternalBpm (gb.getInternalBpm() + (double) dir);
    };

    playButton.iconType = PixelButton::iconPlayTriangle;   // pixel triangle
    stopButton.iconType = PixelButton::iconStopSquare;     // pixel square
    patternPrevButton.iconType = PixelButton::iconArrowLeft;   // tail-less pixel arrows
    patternNextButton.iconType = PixelButton::iconArrowRight;
    playButton.onClick = [this] { processor.groovebox.start(); };
    stopButton.onClick = [this] { processor.groovebox.stop(); };
    addAndMakeVisible (playButton);
    addAndMakeVisible (stopButton);

    patternPrevButton.onClick = [this]
    {
        auto& gb = processor.groovebox;
        gb.setPattern ((gb.getPattern() + Korv::Groovebox::numPatterns - 1)
                       % Korv::Groovebox::numPatterns);
        refreshSequencerGrid();
    };
    patternNextButton.onClick = [this]
    {
        auto& gb = processor.groovebox;
        gb.setPattern ((gb.getPattern() + 1) % Korv::Groovebox::numPatterns);
        refreshSequencerGrid();
    };
    addAndMakeVisible (patternPrevButton);
    addAndMakeVisible (patternNextButton);

    presetsNavButton.onClick = [this] { showPage (2); };
    addAndMakeVisible (presetsNavButton);

    // Mini preset browser directly in the header console.
    presetPrevButton.onClick = [this] { stepPreset (-1); };
    presetNextButton.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (presetPrevButton);
    addAndMakeVisible (presetNextButton);

    addAndMakeVisible (engineDisplay);

    masterLabel.setText ("MASTER", juce::dontSendNotification);
    masterLabel.setFont (Korv::Theme::uiFont (10.0f));
    masterLabel.setColour (juce::Label::textColourId, textSecondary);
    masterLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (masterLabel);

    addAndMakeVisible (masterFader);
    masterAttachment = std::make_unique<SliderAttachment> (processor.parameters,
                                                           Korv::ParamIDs::masterGain,
                                                           masterFader);
    addAndMakeVisible (meterL);
    addAndMakeVisible (meterR);

    // ---- Sequencer strip indicators (children of seqPage: strip-local coords) ----
    seqPage.addAndMakeVisible (voiceDisplay);
    for (auto& led : trackLeds)
        seqPage.addAndMakeVisible (led);

    statusLabel.setFont (Korv::Theme::uiFont (10.0f, false));
    statusLabel.setColour (juce::Label::textColourId, textSecondary);
    statusLabel.setJustificationType (juce::Justification::centredRight);
    seqPage.addAndMakeVisible (statusLabel);

    // ---- Engine selector (hardware buttons under the engine screen) --------------
    const juce::StringArray pageNames { "SYNTH", "SEQUENCER" };
    for (int i = 0; i < pageNames.size(); ++i)
    {
        auto* b = navButtons.add (new PixelButton (pageNames[i]));
        b->onClick = [this, i] { showPage (i); };
        addAndMakeVisible (b);
    }

    // ---- SYNTH page -----------------------------------------------------------------
    addAndMakeVisible (synthPage);
    synthPage.addAndMakeVisible (oscPanel);
    synthPage.addAndMakeVisible (fmPanel);
    synthPage.addAndMakeVisible (filterPanel);
    synthPage.addAndMakeVisible (envPanel);
    synthPage.addAndMakeVisible (outputPanel);

    // Oscillator bank selector (OSC 1 / 2 / 3): the waveform buttons and
    // the LEVEL/TUNE/FINE knobs below re-bind to the selected oscillator.
    for (int o = 0; o < Korv::numOscillators; ++o)
    {
        auto* b = oscSelectorButtons.add (new PixelButton ("OSC " + juce::String (o + 1)));
        b->onClick = [this, o] { bindOscillator (o); };
        synthPage.addAndMakeVisible (b);
    }

    styleLabel (waveformLabel, "WAVEFORM", synthPage);
    const juce::StringArray waveLabels { "SAW", "SQR", "TRI", "SIN" };
    for (int i = 0; i < waveLabels.size(); ++i)
    {
        auto* b = waveformButtons.add (new PixelButton (waveLabels[i]));
        b->onClick = [this, i]
        {
            if (auto* param = processor.parameters.getParameter (
                    Korv::oscillatorParamId (selectedOsc, "wave")))
                param->setValueNotifyingHost (i / 3.0f); // choice: index / (count - 1)
        };
        synthPage.addAndMakeVisible (b);
    }

    styleLabel (filterTypeLabel, "FILTER TYPE", synthPage);
    createChoiceButtons (filterTypeButtons, { "LP12", "LP24", "HP12", "BP12" },
                         Korv::ParamIDs::filterType, synthPage);

    styleLabel (noiseColorLabel, "NOISE", synthPage);
    createChoiceButtons (noiseColorButtons, { "WHITE", "PINK" },
                         Korv::ParamIDs::noiseColor, synthPage);

    synthPage.addAndMakeVisible (waveformDisplay);
    synthPage.addAndMakeVisible (envelopeDisplay);
    synthPage.addAndMakeVisible (voiceDisplaySynth);

    styleKnob (oscLevelKnob, "Level", 1.0);
    styleKnob (oscTuneKnob,  "Tune", 0.0);
    styleKnob (oscFineKnob,  "Fine", 0.0);
    styleKnob (subKnob,       "Sub",       0.0);
    styleKnob (noiseKnob,     "Noise",     0.0);
    styleKnob (glideKnob,     "Glide",     0.0);
    styleKnob (fmLevelKnob,    "FM Level",    0.0);
    styleKnob (fmRatioKnob,    "FM Ratio",    1.0);
    styleKnob (fmIndexKnob,    "FM Index",    0.0);
    styleKnob (fmFeedbackKnob, "FM Feedback", 0.0);
    styleKnob (fmEnvAmountKnob,"FM Env Amt",  0.0);
    styleKnob (fmEnvDecayKnob, "FM Env Dec",  0.2);
    styleKnob (cutoffKnob,    "Cutoff",    12000.0);
    styleKnob (resonanceKnob, "Resonance", 0.7);
    styleKnob (driveKnob,     "Drive",     0.0);
    styleKnob (filterEnvAmountKnob, "Filter Env", 0.0);
    styleKnob (filterEnvDecayKnob,  "Env Decay",  0.2);
    styleKnob (attackKnob,    "Attack",    0.01);
    styleKnob (decayKnob,     "Decay",     0.25);
    styleKnob (sustainKnob,   "Sustain",   0.75);
    styleKnob (releaseKnob,   "Release",   0.4);
    styleKnob (volumeKnob,    "Volume",    0.8);
    styleKnob (wtLevelKnob,    "WT Level",    0.0);
    styleKnob (wtPositionKnob, "WT Position", 0.0);
    styleKnob (wtScanKnob,     "WT Scan",     0.0);

    styleLabel (oscLevelLabel, "LEVEL",     synthPage);
    styleLabel (oscTuneLabel,  "TUNE",      synthPage);
    styleLabel (oscFineLabel,  "FINE",      synthPage);
    styleLabel (subLabel,       "SUB",        synthPage);
    styleLabel (noiseLabel,     "NOISE LVL",  synthPage);
    styleLabel (glideLabel,     "GLIDE",      synthPage);
    styleLabel (fmLevelLabel,    "LEVEL",     synthPage);
    styleLabel (fmRatioLabel,    "RATIO",     synthPage);
    styleLabel (fmIndexLabel,    "INDEX",     synthPage);
    styleLabel (fmFeedbackLabel, "FEEDBACK",  synthPage);
    styleLabel (fmEnvAmountLabel,"ENV AMT",   synthPage);
    styleLabel (fmEnvDecayLabel, "ENV DECAY", synthPage);
    styleLabel (cutoffLabel,    "CUTOFF",     synthPage);
    styleLabel (resonanceLabel, "RESONANCE",  synthPage);
    styleLabel (driveLabel,     "DRIVE",      synthPage);
    styleLabel (filterEnvAmountLabel, "ENV AMT",   synthPage);
    styleLabel (filterEnvDecayLabel,  "ENV DECAY", synthPage);
    styleLabel (attackLabel,    "ATTACK",     synthPage);
    styleLabel (decayLabel,     "DECAY",      synthPage);
    styleLabel (sustainLabel,   "SUSTAIN",    synthPage);
    styleLabel (releaseLabel,   "RELEASE",    synthPage);
    styleLabel (volumeLabel,    "VOLUME",     synthPage);
    styleLabel (wtLevelLabel,    "WT LEVEL", synthPage);
    styleLabel (wtPositionLabel, "WT POS",   synthPage);
    styleLabel (wtScanLabel,     "WT SCAN",  synthPage);

    // Oscillator bank attachments are (re)created by bindOscillator().
    subAttachment       = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::subLevel,    subKnob);
    noiseAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::noiseLevel,  noiseKnob);
    glideAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::glideTime,   glideKnob);
    fmLevelAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::fmLevel,     fmLevelKnob);
    fmRatioAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::fmRatio,     fmRatioKnob);
    fmIndexAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::fmIndex,     fmIndexKnob);
    fmFeedbackAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::fmFeedback,  fmFeedbackKnob);
    fmEnvAmountAttachment= std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::fmEnvAmount, fmEnvAmountKnob);
    fmEnvDecayAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::fmEnvDecay,  fmEnvDecayKnob);
    cutoffAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::cutoff,      cutoffKnob);
    resonanceAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::resonance,   resonanceKnob);
    driveAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::filterDrive, driveKnob);
    filterEnvAmountAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::filterEnvAmount, filterEnvAmountKnob);
    filterEnvDecayAttachment  = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::filterEnvDecay,  filterEnvDecayKnob);
    attackAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::attack,      attackKnob);
    decayAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::decay,       decayKnob);
    sustainAttachment   = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::sustain,     sustainKnob);
    releaseAttachment   = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::release,     releaseKnob);
    volumeAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::volume,      volumeKnob);
    wtLevelAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::wtLevel,    wtLevelKnob);
    wtPositionAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::wtPosition, wtPositionKnob);
    wtScanAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::wtScan,     wtScanKnob);

    bindOscillator (0); // initial oscillator bank binding (OSC 1)

    // ---- PRESETS page ----------------------------------------------------------------
    auto& presets = processor.getPresetManager();
    presets.refresh();

    addAndMakeVisible (presetsPage);
    presetsPage.addAndMakeVisible (categoriesPanel);
    presetsPage.addAndMakeVisible (presetsPanel);

    for (const auto& cat : Korv::PresetManager::getCategories())
    {
        auto* b = categoryButtons.add (new PixelButton (cat.toUpperCase()));
        b->onClick = [this, cat] { selectCategory (cat); };
        presetsPage.addAndMakeVisible (b);
    }

    presetsPage.addAndMakeVisible (presetList);
    presetList.setRowHeight (26);
    presetList.setColour (juce::ListBox::backgroundColourId, Korv::Theme::panel);
    presetList.setColour (juce::ListBox::outlineColourId, Korv::Theme::border);
    presetListModel.onSelectionChange = [this] (int row) { loadPresetRow (row); };

    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    saveButton.onClick = [this] { saveCurrentPreset(); };
    deleteButton.onClick = [this] { deleteSelectedPreset(); };
    favButton.onClick = [this] { toggleFavoriteSelected(); };
    for (auto* b : { &prevButton, &nextButton, &saveButton, &deleteButton, &favButton })
        presetsPage.addAndMakeVisible (b);

    presetNameEditor.setMultiLine (false);
    presetNameEditor.setTextToShowWhenEmpty ("Preset name...", textSecondary);
    presetNameEditor.setFont (juce::Font (juce::FontOptions (13.0f)));
    presetsPage.addAndMakeVisible (presetNameEditor);

    styleLabel (presetNameLabel, "NEW PRESET NAME", presetsPage);
    presetsPage.addAndMakeVisible (currentPresetDisplay);

    currentCategory = presets.getCurrentCategory();
    if (! Korv::PresetManager::getCategories().contains (currentCategory))
        currentCategory = "Bass";
    selectCategory (currentCategory);

    // ---- DRUMS page ------------------------------------------------------------------
    addAndMakeVisible (drumPage);
    drumPage.addAndMakeVisible (drumTrackPanel);
    drumPage.addAndMakeVisible (drumSoundPanel);
    drumPage.addAndMakeVisible (trackSelector);
    trackSelector.onSelect = [this] (int t) { bindDrumTrack (t); };

    triggerButton.onClick = [this] { processor.triggerDrum (selectedDrumTrack, 1.0f); };
    drumPage.addAndMakeVisible (triggerButton);

    // Individual sound choice per track (replaces the old kit presets):
    // cycles through the factory one-shots of the selected track.
    drumSoundButton.onClick = [this] { cycleDrumSound(); };
    drumPage.addAndMakeVisible (drumSoundButton);
    drumPage.addAndMakeVisible (drumMuteButton);
    drumPage.addAndMakeVisible (drumSoloButton);
    drumPage.addAndMakeVisible (drumTrackMeter);

    drumVolumeKnob.setName ("Volume");
    drumVolumeKnob.setDefaultValue (0.8);
    drumPanKnob.setName ("Pan");
    drumPanKnob.setDefaultValue (0.0);
    drumPage.addAndMakeVisible (drumVolumeKnob);
    drumPage.addAndMakeVisible (drumPanKnob);
    styleLabel (drumVolumeLabel, "VOLUME", drumPage);
    styleLabel (drumPanLabel, "PAN", drumPage);

    // ---- Sampler controls (source selection + WAV loading) ---------------------
    for (const auto* label : { "SYNTH", "SAMPLE" })
    {
        auto* b = drumSourceButtons.add (new PixelButton (label));
        b->onClick = [this, label]
        {
            if (auto* param = processor.parameters.getParameter (
                    Korv::Drums::parameterId (selectedDrumTrack, "source")))
                param->setValueNotifyingHost (label == "SAMPLE" ? 1.0f : 0.0f);
        };
        drumPage.addAndMakeVisible (b);
    }

    loadSampleButton.onClick = [this] { chooseSampleFile(); };
    drumPage.addAndMakeVisible (loadSampleButton);
    drumPage.addAndMakeVisible (sampleDisplay);

    drumSampPitchKnob.setName ("Pitch");
    drumSampPitchKnob.setDefaultValue (0.0);
    drumPage.addAndMakeVisible (drumSampPitchKnob);
    styleLabel (drumSampPitchLabel, "PITCH", drumPage);

    for (size_t i = 0; i < synthKnobs.size(); ++i)
    {
        drumPage.addAndMakeVisible (synthKnobs[i]);
        styleLabel (synthLabels[i], "", drumPage);
    }

    trackSelector.selectTrack (0); // triggers the initial bindDrumTrack (0)

    // ---- SEQUENCER strip (always visible at the bottom, 16 steps) -------------------
    addAndMakeVisible (seqPage);
    seqPage.addAndMakeVisible (seqTrackSelector);
    seqTrackSelector.onSelect = [this] (int t)
    {
        seqSelectedTrack = t;
        refreshSequencerGrid();
        updateSequencerStatus();
    };

    seqLockButton.onClick = [this]
    {
        seqLockMode = ! seqLockMode;
        seqLockButton.setToggleState (seqLockMode, juce::dontSendNotification);
        updateSequencerStatus();
    };
    seqClearButton.onClick = [this]
    {
        processor.groovebox.clearPattern (processor.groovebox.getPattern());
        refreshSequencerGrid();
    };
    seqPage.addAndMakeVisible (seqLockButton);
    seqPage.addAndMakeVisible (seqClearButton);
    seqPage.addAndMakeVisible (seqStatusDisplay);

    for (int i = 0; i < Korv::Groovebox::maxSteps; ++i)
    {
        seqSteps[i].setStepNumber (i + 1);
        seqSteps[i].setBeatMarker (i % 4 == 0);
        seqSteps[i].onClick = [this, i]
        {
            auto& gb = processor.groovebox;
            const int pat = gb.getPattern();
            if (seqLockMode)
            {
                // P-Locks (drum lanes): toggle a decay override that
                // captures the track's current decay parameter value.
                if (seqSelectedTrack < Korv::Groovebox::numTracks)
                {
                    if (gb.hasLock (pat, seqSelectedTrack, i))
                        gb.setLock (pat, seqSelectedTrack, i, false, 0.0f);
                    else
                    {
                        float dec = 0.3f;
                        if (auto* p = processor.parameters.getRawParameterValue (
                                Korv::Drums::parameterId (seqSelectedTrack, "decay")))
                            dec = p->load();
                        gb.setLock (pat, seqSelectedTrack, i, true, dec);
                    }
                }
            }
            else
            {
                gb.toggleStep (pat, seqSelectedTrack, i);
            }
            refreshSequencerGrid();
        };
        // Mouse wheel edits the note of synth-lane steps.
        seqSteps[i].onWheel = [this, i] (int delta)
        {
            if (seqSelectedTrack == Korv::Groovebox::synthLane)
            {
                auto& gb = processor.groovebox;
                gb.changeSynthNote (gb.getPattern(), i, delta);
                refreshSequencerGrid();
                updateSequencerStatus();
            }
        };
        seqPage.addAndMakeVisible (seqSteps[i]);
    }

    seqTrackSelector.selectTrack (0);
    refreshSequencerGrid();
    updateSequencerStatus();

    // All components exist now: setSize() triggers the first full layout.
    setResizable (true, true);
    setResizeLimits (1180, 840, 1920, 1200);
    setSize (1280, 860); // compact groovebox default

    showPage (0);
    timerCallback(); // populate all readouts immediately (no empty screens)
    startTimer (66); // ~15 Hz UI feedback
}

Korv8AudioProcessorEditor::~Korv8AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Korv8AudioProcessorEditor::styleLabel (juce::Label& l, const juce::String& text,
                                            juce::Component& parent)
{
    l.setText (text, juce::dontSendNotification);
    l.setFont (Korv::Theme::uiFont (12.0f));
    l.setColour (juce::Label::textColourId, Korv::Theme::labelText);
    l.setJustificationType (juce::Justification::centred);
    parent.addAndMakeVisible (l);
}

void Korv8AudioProcessorEditor::styleKnob (PixelKnob& k, const juce::String& name,
                                           double defaultValue)
{
    k.setName (name);
    k.setDefaultValue (defaultValue);
    synthPage.addAndMakeVisible (k);
}

void Korv8AudioProcessorEditor::createChoiceButtons (juce::OwnedArray<PixelButton>& group,
                                                     const juce::StringArray& labels,
                                                     const juce::String& paramID,
                                                     juce::Component& parent)
{
    const int n = labels.size();
    for (int i = 0; i < n; ++i)
    {
        auto* b = group.add (new PixelButton (labels[i]));
        b->onClick = [this, i, n, paramID]
        {
            // Choice parameters are normalized as index / (count - 1).
            if (auto* param = processor.parameters.getParameter (paramID))
                param->setValueNotifyingHost (n > 1 ? (float) i / (float) (n - 1) : 0.0f);
        };
        parent.addAndMakeVisible (b);
    }
}

void Korv8AudioProcessorEditor::updateChoiceGroup (juce::OwnedArray<PixelButton>& group,
                                                   const juce::String& paramID)
{
    auto* param = processor.parameters.getParameter (paramID);
    if (param == nullptr)
        return;

    const int n = group.size();
    const int index = n > 1 ? (int) std::round (param->getValue() * (float) (n - 1)) : 0;
    for (int i = 0; i < n; ++i)
        group[i]->setToggleState (i == index, juce::dontSendNotification);
}

//==============================================================================
// Preset page logic
//==============================================================================

void Korv8AudioProcessorEditor::selectCategory (const juce::String& category, bool loadFirst)
{
    currentCategory = category;
    presetListModel.setCategory (category);

    for (int i = 0; i < categoryButtons.size(); ++i)
    {
        const auto& cats = Korv::PresetManager::getCategories();
        categoryButtons[i]->setToggleState (cats[i] == category, juce::dontSendNotification);
    }

    refreshPresetList (loadFirst ? 0 : -1);
}

void Korv8AudioProcessorEditor::refreshPresetList (int selectRow)
{
    presetList.updateContent();

    suppressPresetLoad = true;
    if (selectRow >= 0 && selectRow < presetListModel.getNumRows())
        presetList.selectRow (selectRow);
    else
        presetList.deselectAllRows();
    suppressPresetLoad = false;
}

void Korv8AudioProcessorEditor::loadPresetRow (int row)
{
    if (suppressPresetLoad || row < 0)
        return;

    if (const auto* entry = processor.getPresetManager().getEntryInCategory (currentCategory, row))
    {
        processor.getPresetManager().loadPreset (*entry);
        flashPresetDisplay();
    }
}

void Korv8AudioProcessorEditor::stepPreset (int direction)
{
    int newIndex = 0;
    const int current = presetList.getSelectedRow() >= 0 ? presetList.getSelectedRow() : 0;

    if (processor.getPresetManager().selectRelative (currentCategory, current, direction, newIndex))
    {
        suppressPresetLoad = true; // already loaded by selectRelative
        presetList.selectRow (newIndex);
        suppressPresetLoad = false;
        presetList.scrollToEnsureRowIsOnscreen (newIndex);
        flashPresetDisplay();
    }
}

void Korv8AudioProcessorEditor::saveCurrentPreset()
{
    auto& presets = processor.getPresetManager();

    juce::String name = presetNameEditor.getText().trim();
    if (name.isEmpty())
    {
        int userCount = 0;
        for (const auto& e : presets.getEntries())
            if (! e.isFactory)
                ++userCount;
        name = "User " + juce::String (userCount + 1);
    }

    juce::String error;
    if (presets.saveUserPreset (name, currentCategory, error))
    {
        presetNameEditor.clear();
        presetListModel.setCategory (currentCategory);
        refreshPresetList();

        // Select the freshly saved preset (without reloading: it is the
        // current sound already).
        for (int row = 0; row < presetListModel.getNumRows(); ++row)
        {
            if (auto* e = presets.getEntryInCategory (currentCategory, row))
            {
                if (e->name == name)
                {
                    suppressPresetLoad = true;
                    presetList.selectRow (row);
                    presetList.scrollToEnsureRowIsOnscreen (row);
                    suppressPresetLoad = false;
                    break;
                }
            }
        }
    }
    else
    {
        showMessage ("Save failed", error);
    }
}

void Korv8AudioProcessorEditor::deleteSelectedPreset()
{
    const int row = presetList.getSelectedRow();
    if (row < 0)
    {
        showMessage ("Delete preset", "Select a user preset first (marked with a white square).");
        return;
    }

    auto& presets = processor.getPresetManager();
    const auto* entry = presets.getEntryInCategory (currentCategory, row);
    if (entry == nullptr)
        return;

    if (entry->isFactory)
    {
        showMessage ("Delete preset", "Factory presets cannot be deleted.");
        return;
    }

    juce::String error;
    if (! presets.deleteUserPreset (*entry, error))
        showMessage ("Delete failed", error);
    else
        refreshPresetList();
}

void Korv8AudioProcessorEditor::showMessage (const juce::String& title, const juce::String& message)
{
    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon,
                                            title, message, "OK", this);
}

//==============================================================================
// Drum page logic
//==============================================================================

void Korv8AudioProcessorEditor::bindDrumTrack (int track)
{
    selectedDrumTrack = track;
    const auto& def = Korv::Drums::getTrackDef (track);

    drumTrackPanel.setCaption (juce::String (def.name) + "  " + Korv::Theme::middot()
                               + "  NOTE " + juce::String (def.midiNote)
                               + "  " + Korv::Theme::middot() + "  CH 10");
    drumSoundPanel.setCaption (juce::String (def.name) + " SYNTHESIS");

    // Rebind the 7 synth knob slots to this track's parameter set.
    for (int i = 0; i < Korv::Drums::maxSynthParamsPerTrack; ++i)
    {
        synthAttachments[(size_t) i].reset();

        const bool used = i < def.numSynthParams;
        synthKnobs[(size_t) i].setVisible (used);
        synthLabels[(size_t) i].setVisible (used);

        if (used)
        {
            const auto& pd = def.synthParams[i];
            synthLabels[(size_t) i].setText (pd.label, juce::dontSendNotification);
            synthKnobs[(size_t) i].setName (pd.label);
            synthKnobs[(size_t) i].setDefaultValue (pd.defaultValue);
            synthAttachments[(size_t) i] = std::make_unique<SliderAttachment> (
                processor.parameters, Korv::Drums::parameterId (track, pd.key),
                synthKnobs[(size_t) i]);
        }
    }

    // Mixer controls for the selected track.
    drumVolumeAttachment = std::make_unique<SliderAttachment> (
        processor.parameters, Korv::Drums::parameterId (track, "volume"), drumVolumeKnob);
    drumPanAttachment = std::make_unique<SliderAttachment> (
        processor.parameters, Korv::Drums::parameterId (track, "pan"), drumPanKnob);
    drumMuteAttachment = std::make_unique<ButtonAttachment> (
        processor.parameters, Korv::Drums::parameterId (track, "mute"), drumMuteButton);
    drumSoloAttachment = std::make_unique<ButtonAttachment> (
        processor.parameters, Korv::Drums::parameterId (track, "solo"), drumSoloButton);

    // ---- Sampler controls for the selected track --------------------------------
    drumSampPitchAttachment = std::make_unique<SliderAttachment> (
        processor.parameters, Korv::Drums::parameterId (track, "sampPitch"), drumSampPitchKnob);
    updateSampleDisplay();
    updateDrumSoundButton();
}

void Korv8AudioProcessorEditor::updateDrumSoundButton()
{
    const int track = selectedDrumTrack;
    const int idx = drumSoundIndices[(size_t) track];
    if (idx < 0)
    {
        drumSoundButton.setButtonText ("SOUND >");
        return;
    }

    const juce::String prefix = "drum."
                              + juce::String (Korv::Drums::getTrackDef (track).key) + ".";
    int seen = 0;
    for (int i = 0; i < Korv::PresetManager::getNumFactoryPresets(); ++i)
    {
        Korv::PresetEntry e;
        juce::String values;
        Korv::PresetManager::getFactoryPreset (i, e, values);
        if (e.category == "Drums" && values.contains (prefix))
        {
            if (seen == idx)
            {
                drumSoundButton.setButtonText (e.name.toUpperCase());
                return;
            }
            ++seen;
        }
    }
    drumSoundButton.setButtonText ("SOUND >");
}

void Korv8AudioProcessorEditor::cycleDrumSound()
{
    auto& pm = processor.getPresetManager();
    const int track = selectedDrumTrack;
    const juce::String prefix = "drum."
                              + juce::String (Korv::Drums::getTrackDef (track).key) + ".";

    juce::Array<int> matches;
    for (int i = 0; i < Korv::PresetManager::getNumFactoryPresets(); ++i)
    {
        Korv::PresetEntry e;
        juce::String values;
        Korv::PresetManager::getFactoryPreset (i, e, values);
        if (e.category == "Drums" && values.contains (prefix))
            matches.add (i);
    }
    if (matches.isEmpty())
        return;

    int& idx = drumSoundIndices[(size_t) track];
    idx = (idx + 1) % matches.size();

    Korv::PresetEntry e;
    juce::String values;
    Korv::PresetManager::getFactoryPreset (matches.getReference (idx), e, values);
    if (pm.loadPreset (e))
    {
        updateDrumSoundButton();
        flashPresetDisplay();
    }
}

void Korv8AudioProcessorEditor::chooseSampleFile()
{
    juce::FileChooser chooser ("Load sample into track",
                               juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                               "*.wav");
    chooser.launchAsync (juce::FileBrowserComponent::openMode
                             | juce::FileBrowserComponent::canSelectFiles,
                         [this] (const juce::FileChooser& c)
                         {
                             const auto file = c.getResult();
                             if (! file.existsAsFile())
                                 return;

                             juce::String error;
                             if (! processor.loadSampleIntoTrack (selectedDrumTrack, file, error))
                                 showMessage ("Load sample", error);
                             updateSampleDisplay();
                         });
}

void Korv8AudioProcessorEditor::updateSampleDisplay()
{
    if (auto smp = processor.getTrackSample (selectedDrumTrack))
    {
        sampleDisplay.setMainText (smp->name, 2);
        sampleDisplay.setSubText (juce::String (smp->numFrames) + " FRAMES  "
                                      + Korv::Theme::middot() + "  "
                                      + juce::String ((int) smp->sampleRate) + " HZ");
    }
    else
    {
        sampleDisplay.setMainText ("NO SAMPLE", 2);
        sampleDisplay.setSubText ("PRESS LOAD TO IMPORT A WAV");
    }
}

//==============================================================================
// Synth oscillator bank logic
//==============================================================================

void Korv8AudioProcessorEditor::bindOscillator (int osc)
{
    selectedOsc = juce::jlimit (0, Korv::numOscillators - 1, osc);

    for (int i = 0; i < oscSelectorButtons.size(); ++i)
        oscSelectorButtons[i]->setToggleState (i == selectedOsc, juce::dontSendNotification);

    // Rebind LEVEL / TUNE / FINE to the selected oscillator's parameters.
    oscLevelAttachment = std::make_unique<SliderAttachment> (
        processor.parameters, Korv::oscillatorParamId (selectedOsc, "level"), oscLevelKnob);
    oscTuneAttachment = std::make_unique<SliderAttachment> (
        processor.parameters, Korv::oscillatorParamId (selectedOsc, "tune"), oscTuneKnob);
    oscFineAttachment = std::make_unique<SliderAttachment> (
        processor.parameters, Korv::oscillatorParamId (selectedOsc, "fine"), oscFineKnob);

    oscLevelKnob.setDefaultValue (selectedOsc == 0 ? 1.0 : 0.0);
    oscTuneKnob.setDefaultValue (0.0);
    oscFineKnob.setDefaultValue (0.0);
}

//==============================================================================
// Sequencer page logic
//==============================================================================

void Korv8AudioProcessorEditor::refreshSequencerGrid()
{
    auto& gb = processor.groovebox;
    const int pat = gb.getPattern();
    const int len = gb.getLength();
    const bool isSynthLane = (seqSelectedTrack == Korv::Groovebox::synthLane);

    for (int i = 0; i < Korv::Groovebox::maxSteps; ++i)
    {
        const bool active = gb.isStepActive (pat, seqSelectedTrack, i);
        seqSteps[i].setVisible (i < len);
        seqSteps[i].setActive (active);
        seqSteps[i].setHasParameterLocks (gb.hasLock (pat, seqSelectedTrack, i));
        // Synth lane: show the step's MIDI note on active cells.
        seqSteps[i].setFooterText (isSynthLane && active
                                       ? juce::String (gb.getSynthNote (pat, i))
                                       : juce::String());
    }
    repaint();
}

void Korv8AudioProcessorEditor::updateSequencerStatus()
{
    auto& gb = processor.groovebox;
    const int len = gb.getLength();
    const int current = gb.getCurrentStep();
    const auto dot = Korv::Theme::middot();

    seqStatusDisplay.setMainText (juce::String ("PAT ") + juce::String (gb.getPattern() + 1)
                                      + "  STEP " + juce::String (current + 1) + "/"
                                      + juce::String (len), 2);
    const juce::String trackName = seqSelectedTrack == Korv::Groovebox::synthLane
                                       ? juce::String ("SYNTH")
                                       : juce::String (Korv::Drums::getTrackDef (seqSelectedTrack).name);
    seqStatusDisplay.setSubText (trackName
                                 + "  " + dot + "  "
                                 + (seqLockMode ? "P-LOCK DECAY" : "STEP MODE")
                                 + (gb.isPlaying() ? "" : "  " + dot + "  STOPPED"));
}

//==============================================================================
// Preset favorites + change feedback
//==============================================================================

void Korv8AudioProcessorEditor::toggleFavoriteSelected()
{
    const int row = presetList.getSelectedRow();
    auto& pm = processor.getPresetManager();

    if (auto* e = pm.getEntryInCategory (currentCategory, row))
    {
        pm.setFavorite (*e, ! pm.isFavorite (*e));
        refreshPresetList (row);
    }
}

void Korv8AudioProcessorEditor::flashPresetDisplay()
{
    presetFlashFrames = 3; // ~200 ms inverted flash on preset change
}

//==============================================================================

void Korv8AudioProcessorEditor::timerCallback()
{
    // Host tempo / transport status (real values from the audio thread).
    const double bpm = processor.getHostBpm();
    const bool playing = processor.isHostPlaying();
    const int voices = processor.getActiveVoiceCount();
    const auto dot = Korv::Theme::middot();

    // BPM readout: host tempo when available, internal BPM otherwise.
    if (bpm > 0.0)
    {
        bpmDisplay.setMainText (juce::String (bpm, 1), 3);
        bpmDisplay.setSubText (playing ? "HOST · PLAYING" : "HOST · STOPPED");
    }
    else
    {
        bpmDisplay.setMainText (juce::String (processor.groovebox.getInternalBpm(), 0), 3);
        bpmDisplay.setSubText ("DRAG UP/DOWN");
    }

    // Engine screen shows ONLY the engine that is playing: analog, FM
    // or wavetable (never all three at once).
    if (currentPage == 0)
    {
        const bool wtOn = processor.parameters.getRawParameterValue (Korv::ParamIDs::wtLevel)->load() > 0.001f;
        const bool fmOn = processor.parameters.getRawParameterValue (Korv::ParamIDs::fmLevel)->load() > 0.001f;
        engineDisplay.setMainText (wtOn ? "WAVETABLE" : (fmOn ? "FM" : "ANALOG"), 3);
    }

    // Current preset name, always visible (top bar + presets page),
    // with a short inverted flash when the preset changes.
    const auto& presets = processor.getPresetManager();
    topBarPresetDisplay.setMainText (presets.getCurrentPresetName(), 2);
    topBarPresetDisplay.setSubText (presets.getCurrentCategory().toUpperCase());
    currentPresetDisplay.setMainText (presets.getCurrentPresetName(), 2);
    currentPresetDisplay.setSubText (presets.getCurrentCategory().toUpperCase());
    topBarPresetDisplay.setInverted (presetFlashFrames > 0);
    if (presetFlashFrames > 0)
        --presetFlashFrames;

    // Transport buttons + pattern readout.
    const bool seqPlaying = processor.groovebox.isPlaying();
    playButton.setToggleState (seqPlaying, juce::dontSendNotification);
    stopButton.setToggleState (! seqPlaying, juce::dontSendNotification);
    patternDisplay.setMainText (juce::String ("PAT ")
                                    + juce::String (processor.groovebox.getPattern() + 1), 2);
    patternDisplay.setSubText ("8 PATTERNS");

    // Master output meters (real measured peaks).
    meterL.setLevel (processor.getOutputPeak (0));
    meterR.setLevel (processor.getOutputPeak (1));

    // Drum page feedback (real per-track measured peak).
    if (drumPage.isVisible())
    {
        drumTrackMeter.setLevel (processor.getDrumPeak (selectedDrumTrack));
        drumSoundPanel.setCaption (juce::String (Korv::Drums::getTrackDef (selectedDrumTrack).name)
                                   + "  " + dot + "  "
                                   + presets.getCurrentPresetName());

        // Source buttons (SYNTH / SAMPLE) follow the parameter, including
        // DAW automation and preset loads.
        if (auto* param = processor.parameters.getParameter (
                Korv::Drums::parameterId (selectedDrumTrack, "source")))
        {
            const int index = (int) std::round (param->getValue()); // 2 choices
            if (drumSourceButtons.size() == 2)
            {
                drumSourceButtons[0]->setToggleState (index == 0, juce::dontSendNotification);
                drumSourceButtons[1]->setToggleState (index == 1, juce::dontSendNotification);
            }
        }
    }

    // Bottom bar: voice count, per-track activity LEDs, status line.
    voiceDisplay.setMainText (juce::String (voices) + "/16", 2);
    voiceDisplay.setSubText ("VOICES");
    for (int t = 0; t < Korv::Drums::numTracks; ++t)
        trackLeds[(size_t) t].setLevel (processor.getDrumPeak (t));

    statusLabel.setText (juce::String ((int) processor.getSampleRate()) + " HZ  "
                             + dot + "  BLOCK " + juce::String (processor.getBlockSize())
                             + "  " + dot + "  "
                             + (playing ? "HOST PLAYING"
                                        : (bpm > 0.0 ? "HOST STOPPED" : "NO HOST CLOCK")),
                         juce::dontSendNotification);

    // Sequencer page: animated playhead + status readout.
    if (seqPage.isVisible())
    {
        const int current = processor.groovebox.getCurrentStep();
        for (int i = 0; i < Korv::Groovebox::maxSteps; ++i)
            seqSteps[(size_t) i].setPlaying (seqPlaying && i == current);
        updateSequencerStatus();
    }

    // Synth page feedback.
    const auto& params = processor.parameters;
    waveformDisplay.setWaveformType ((int) params.getRawParameterValue (
        Korv::oscillatorParamId (selectedOsc, "wave"))->load());
    envelopeDisplay.setADSR (params.getRawParameterValue (Korv::ParamIDs::attack)->load(),
                             params.getRawParameterValue (Korv::ParamIDs::decay)->load(),
                             params.getRawParameterValue (Korv::ParamIDs::sustain)->load(),
                             params.getRawParameterValue (Korv::ParamIDs::release)->load());
    voiceDisplaySynth.setMainText (juce::String (voices), 3);
    voiceDisplaySynth.setSubText ("VOICES / 16");

    updateChoiceGroup (waveformButtons, Korv::oscillatorParamId (selectedOsc, "wave"));
    updateChoiceGroup (filterTypeButtons, Korv::ParamIDs::filterType);
    updateChoiceGroup (noiseColorButtons, Korv::ParamIDs::noiseColor);
}

void Korv8AudioProcessorEditor::showPage (int index)
{
    // 0 = SYNTH engine screen, 1 = DRUM engine screen, 2 = PRESET browser.
    // The 16-step sequencer strip stays visible at the bottom in every view.
    if (index == currentPage)
        return;

    currentPage = index;

    const bool isSynth = (index == 0);
    const bool isDrums = (index == 1);
    const bool isPresets = (index == 2);

    synthPage.setVisible (isSynth);
    drumPage.setVisible (isDrums);
    presetsPage.setVisible (isPresets);

    if (isSynth)
    {
        engineDisplay.setMainText ("ANALOG", 3);
        engineDisplay.setSubText ("16-VOICE HYBRID SYNTHESIZER");
    }
    else if (isDrums)
    {
        engineDisplay.setMainText ("DRUM ENGINE", 3);
        engineDisplay.setSubText (juce::String ("8 PROCEDURAL TRACKS  ")
                                  + Korv::Theme::middot() + "  MIDI CH 10");
    }
    else
    {
        engineDisplay.setMainText ("PRESET BROWSER", 3);
        engineDisplay.setSubText (juce::String ("FACTORY + USER PRESETS  ")
                                  + Korv::Theme::middot() + "  FAVORITES");
    }

    for (int i = 0; i < navButtons.size(); ++i)
        navButtons[i]->setToggleState (i == index, juce::dontSendNotification);
    presetsNavButton.setToggleState (isPresets, juce::dontSendNotification);
}

void Korv8AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);

    // ---- Unified header console -------------------------------------------------
    // Everything that used to be in the separate top bar now lives in the
    // same hardware console as the engine screen (ANALOG + FM etc.).
    auto header = getLocalBounds().removeFromTop (124);
    g.setColour (juce::Colour (0xff000000));   // big black transport banner
    g.fillRect (header);
    g.setColour (border);
    g.drawLine (0.0f, 124.0f, (float) getWidth(), 124.0f);   // console bottom
    g.drawLine (0.0f, 68.0f, (float) getWidth(), 68.0f);     // row separator

    // Pixel-font logo: 3 quinconce dots BESIDE the KORV-8 text.
    PixelFont::drawText (g, "KORV-8", 52, 12, 4, textPrimary);
    g.setColour (textSecondary);
    g.fillRect (22, 14, 5, 5);
    g.fillRect (30, 20, 5, 5);
    g.fillRect (38, 26, 5, 5);

    // Group separators: clean visual hierarchy inside the console.
    g.setColour (border);
    g.drawLine (160.0f, 14.0f, 160.0f, 60.0f, 1.0f);         // logo zone (row 1)
    for (const int x : { 128, 264, 420, 518 })               // control groups (row 2)
        g.drawLine ((float) x, 76.0f, (float) x, 112.0f, 1.0f);
}

void Korv8AudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    // ---- Unified header console (124 px) -----------------------------------------
    // Row 1: logo + engine screen + preset display + master section.
    // Row 2: BPM -/+, transport, pattern, PRESETS, engine selector.
    auto header = area.removeFromTop (124);
    engineDisplay.setBounds (170, 8, 460, 56);
    topBarPresetDisplay.setBounds (644, 8, 220, 56);
    presetPrevButton.setBounds (872, 20, 44, 32);
    presetNextButton.setBounds (922, 20, 44, 32);

    bpmDisplay.setBounds (22, 72, 100, 44);   // vertical drag: up/down = BPM
    playButton.setBounds (136, 74, 56, 40);
    stopButton.setBounds (200, 74, 56, 40);
    patternPrevButton.setBounds (272, 79, 30, 30);
    patternDisplay.setBounds (308, 72, 70, 44);
    patternNextButton.setBounds (384, 79, 30, 30);
    presetsNavButton.setBounds (426, 79, 86, 30);

    int navX = 528;
    for (auto* b : navButtons)
    {
        const int w = (b->getButtonText() == "SEQUENCER") ? 150 : 110;
        b->setBounds (navX, 79, w, 30);
        navX += w + 12;
    }

    // Master section: horizontal fader + horizontal meters.
    auto right = header.removeFromRight (200).reduced (12, 8);
    masterLabel.setBounds (right.removeFromTop (16));
    right.removeFromTop (6);
    meterL.setBounds (right.removeFromTop (10));
    right.removeFromTop (4);
    meterR.setBounds (right.removeFromTop (10));
    right.removeFromTop (8);
    masterFader.setBounds (right.removeFromBottom (28));

    // ---- Bottom: 16-step sequencer strip (always visible) -----------------------------
    seqPage.setBounds (area.removeFromBottom (160).reduced (14, 6));

    // ---- Center: engine page (selector lives inside the header console) ----------
    auto content = area.reduced (14);
    content.removeFromTop (10);

    synthPage.setBounds (content);
    drumPage.setBounds (content);
    presetsPage.setBounds (content);

    // ---- Sequencer strip layout ---------------------------------------------------------
    {
        auto r = seqPage.getLocalBounds();
        seqTrackSelector.setBounds (r.removeFromTop (40));
        r.removeFromTop (6);

        // 16 step cells in a single hardware row.
        constexpr int gap = 6;
        const int cellW = (r.getWidth() - 15 * gap) / 16;
        for (int i = 0; i < 16; ++i)
            seqSteps[i].setBounds (r.getX() + i * (cellW + gap), r.getY(), cellW, 56);
        r.removeFromTop (56);
        r.removeFromTop (6);

        // Status row: pattern/step readout, voices, track LEDs, lock/clear, status.
        auto row = r;
        seqStatusDisplay.setBounds (row.removeFromLeft (280));
        row.removeFromLeft (10);
        voiceDisplay.setBounds (row.removeFromLeft (96));
        row.removeFromLeft (10);
        for (auto& led : trackLeds)
            led.setBounds (row.removeFromLeft (22).reduced (0, 7));
        row.removeFromLeft (12);
        seqLockButton.setBounds (row.removeFromLeft (84).reduced (2, 0));
        row.removeFromLeft (6);
        seqClearButton.setBounds (row.removeFromLeft (84).reduced (2, 0));
        subtitleLabel.setBounds (row.removeFromRight (80));
        statusLabel.setBounds (row);
    }

    // ---- DRUMS page layout ------------------------------------------------------------
    {
        auto r = drumPage.getLocalBounds();
        trackSelector.setBounds (r.removeFromTop (52));
        r.removeFromTop (12);

        auto left = r.removeFromLeft (340);
        r.removeFromLeft (12);
        drumTrackPanel.setBounds (left);
        drumSoundPanel.setBounds (r);

        // Left panel: trigger, meter, volume/pan, mute/solo.
        {
            auto lp = left.reduced (14);
            lp.removeFromTop (26); // caption
            auto trigRow = lp.removeFromTop (36);
            triggerButton.setBounds (trigRow.removeFromLeft (trigRow.getWidth() / 2).reduced (0, 2));
            drumSoundButton.setBounds (trigRow.reduced (0, 2));
            lp.removeFromTop (8);
            drumTrackMeter.setBounds (lp.removeFromTop (22));
            lp.removeFromTop (12);

            auto knobsRow = lp.removeFromTop (120);
            const int cw = knobsRow.getWidth() / 2;
            auto c1 = knobsRow.removeFromLeft (cw);
            drumVolumeLabel.setBounds (c1.removeFromTop (14));
            drumVolumeKnob.setBounds (c1.reduced (2, 1));
            drumPanLabel.setBounds (knobsRow.removeFromTop (14));
            drumPanKnob.setBounds (knobsRow.reduced (2, 1));

            lp.removeFromTop (10);
            auto btnRow = lp.removeFromTop (34);
            drumMuteButton.setBounds (btnRow.removeFromLeft (btnRow.getWidth() / 2).reduced (2, 0));
            drumSoloButton.setBounds (btnRow.reduced (2, 0));

            // ---- Sampler section ------------------------------------------------
            lp.removeFromTop (8);
            auto srcRow = lp.removeFromTop (26);
            const int srcW = srcRow.getWidth() / 2;
            for (auto* b : drumSourceButtons)
                b->setBounds (srcRow.removeFromLeft (srcW).reduced (2, 0));
            lp.removeFromTop (6);

            auto loadRow = lp.removeFromTop (40);
            loadSampleButton.setBounds (loadRow.removeFromLeft (90).reduced (2, 2));
            loadRow.removeFromLeft (8);
            sampleDisplay.setBounds (loadRow);
            lp.removeFromTop (6);

            auto pitchCell = lp.removeFromTop (90);
            drumSampPitchLabel.setBounds (pitchCell.removeFromTop (14));
            drumSampPitchKnob.setBounds (pitchCell.reduced (2, 1));
        }

        // Right panel: up to 7 synth parameter knobs in 2 rows (4 + 3).
        {
            auto sp = r.reduced (14);
            sp.removeFromTop (26); // caption
            constexpr int gap = 14;
            const int slotW = (sp.getWidth() - 3 * gap) / 4;
            const int rowH = (sp.getHeight() - gap) / 2;

            for (int i = 0; i < Korv::Drums::maxSynthParamsPerTrack; ++i)
            {
                const int row = i / 4;
                const int col = i % 4;
                auto cell = juce::Rectangle<int> (sp.getX() + col * (slotW + gap),
                                                  sp.getY() + row * (rowH + gap),
                                                  slotW, rowH);
                synthLabels[(size_t) i].setBounds (cell.removeFromTop (14));
                synthKnobs[(size_t) i].setBounds (cell.reduced (2, 1));
            }
        }
    }

    // ---- SYNTH page layout ----------------------------------------------------------------
    {
        auto sp = synthPage.getLocalBounds();
        constexpr int gap = 14;

        auto topRow = sp.removeFromTop (juce::roundToInt ((float) sp.getHeight() * 0.52f));
        sp.removeFromTop (gap);
        auto bottomRow = sp;

        auto oscR = topRow.removeFromLeft ((topRow.getWidth() - 2 * gap) * 38 / 100);
        topRow.removeFromLeft (gap);
        auto fmR = topRow.removeFromLeft ((topRow.getWidth() - gap) * 58 / 100);
        topRow.removeFromLeft (gap);
        auto outputR = topRow;

        oscPanel.setBounds (oscR);
        fmPanel.setBounds (fmR);
        outputPanel.setBounds (outputR);

        auto filterR = bottomRow.removeFromLeft ((bottomRow.getWidth() - gap) * 44 / 100);
        bottomRow.removeFromLeft (gap);
        auto envR = bottomRow;

        filterPanel.setBounds (filterR);
        envPanel.setBounds (envR);

        auto placeKnob = [] (juce::Rectangle<int> cell, juce::Label& label, PixelKnob& knob)
        {
            label.setBounds (cell.removeFromTop (14));
            knob.setBounds (cell.reduced (2, 1));
        };

        auto placeButtonRow = [] (juce::Rectangle<int> cell, juce::Label& label,
                                  juce::OwnedArray<PixelButton>& group, int rowHeight = 24)
        {
            label.setBounds (cell.removeFromTop (14));
            cell.removeFromTop (2);
            auto row = cell.removeFromTop (rowHeight);
            const int w = row.getWidth() / juce::jmax (1, group.size());
            for (auto* b : group)
                b->setBounds (row.removeFromLeft (w).reduced (2, 0));
        };

        // Oscillator panel: osc selector, waveform buttons + display,
        // 6 knobs (LEVEL/TUNE/FINE/SUB/NOISE/GLIDE), noise color.
        {
            auto r = oscR.reduced (14);
            r.removeFromTop (24); // caption

            auto selRow = r.removeFromTop (26);
            const int selW = selRow.getWidth() / Korv::numOscillators;
            for (auto* b : oscSelectorButtons)
                b->setBounds (selRow.removeFromLeft (selW).reduced (2, 0));
            r.removeFromTop (6);

            placeButtonRow (r.removeFromTop (36), waveformLabel, waveformButtons);
            r.removeFromTop (4);
            waveformDisplay.setBounds (r.removeFromTop (40));
            r.removeFromTop (6);

            auto knobs = r.removeFromTop (r.getHeight() - 36);
            const int cellW = knobs.getWidth() / 6;
            placeKnob (knobs.removeFromLeft (cellW), oscLevelLabel, oscLevelKnob);
            placeKnob (knobs.removeFromLeft (cellW), oscTuneLabel, oscTuneKnob);
            placeKnob (knobs.removeFromLeft (cellW), oscFineLabel, oscFineKnob);
            placeKnob (knobs.removeFromLeft (cellW), subLabel, subKnob);
            placeKnob (knobs.removeFromLeft (cellW), noiseLabel, noiseKnob);
            placeKnob (knobs, glideLabel, glideKnob);

            r.removeFromTop (4);
            placeButtonRow (r, noiseColorLabel, noiseColorButtons, 20);
        }

        // FM panel: 2 rows of 3 knobs
        {
            auto r = fmR.reduced (14);
            r.removeFromTop (24); // caption
            const int rowH = (r.getHeight() - 8) / 2;

            auto row1 = r.removeFromTop (rowH);
            const int cellW = row1.getWidth() / 3;
            placeKnob (row1.removeFromLeft (cellW), fmLevelLabel, fmLevelKnob);
            placeKnob (row1.removeFromLeft (cellW), fmRatioLabel, fmRatioKnob);
            placeKnob (row1, fmIndexLabel, fmIndexKnob);

            r.removeFromTop (8);
            auto row2 = r;
            const int cellW2 = row2.getWidth() / 3;
            placeKnob (row2.removeFromLeft (cellW2), fmFeedbackLabel, fmFeedbackKnob);
            placeKnob (row2.removeFromLeft (cellW2), fmEnvAmountLabel, fmEnvAmountKnob);
            placeKnob (row2, fmEnvDecayLabel, fmEnvDecayKnob);
        }

        // Output + wavetable panel: 2x2 knob grid + voice readout.
        {
            auto r = outputR.reduced (14);
            r.removeFromTop (24);
            auto voiceRow = r.removeFromBottom (44);
            const int cw = r.getWidth() / 2;
            const int ch = r.getHeight() / 2;
            const auto cell = [&] (int col, int row)
            {
                return juce::Rectangle<int> (r.getX() + col * cw, r.getY() + row * ch, cw, ch);
            };
            placeKnob (cell (0, 0), volumeLabel, volumeKnob);
            placeKnob (cell (1, 0), wtLevelLabel, wtLevelKnob);
            placeKnob (cell (0, 1), wtPositionLabel, wtPositionKnob);
            placeKnob (cell (1, 1), wtScanLabel, wtScanKnob);
            voiceDisplay.setBounds (voiceRow);
        }

        // Filter panel: type buttons, 3 knobs, then 2 filter-env knobs
        {
            auto r = filterR.reduced (14);
            r.removeFromTop (24);
            placeButtonRow (r.removeFromTop (42), filterTypeLabel, filterTypeButtons);
            r.removeFromTop (8);

            auto row1 = r.removeFromTop ((r.getHeight() - 8) / 2);
            const int cellW = row1.getWidth() / 3;
            placeKnob (row1.removeFromLeft (cellW), cutoffLabel, cutoffKnob);
            placeKnob (row1.removeFromLeft (cellW), resonanceLabel, resonanceKnob);
            placeKnob (row1, driveLabel, driveKnob);

            r.removeFromTop (8);
            auto row2 = r;
            const int cellW2 = row2.getWidth() / 3;
            placeKnob (row2.removeFromLeft (cellW2), filterEnvAmountLabel, filterEnvAmountKnob);
            placeKnob (row2.removeFromLeft (cellW2), filterEnvDecayLabel, filterEnvDecayKnob);
        }

        // Envelope panel: 4 knobs + envelope display
        {
            auto r = envR.reduced (14);
            r.removeFromTop (24);
            auto displayR = r.removeFromRight (r.getWidth() * 32 / 100);
            r.removeFromRight (gap);
            envelopeDisplay.setBounds (displayR);

            const int cellW = (r.getWidth() - 3 * gap) / 4;
            placeKnob (r.removeFromLeft (cellW), attackLabel, attackKnob);
            r.removeFromLeft (gap);
            placeKnob (r.removeFromLeft (cellW), decayLabel, decayKnob);
            r.removeFromLeft (gap);
            placeKnob (r.removeFromLeft (cellW), sustainLabel, sustainKnob);
            r.removeFromLeft (gap);
            placeKnob (r, releaseLabel, releaseKnob);
        }
    }

    // ---- PRESETS page layout --------------------------------------------------------------
    {
        auto r = presetsPage.getLocalBounds();
        constexpr int gap = 12;

        auto left = r.removeFromLeft (190);
        r.removeFromLeft (gap);
        auto rightArea = r;

        categoriesPanel.setBounds (left);
        presetsPanel.setBounds (rightArea);

        // Category buttons (vertical stack inside the categories panel)
        {
            auto c = left.reduced (10);
            c.removeFromTop (26); // caption
            const int h = 30;
            for (auto* b : categoryButtons)
            {
                b->setBounds (c.removeFromTop (h).reduced (0, 2));
                c.removeFromTop (4);
            }
        }

        // Preset list + controls (inside the presets panel)
        {
            auto p = rightArea.reduced (14);
            p.removeFromTop (26); // caption

            auto bottom = p.removeFromBottom (118);
            p.removeFromBottom (gap);
            presetList.setBounds (p);

            bottom.removeFromTop (8);
            auto row = bottom.removeFromTop (34);
            prevButton.setBounds (row.removeFromLeft (78).reduced (2, 0));
            row.removeFromLeft (6);
            nextButton.setBounds (row.removeFromLeft (78).reduced (2, 0));
            row.removeFromLeft (12);
            auto nameCol = row.removeFromLeft (212);
            presetNameLabel.setBounds (nameCol.removeFromTop (12));
            presetNameEditor.setBounds (nameCol.reduced (0, 1));
            row.removeFromLeft (12);
            saveButton.setBounds (row.removeFromLeft (78).reduced (2, 0));
            row.removeFromLeft (6);
            deleteButton.setBounds (row.removeFromLeft (78).reduced (2, 0));
            row.removeFromLeft (6);
            favButton.setBounds (row.removeFromLeft (78).reduced (2, 0));

            bottom.removeFromTop (8);
            currentPresetDisplay.setBounds (bottom);
        }
    }
}
