#include "PluginEditor.h"
#include "Core/Parameters.h"

using namespace Korv::UI;
using Korv::Theme::background;
using Korv::Theme::panel;
using Korv::Theme::border;
using Korv::Theme::textPrimary;
using Korv::Theme::textSecondary;

Korv8AudioProcessorEditor::Korv8AudioProcessorEditor (Korv8AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    // NOTE: setSize() is called at the END of this constructor. It triggers
    // resized(), which lays out every child — components created after
    // setSize() would never receive bounds (resized() only re-runs when the
    // size actually changes).

    // ---- Top bar -------------------------------------------------------------
    subtitleLabel.setText ("HYBRID GROOVEBOX  ·  v0.3.0", juce::dontSendNotification);
    subtitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    subtitleLabel.setColour (juce::Label::textColourId, textSecondary);
    addAndMakeVisible (subtitleLabel);

    addAndMakeVisible (statusDisplay);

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
    synthPage.addAndMakeVisible (filterPanel);
    synthPage.addAndMakeVisible (envPanel);
    synthPage.addAndMakeVisible (outputPanel);

    styleLabel (waveformLabel, "WAVEFORM");
    createChoiceButtons (waveformButtons, { "SAW", "SQR", "TRI", "SIN" },
                         Korv::ParamIDs::waveform, synthPage);

    styleLabel (filterTypeLabel, "FILTER TYPE");
    createChoiceButtons (filterTypeButtons, { "LP12", "LP24", "HP12", "BP12" },
                         Korv::ParamIDs::filterType, synthPage);

    styleLabel (noiseColorLabel, "NOISE");
    createChoiceButtons (noiseColorButtons, { "WHITE", "PINK" },
                         Korv::ParamIDs::noiseColor, synthPage);

    synthPage.addAndMakeVisible (waveformDisplay);
    synthPage.addAndMakeVisible (envelopeDisplay);
    synthPage.addAndMakeVisible (voiceDisplay);

    styleKnob (subKnob,       "Sub",       0.0);
    styleKnob (noiseKnob,     "Noise",     0.0);
    styleKnob (glideKnob,     "Glide",     0.0);
    styleKnob (cutoffKnob,    "Cutoff",    12000.0);
    styleKnob (resonanceKnob, "Resonance", 0.7);
    styleKnob (driveKnob,     "Drive",     0.0);
    styleKnob (attackKnob,    "Attack",    0.01);
    styleKnob (decayKnob,     "Decay",     0.25);
    styleKnob (sustainKnob,   "Sustain",   0.75);
    styleKnob (releaseKnob,   "Release",   0.4);
    styleKnob (volumeKnob,    "Volume",    0.8);

    styleLabel (subLabel,       "SUB");
    styleLabel (noiseLabel,     "NOISE LVL");
    styleLabel (glideLabel,     "GLIDE");
    styleLabel (cutoffLabel,    "CUTOFF");
    styleLabel (resonanceLabel, "RESONANCE");
    styleLabel (driveLabel,     "DRIVE");
    styleLabel (attackLabel,    "ATTACK");
    styleLabel (decayLabel,     "DECAY");
    styleLabel (sustainLabel,   "SUSTAIN");
    styleLabel (releaseLabel,   "RELEASE");
    styleLabel (volumeLabel,    "VOLUME");

    subAttachment       = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::subLevel,    subKnob);
    noiseAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::noiseLevel,  noiseKnob);
    glideAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::glideTime,   glideKnob);
    cutoffAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::cutoff,      cutoffKnob);
    resonanceAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::resonance,   resonanceKnob);
    driveAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::filterDrive, driveKnob);
    attackAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::attack,      attackKnob);
    decayAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::decay,       decayKnob);
    sustainAttachment   = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::sustain,     sustainKnob);
    releaseAttachment   = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::release,     releaseKnob);
    volumeAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::volume,      volumeKnob);

    // ---- Placeholder for not-yet-implemented pages -----------------------------------
    addAndMakeVisible (placeholderPanel);
    addAndMakeVisible (placeholderDisplay);

    // All components exist now: setSize() triggers the first full layout.
    setResizable (true, true);
    setResizeLimits (980, 620, 1920, 1200);
    setSize (1180, 700);

    showPage (0);
    startTimer (66); // ~15 Hz UI feedback
}

