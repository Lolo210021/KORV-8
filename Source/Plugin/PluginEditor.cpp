#include "PluginEditor.h"
#include "Core/Parameters.h"

using Korv::Theme::background;
using Korv::Theme::panel;
using Korv::Theme::border;
using Korv::Theme::textPrimary;
using Korv::Theme::textSecondary;

Korv8AudioProcessorEditor::Korv8AudioProcessorEditor (Korv8AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&korvLookAndFeel);

    setSize (1040, 620);
    setResizable (true, true);
    setResizeLimits (860, 540, 1920, 1200);

    // ---- Top bar ----------------------------------------------------------
    titleLabel.setText ("KORV-8", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    titleLabel.setColour (juce::Label::textColourId, textPrimary);
    addAndMakeVisible (titleLabel);

    statusLabel.setText ("v0.2.0  ·  PHASE 2.1: ANALOG DEPTH", juce::dontSendNotification);
    statusLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    statusLabel.setColour (juce::Label::textColourId, textSecondary);
    statusLabel.setJustificationType (juce::Justification::right);
    addAndMakeVisible (statusLabel);

    // ---- Navigation --------------------------------------------------------
    const juce::StringArray pageNames { "SYNTH", "DRUMS", "SEQUENCER", "MIXER",
                                        "FX", "MOD", "PRESETS" };
    for (int i = 0; i < pageNames.size(); ++i)
    {
        auto* b = navButtons.add (new juce::TextButton (pageNames[i]));
        b->setClickingTogglesState (true);
        b->setRadioGroupId (101);
        b->onClick = [this, i] { showPage (i); };
        addAndMakeVisible (b);
    }

    // ---- SYNTH page ---------------------------------------------------------
    addAndMakeVisible (synthPage);
    synthPage.addAndMakeVisible (oscPanel);
    synthPage.addAndMakeVisible (filterPanel);
    synthPage.addAndMakeVisible (envPanel);
    synthPage.addAndMakeVisible (outputPanel);

    styleLabel (waveformLabel, "WAVEFORM");
    waveformBox.addItem ("SAW", 1);
    waveformBox.addItem ("SQUARE", 2);
    waveformBox.addItem ("TRIANGLE", 3);
    waveformBox.addItem ("SINE", 4);
    synthPage.addAndMakeVisible (waveformBox);
    waveformAttachment = std::make_unique<ComboAttachment> (processor.parameters,
                                                            Korv::ParamIDs::waveform,
                                                            waveformBox);

    styleLabel (filterTypeLabel, "FILTER TYPE");
    filterTypeBox.addItem ("LP 12 dB", 1);
    filterTypeBox.addItem ("LP 24 dB", 2);
    filterTypeBox.addItem ("HP 12 dB", 3);
    filterTypeBox.addItem ("BP 12 dB", 4);
    synthPage.addAndMakeVisible (filterTypeBox);
    filterTypeAttachment = std::make_unique<ComboAttachment> (processor.parameters,
                                                              Korv::ParamIDs::filterType,
                                                              filterTypeBox);

    styleLabel (noiseColorLabel, "NOISE COLOR");
    noiseColorBox.addItem ("WHITE", 1);
    noiseColorBox.addItem ("PINK", 2);
    synthPage.addAndMakeVisible (noiseColorBox);
    noiseColorAttachment = std::make_unique<ComboAttachment> (processor.parameters,
                                                              Korv::ParamIDs::noiseColor,
                                                              noiseColorBox);

    styleKnob (cutoffSlider,    "Cutoff",    12000.0);
    styleKnob (resonanceSlider, "Resonance", 0.7);
    styleKnob (driveSlider,     "Drive",     0.0);
    styleKnob (subSlider,       "Sub",       0.0);
    styleKnob (noiseSlider,     "Noise",     0.0);
    styleKnob (glideSlider,     "Glide",     0.0);
    styleKnob (attackSlider,    "Attack",    0.01);
    styleKnob (decaySlider,     "Decay",     0.25);
    styleKnob (sustainSlider,   "Sustain",   0.75);
    styleKnob (releaseSlider,   "Release",   0.4);
    styleKnob (volumeSlider,    "Volume",    0.8);

    styleLabel (cutoffLabel,    "CUTOFF");
    styleLabel (resonanceLabel, "RESONANCE");
    styleLabel (driveLabel,     "DRIVE");
    styleLabel (subLabel,       "SUB");
    styleLabel (noiseLabel,     "NOISE");
    styleLabel (glideLabel,     "GLIDE");
    styleLabel (attackLabel,    "ATTACK");
    styleLabel (decayLabel,     "DECAY");
    styleLabel (sustainLabel,   "SUSTAIN");
    styleLabel (releaseLabel,   "RELEASE");
    styleLabel (volumeLabel,    "VOLUME");

    cutoffAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::cutoff,      cutoffSlider);
    resonanceAttachment = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::resonance,   resonanceSlider);
    driveAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::filterDrive, driveSlider);
    subAttachment       = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::subLevel,    subSlider);
    noiseAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::noiseLevel,  noiseSlider);
    glideAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::glideTime,   glideSlider);
    attackAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::attack,      attackSlider);
    decayAttachment     = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::decay,       decaySlider);
    sustainAttachment   = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::sustain,     sustainSlider);
    releaseAttachment   = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::release,     releaseSlider);
    volumeAttachment    = std::make_unique<SliderAttachment> (processor.parameters, Korv::ParamIDs::volume,      volumeSlider);

    voiceCountLabel.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    voiceCountLabel.setColour (juce::Label::textColourId, textPrimary);
    voiceCountLabel.setJustificationType (juce::Justification::centred);
    synthPage.addAndMakeVisible (voiceCountLabel);

    // ---- Placeholder for not-yet-implemented pages --------------------------
    placeholderLabel.setFont (juce::Font (juce::FontOptions (16.0f)));
    placeholderLabel.setColour (juce::Label::textColourId, textSecondary);
    placeholderLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (placeholderLabel);

    showPage (0);
    startTimer (100);
}

