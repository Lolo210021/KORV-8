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

    // ---- Top bar -------------------------------------------------------------
    subtitleLabel.setText ("HYBRID GROOVEBOX  ·  v0.5.0", juce::dontSendNotification);
    subtitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    subtitleLabel.setColour (juce::Label::textColourId, textSecondary);
    addAndMakeVisible (subtitleLabel);

    addAndMakeVisible (statusDisplay);
    addAndMakeVisible (topBarPresetDisplay);

    masterLabel.setText ("MASTER", juce::dontSendNotification);
    masterLabel.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    masterLabel.setColour (juce::Label::textColourId, textSecondary);
    masterLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (masterLabel);

    addAndMakeVisible (masterFader);
    masterAttachment = std::make_unique<SliderAttachment> (processor.parameters,
                                                           Korv::ParamIDs::masterGain,
                                                           masterFader);
    addAndMakeVisible (meterL);
    addAndMakeVisible (meterR);

    // ---- Navigation -------------------------------------------------------------
    const juce::StringArray pageNames { "SYNTH", "DRUMS", "SEQUENCER", "MIXER",
                                        "FX", "MODULATION", "PERFORMANCE", "PRESETS" };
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

    styleLabel (waveformLabel, "WAVEFORM", synthPage);
    createChoiceButtons (waveformButtons, { "SAW", "SQR", "TRI", "SIN" },
                         Korv::ParamIDs::waveform, synthPage);

    styleLabel (filterTypeLabel, "FILTER TYPE", synthPage);
    createChoiceButtons (filterTypeButtons, { "LP12", "LP24", "HP12", "BP12" },
                         Korv::ParamIDs::filterType, synthPage);

    styleLabel (noiseColorLabel, "NOISE", synthPage);
    createChoiceButtons (noiseColorButtons, { "WHITE", "PINK" },
                         Korv::ParamIDs::noiseColor, synthPage);

    synthPage.addAndMakeVisible (waveformDisplay);
    synthPage.addAndMakeVisible (envelopeDisplay);
    synthPage.addAndMakeVisible (voiceDisplay);

    styleKnob (oscLevelKnob, "Osc Level", 1.0);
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

    styleLabel (oscLevelLabel, "OSC LEVEL", synthPage);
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

    oscLevelAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::oscLevel, oscLevelKnob);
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
    for (auto* b : { &prevButton, &nextButton, &saveButton, &deleteButton })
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

    // ---- Placeholder for not-yet-implemented pages -----------------------------------
    addAndMakeVisible (placeholderPanel);
    addAndMakeVisible (placeholderDisplay);

    // All components exist now: setSize() triggers the first full layout.
    setResizable (true, true);
    setResizeLimits (1080, 680, 1920, 1200);
    setSize (1280, 760);

    showPage (0);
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
    l.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    l.setColour (juce::Label::textColourId, textSecondary);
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
        processor.getPresetManager().loadPreset (*entry);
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

void Korv8AudioProcessorEditor::timerCallback()
{
    // Host tempo / transport status (real values from the audio thread).
    const double bpm = processor.getHostBpm();
    const bool playing = processor.isHostPlaying();
    const int voices = processor.getActiveVoiceCount();

    statusDisplay.setMainText (bpm > 0.0 ? juce::String (bpm, 1) : "--.-", 3);
    statusDisplay.setSubText ((bpm > 0.0 ? (playing ? "HOST SYNC · PLAYING" : "HOST SYNC · STOPPED")
                                         : "NO HOST CLOCK")
                              + juce::String ("  ·  VOICES ") + juce::String (voices) + "/16");

    // Current preset name, always visible (top bar + presets page).
    const auto& presets = processor.getPresetManager();
    topBarPresetDisplay.setMainText (presets.getCurrentPresetName(), 2);
    topBarPresetDisplay.setSubText (presets.getCurrentCategory().toUpperCase());
    currentPresetDisplay.setMainText (presets.getCurrentPresetName(), 2);
    currentPresetDisplay.setSubText (presets.getCurrentCategory().toUpperCase());

    // Master output meters (real measured peaks).
    meterL.setLevel (processor.getOutputPeak (0));
    meterR.setLevel (processor.getOutputPeak (1));

    // Synth page feedback.
    const auto& params = processor.parameters;
    waveformDisplay.setWaveformType ((int) params.getRawParameterValue (Korv::ParamIDs::waveform)->load());
    envelopeDisplay.setADSR (params.getRawParameterValue (Korv::ParamIDs::attack)->load(),
                             params.getRawParameterValue (Korv::ParamIDs::decay)->load(),
                             params.getRawParameterValue (Korv::ParamIDs::sustain)->load(),
                             params.getRawParameterValue (Korv::ParamIDs::release)->load());
    voiceDisplay.setMainText (juce::String (voices), 3);
    voiceDisplay.setSubText ("VOICES / 16");

    updateChoiceGroup (waveformButtons, Korv::ParamIDs::waveform);
    updateChoiceGroup (filterTypeButtons, Korv::ParamIDs::filterType);
    updateChoiceGroup (noiseColorButtons, Korv::ParamIDs::noiseColor);
}