Korv8AudioProcessorEditor::~Korv8AudioProcessorEditor()
{
    stopTimer();
}

void Korv8AudioProcessorEditor::styleLabel (juce::Label& l, const juce::String& text)
{
    l.setText (text, juce::dontSendNotification);
    l.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    l.setColour (juce::Label::textColourId, textSecondary);
    l.setJustificationType (juce::Justification::centred);
    synthPage.addAndMakeVisible (l);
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
    synthPage.setVisible (isSynth);
    placeholderPanel.setVisible (! isSynth);
    placeholderDisplay.setVisible (! isSynth);

    if (! isSynth)
    {
        static const char* pageNames[] = {
            "", "DRUMS", "SEQUENCER", "MIXER", "FX", "MODULATION", "PERFORMANCE", "PRESETS"
        };
        static const char* pagePhases[] = {
            "",
            "DRUM ENGINE · 8 TRACKS · PLANNED: PHASE 2",
            "STEP SEQUENCER · P-LOCKS · PLANNED: PHASE 4",
            "MIXER · 9 CHANNELS · PLANNED: PHASE 6",
            "EFFECTS · DELAY/REVERB/DISTORTION · PLANNED: PHASE 6",
            "MODULATION MATRIX · LFOs · PLANNED: PHASE 3/6",
            "PERFORMANCE MACROS · SONG MODE · PLANNED: PHASE 7",
            "PRESET LIBRARY · PLANNED: PHASE 3"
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
    statusDisplay.setBounds (300, 10, 320, 56);

    auto right = topBar.removeFromRight (360).reduced (12, 10);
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
    placeholderPanel.setBounds (content);
    placeholderDisplay.setBounds (content.reduced (40, 120));

    // ---- SYNTH page layout ----------------------------------------------------------------
    auto sp = synthPage.getLocalBounds();
    constexpr int gap = 10;

    auto topRow = sp.removeFromTop (juce::roundToInt ((float) sp.getHeight() * 0.60f));
    sp.removeFromTop (gap);
    auto bottomRow = sp;

    auto oscR = topRow.removeFromLeft ((topRow.getWidth() - 2 * gap) * 42 / 100);
    topRow.removeFromLeft (gap);
    auto filterR = topRow.removeFromLeft ((topRow.getWidth() - gap) * 58 / 100);
    topRow.removeFromLeft (gap);
    auto outputR = topRow;

    oscPanel.setBounds (oscR);
    filterPanel.setBounds (filterR);
    outputPanel.setBounds (outputR);
    envPanel.setBounds (bottomRow);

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

    // Oscillator panel
    {
        auto r = oscR.reduced (12);
        r.removeFromTop (24); // caption
        placeButtonRow (r.removeFromTop (42), waveformLabel, waveformButtons);
        r.removeFromTop (6);
        waveformDisplay.setBounds (r.removeFromTop (72));
        r.removeFromTop (8);

        auto knobs = r.removeFromTop (r.getHeight() - 46);
        const int cellW = knobs.getWidth() / 3;
        placeKnob (knobs.removeFromLeft (cellW), subLabel, subKnob);
        placeKnob (knobs.removeFromLeft (cellW), noiseLabel, noiseKnob);
        placeKnob (knobs, glideLabel, glideKnob);

        r.removeFromTop (4);
        placeButtonRow (r, noiseColorLabel, noiseColorButtons, 22);
    }

    // Filter panel
    {
        auto r = filterR.reduced (12);
        r.removeFromTop (24);
        placeButtonRow (r.removeFromTop (42), filterTypeLabel, filterTypeButtons);
        r.removeFromTop (10);

        const int cellW = r.getWidth() / 3;
        placeKnob (r.removeFromLeft (cellW), cutoffLabel, cutoffKnob);
        placeKnob (r.removeFromLeft (cellW), resonanceLabel, resonanceKnob);
        placeKnob (r, driveLabel, driveKnob);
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

    // Envelope panel: 4 knobs + envelope display
    {
        auto r = bottomRow.reduced (12);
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