Korv8AudioProcessorEditor::~Korv8AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Korv8AudioProcessorEditor::styleLabel (juce::Label& l, const juce::String& text)
{
    l.setText (text, juce::dontSendNotification);
    l.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    l.setColour (juce::Label::textColourId, textSecondary);
    l.setJustificationType (juce::Justification::centred);
    synthPage.addAndMakeVisible (l);
}

void Korv8AudioProcessorEditor::styleKnob (juce::Slider& s, const juce::String& name,
                                           double defaultValue)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
    s.setName (name);
    s.setDoubleClickReturnValue (true, defaultValue);
    synthPage.addAndMakeVisible (s);
}

void Korv8AudioProcessorEditor::timerCallback()
{
    voiceCountLabel.setText ("VOICES  " + juce::String (processor.getActiveVoiceCount())
                                 + " / " + juce::String (Korv::SynthEngine::maxVoices),
                             juce::dontSendNotification);
}

void Korv8AudioProcessorEditor::showPage (int index)
{
    if (index == currentPage)
        return;

    currentPage = index;

    const bool isSynth = (index == 0);
    synthPage.setVisible (isSynth);
    placeholderLabel.setVisible (! isSynth);

    if (! isSynth)
    {
        static const char* pageDescriptions[] = {
            "",
            "DRUM ENGINE — 8 tracks, synthesis + sampler  ·  planned: Phase 4–5",
            "STEP SEQUENCER — 16/32/64 steps, parameter locks, probability, swing  ·  planned: Phase 6",
            "MIXER — 9 channels, drum/synth/master buses  ·  planned: Phase 7",
            "EFFECTS — distortion, saturation, delay, reverb, modulation  ·  planned: Phase 7",
            "MODULATION MATRIX — 3 LFOs, envelopes, sources × destinations  ·  planned: Phase 3",
            "PRESET MANAGER — factory + user presets, categories  ·  planned: Phase 9",
        };
        placeholderLabel.setText (pageDescriptions[index], juce::dontSendNotification);
    }

    for (int i = 0; i < navButtons.size(); ++i)
        navButtons[i]->setToggleState (i == index, juce::dontSendNotification);
}

void Korv8AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);

    // Top bar
    g.setColour (panel);
    g.fillRect (0, 0, getWidth(), 48);
    g.setColour (border);
    g.drawLine (0.0f, 48.0f, (float) getWidth(), 48.0f);

    // Pixel logo mark: 3x7 white squares forming a "K" pixel glyph.
    g.setColour (textPrimary);
    const int px = 3, ox = 18, oy = 15;
    const bool glyph[7][3] = {
        { true,  false, true  },
        { true,  true,  false },
        { true,  true,  false },
        { true,  true,  true  },
        { true,  true,  false },
        { true,  true,  false },
        { true,  false, true  },
    };
    for (int row = 0; row < 7; ++row)
        for (int col = 0; col < 3; ++col)
            if (glyph[row][col])
                g.fillRect (ox + col * (px + 1), oy + row * (px + 1), px, px);

    // Navigation bar
    g.setColour (panel);
    g.fillRect (0, 48, getWidth(), 34);
    g.setColour (border);
    g.drawLine (0.0f, 82.0f, (float) getWidth(), 82.0f);
}