void Korv8AudioProcessorEditor::showPage (int index)
{
    if (index == currentPage)
        return;

    currentPage = index;

    const bool isSynth = (index == 0);
    const bool isPresets = (index == 7);
    const bool isPlaceholder = ! isSynth && ! isPresets;

    synthPage.setVisible (isSynth);
    presetsPage.setVisible (isPresets);
    placeholderPanel.setVisible (isPlaceholder);
    placeholderDisplay.setVisible (isPlaceholder);

    if (isPlaceholder)
    {
        static const char* pageNames[] = {
            "", "DRUMS", "SEQUENCER", "MIXER", "FX", "MODULATION", "PERFORMANCE", ""
        };
        static const char* pagePhases[] = {
            "",
            "DRUM ENGINE · 8 TRACKS · IN DEVELOPMENT",
            "STEP SEQUENCER · P-LOCKS · IN DEVELOPMENT",
            "MIXER · 9 CHANNELS · IN DEVELOPMENT",
            "EFFECTS · DELAY/REVERB/DISTORTION · IN DEVELOPMENT",
            "MODULATION MATRIX · LFOs · IN DEVELOPMENT",
            "PERFORMANCE MACROS · SONG MODE · IN DEVELOPMENT",
            ""
        };
        placeholderDisplay.setMainText (pageNames[index], 4);
        placeholderDisplay.setSubText (pagePhases[index]);
    }

    for (int i = 0; i < navButtons.size(); ++i)
        navButtons[i]->setToggleState (i == index, juce::dontSendNotification);
}

void Korv8AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);

    // ---- Top bar ---------------------------------------------------------------
    auto topBar = getLocalBounds().removeFromTop (76);
    g.setColour (panel);
    g.fillRect (topBar);
    g.setColour (border);
    g.drawLine (0.0f, 76.0f, (float) getWidth(), 76.0f);

    // Pixel-font logo.
    PixelFont::drawText (g, "KORV-8", 22, 16, 4, textPrimary);

    // Pixel decoration: small square glyph next to the logo.
    g.setColour (textSecondary);
    for (int i = 0; i < 4; ++i)
        g.fillRect (22 + i * 8, 48, 5, 5);

    // ---- Navigation bar -----------------------------------------------------------
    auto navBar = getLocalBounds().removeFromTop (76 + 36).removeFromBottom (36);
    g.setColour (panel);
    g.fillRect (navBar);
    g.setColour (border);
    g.drawLine (0.0f, 112.0f, (float) getWidth(), 112.0f);
}

void Korv8AudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    // ---- Top bar -------------------------------------------------------------------
    auto topBar = area.removeFromTop (76);
    subtitleLabel.setBounds (22, 52, 260, 16);
    statusDisplay.setBounds (290, 10, 260, 56);
    topBarPresetDisplay.setBounds (560, 10, juce::jmax (100, getWidth() - 560 - 320), 56);

    auto right = topBar.removeFromRight (310).reduced (12, 10);
    meterR.setBounds (right.removeFromRight (14));
    right.removeFromRight (6);
    meterL.setBounds (right.removeFromRight (14));
    right.removeFromRight (14);
    masterFader.setBounds (right.removeFromBottom (26));
    masterLabel.setBounds (right);

    // ---- Navigation ------------------------------------------------------------------
    auto navBar = area.removeFromTop (36);
    const int navWidth = navBar.getWidth() / juce::jmax (1, navButtons.size());
    for (auto* b : navButtons)
        b->setBounds (navBar.removeFromLeft (navWidth).reduced (3, 5));

    // ---- Content -----------------------------------------------------------------------
    auto content = area.reduced (14);
    synthPage.setBounds (content);
    presetsPage.setBounds (content);
    placeholderPanel.setBounds (content);
    placeholderDisplay.setBounds (content.reduced (40, 120));

    // ---- SYNTH page layout ----------------------------------------------------------------
    {
        auto sp = synthPage.getLocalBounds();
        constexpr int gap = 10;

        auto topRow = sp.removeFromTop (juce::roundToInt ((float) sp.getHeight() * 0.46f));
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

        // Oscillator panel: waveform buttons, display, 4 knobs, noise color
        {
            auto r = oscR.reduced (12);
            r.removeFromTop (24); // caption
            placeButtonRow (r.removeFromTop (42), waveformLabel, waveformButtons);
            r.removeFromTop (6);
            waveformDisplay.setBounds (r.removeFromTop (56));
            r.removeFromTop (8);

            auto knobs = r.removeFromTop (r.getHeight() - 44);
            const int cellW = knobs.getWidth() / 4;
            placeKnob (knobs.removeFromLeft (cellW), oscLevelLabel, oscLevelKnob);
            placeKnob (knobs.removeFromLeft (cellW), subLabel, subKnob);
            placeKnob (knobs.removeFromLeft (cellW), noiseLabel, noiseKnob);
            placeKnob (knobs, glideLabel, glideKnob);

            r.removeFromTop (4);
            placeButtonRow (r, noiseColorLabel, noiseColorButtons, 22);
        }

        // FM panel: 2 rows of 3 knobs
        {
            auto r = fmR.reduced (12);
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

        // Output panel
        {
            auto r = outputR.reduced (12);
            r.removeFromTop (24);
            auto knobCell = r.removeFromTop (r.getHeight() - 74);
            placeKnob (knobCell, volumeLabel, volumeKnob);
            r.removeFromTop (6);
            voiceDisplay.setBounds (r);
        }

        // Filter panel: type buttons, 3 knobs, then 2 filter-env knobs
        {
            auto r = filterR.reduced (12);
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
            auto r = envR.reduced (12);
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
            auto p = rightArea.reduced (12);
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

            bottom.removeFromTop (8);
            currentPresetDisplay.setBounds (bottom);
        }
    }
}