void Korv8AudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    auto topBar = area.removeFromTop (48);
    titleLabel.setBounds (topBar.removeFromLeft (250).withTrimmedLeft (46).withHeight (48));
    statusLabel.setBounds (topBar.reduced (16, 0));

    auto navBar = area.removeFromTop (34);
    const int navWidth = navBar.getWidth() / juce::jmax (1, navButtons.size());
    for (auto* b : navButtons)
        b->setBounds (navBar.removeFromLeft (navWidth).reduced (2, 4));

    auto content = area.reduced (14);
    synthPage.setBounds (content);
    placeholderLabel.setBounds (content);

    // ---- SYNTH page layout --------------------------------------------------
    auto sp = synthPage.getLocalBounds();
    constexpr int gap = 10;

    auto topRow = sp.removeFromTop (juce::roundToInt ((float) sp.getHeight() * 0.60f));
    sp.removeFromTop (gap);
    auto bottomRow = sp;

    auto oscR = topRow.removeFromLeft ((topRow.getWidth() - 2 * gap) * 2 / 5);
    topRow.removeFromLeft (gap);
    auto filterR = topRow.removeFromLeft ((topRow.getWidth() - gap) / 2);
    topRow.removeFromLeft (gap);
    auto outputR = topRow;

    oscPanel.setBounds (oscR);
    filterPanel.setBounds (filterR);
    outputPanel.setBounds (outputR);
    envPanel.setBounds (bottomRow);

    auto placeKnob = [] (juce::Rectangle<int> cell, juce::Label& label, juce::Slider& slider)
    {
        label.setBounds (cell.removeFromTop (16));
        slider.setBounds (cell.reduced (4, 2));
    };

    auto placeCombo = [] (juce::Rectangle<int> cell, juce::Label& label, juce::ComboBox& box)
    {
        label.setBounds (cell.removeFromTop (16));
        cell.removeFromTop (2);
        box.setBounds (cell.removeFromTop (26));
    };

    // Oscillator panel: waveform combo, then SUB / NOISE / GLIDE knobs,
    // then the noise color combo.
    {
        auto r = oscR.reduced (14);
        r.removeFromTop (26); // caption
        placeCombo (r.removeFromTop (46), waveformLabel, waveformBox);
        r.removeFromTop (8);

        auto knobs = r.removeFromTop (r.getHeight() - 52);
        const int cellW = knobs.getWidth() / 3;
        placeKnob (knobs.removeFromLeft (cellW), subLabel, subSlider);
        placeKnob (knobs.removeFromLeft (cellW), noiseLabel, noiseSlider);
        placeKnob (knobs, glideLabel, glideSlider);

        r.removeFromTop (4);
        placeCombo (r, noiseColorLabel, noiseColorBox);
    }

    // Filter panel: type combo, then CUTOFF / RESONANCE / DRIVE knobs.
    {
        auto r = filterR.reduced (14);
        r.removeFromTop (26);
        placeCombo (r.removeFromTop (46), filterTypeLabel, filterTypeBox);
        r.removeFromTop (8);

        const int cellW = r.getWidth() / 3;
        placeKnob (r.removeFromLeft (cellW), cutoffLabel, cutoffSlider);
        placeKnob (r.removeFromLeft (cellW), resonanceLabel, resonanceSlider);
        placeKnob (r, driveLabel, driveSlider);
    }

    // Output panel
    {
        auto r = outputR.reduced (14);
        r.removeFromTop (26);
        auto knobCell = r.removeFromTop (r.getHeight() - 26);
        placeKnob (knobCell, volumeLabel, volumeSlider);
        voiceCountLabel.setBounds (r);
    }

    // Envelope panel
    {
        auto r = bottomRow.reduced (14);
        r.removeFromTop (26);
        const int cellW = (r.getWidth() - 3 * gap) / 4;
        placeKnob (r.removeFromLeft (cellW), attackLabel, attackSlider);
        r.removeFromLeft (gap);
        placeKnob (r.removeFromLeft (cellW), decayLabel, decaySlider);
        r.removeFromLeft (gap);
        placeKnob (r.removeFromLeft (cellW), sustainLabel, sustainSlider);
        r.removeFromLeft (gap);
        placeKnob (r, releaseLabel, releaseSlider);
    }
}
