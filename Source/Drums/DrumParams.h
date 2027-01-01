#pragma once

#include <JuceHeader.h>

namespace Korv::Drums
{

/** One synthesizable drum parameter definition. */
struct ParamDef
{
    const char* key;         // parameter key, ID = "drum.<track>.<key>"
    const char* label;       // UI label
    float minValue, maxValue, defaultValue;
    float skew;              // 1.0 = linear
    bool isChoice = false;
    const char* const* choices = nullptr;
    int numChoices = 0;
};

/** Drum track definition: synthesis kind, MIDI note and synth params. */
struct TrackDef
{
    const char* key;         // e.g. "kick" — ID prefix "drum.kick."
    const char* name;        // UI name, e.g. "KICK"
    int kind;                // DrumVoice::Kind
    int midiNote;            // default trigger note (MIDI channel 10)
    const ParamDef* synthParams;
    int numSynthParams;
};

static const char* flexWaveforms[] = { "Sine", "Tri", "Saw", "Sqr" };

// ---- Per-track synth parameter tables ----------------------------------------
// Each track is genuinely procedural; these parameters drive real DSP.

static const ParamDef kickParams[] = {
    { "pitch",      "PITCH",      30.0f,  150.0f,  50.0f, 0.5f },
    { "punch",      "PUNCH",       1.0f,    4.0f,   2.0f, 1.0f },
    { "pitchDecay", "PITCH DEC",   0.005f,  0.5f,   0.05f, 0.4f },
    { "decay",      "DECAY",       0.05f,   1.5f,   0.25f,  0.4f },
    { "click",      "CLICK",       0.0f,    1.0f,   0.2f,  1.0f },
    { "drive",      "DRIVE",       0.0f,    1.0f,   0.3f,  1.0f },
    { "tone",       "TONE",        200.0f, 8000.0f, 2000.0f, 0.4f },
};

static const ParamDef snareParams[] = {
    { "pitch", "PITCH",  100.0f,  400.0f, 180.0f, 0.5f },
    { "noise", "NOISE",    0.0f,    1.0f,   0.7f, 1.0f },
    { "decay", "DECAY",    0.05f,   0.8f,   0.25f, 0.4f },
    { "tone",  "TONE",    500.0f, 8000.0f, 3000.0f, 0.4f },
    { "drive", "DRIVE",    0.0f,    1.0f,   0.2f, 1.0f },
};

static const ParamDef clapParams[] = {
    { "bursts", "BURSTS",   1.0f,    4.0f,   3.0f, 1.0f },
    { "spread", "SPREAD",   0.0f,   50.0f,  12.0f, 1.0f },
    { "decay",  "DECAY",    0.05f,   0.6f,   0.12f, 0.4f },
    { "tone",   "TONE",   500.0f, 6000.0f, 1500.0f, 0.4f },
    { "drive",  "DRIVE",    0.0f,    1.0f,   0.2f, 1.0f },
};

static const ParamDef hatClosedParams[] = {
    { "pitch",    "PITCH",    200.0f,  800.0f, 400.0f, 0.5f },
    { "decay",    "DECAY",     0.02f,   0.3f,   0.08f, 0.4f },
    { "tone",     "TONE",     2000.0f, 12000.0f, 7000.0f, 0.4f },
    { "metallic", "METALLIC",   0.0f,    1.0f,   0.6f, 1.0f },
    { "noise",    "NOISE",      0.0f,    1.0f,   0.4f, 1.0f },
    { "drive",    "DRIVE",      0.0f,    1.0f,   0.1f, 1.0f },
};

static const ParamDef hatOpenParams[] = {
    { "pitch",    "PITCH",    200.0f,  800.0f, 400.0f, 0.5f },
    { "decay",    "DECAY",     0.1f,    2.0f,   0.5f, 0.4f },
    { "tone",     "TONE",     2000.0f, 12000.0f, 7000.0f, 0.4f },
    { "metallic", "METALLIC",   0.0f,    1.0f,   0.6f, 1.0f },
    { "noise",    "NOISE",      0.0f,    1.0f,   0.4f, 1.0f },
    { "drive",    "DRIVE",      0.0f,    1.0f,   0.1f, 1.0f },
};

static const ParamDef percAParams[] = { // FM percussion / tuned tom
    { "pitch",    "PITCH",     80.0f,  800.0f, 220.0f, 0.5f },
    { "punch",    "PUNCH",     1.0f,    4.0f,   1.0f, 1.0f },
    { "pitchDecay", "PITCH DEC", 0.005f, 0.5f,   0.05f, 0.4f },
    { "decay",    "DECAY",      0.05f,   1.0f,   0.3f, 0.4f },
    { "fmAmount", "FM AMT",     0.0f,    8.0f,   3.0f, 0.5f },
    { "fmRatio",  "FM RATIO",   0.5f,    8.0f,   2.5f, 0.5f },
    { "tone",     "TONE",     500.0f, 8000.0f, 3000.0f, 0.4f },
    { "drive",    "DRIVE",      0.0f,    1.0f,   0.2f, 1.0f },
};

static const ParamDef percBParams[] = { // tuned metallic percussion / tom
    { "pitch",    "PITCH",    100.0f, 1000.0f, 330.0f, 0.5f },
    { "punch",    "PUNCH",     1.0f,    4.0f,   1.0f, 1.0f },
    { "pitchDecay", "PITCH DEC", 0.005f, 0.5f,   0.05f, 0.4f },
    { "decay",    "DECAY",      0.05f,   1.5f,   0.5f, 0.4f },
    { "metallic", "METALLIC",   0.0f,    1.0f,   0.7f, 1.0f },
    { "tone",     "TONE",     1000.0f, 10000.0f, 5000.0f, 0.4f },
    { "drive",    "DRIVE",      0.0f,    1.0f,   0.2f, 1.0f },
};

static const ParamDef flexParams[] = { // flexible tonal/noise percussion
    { "pitch",    "PITCH",     50.0f,  800.0f, 110.0f, 0.5f },
    { "decay",    "DECAY",      0.05f,   2.0f,   0.5f, 0.4f },
    { "waveform", "WAVE",       0.0f,    3.0f,   0.0f, 1.0f, true, flexWaveforms, 4 },
    { "noise",    "NOISE",      0.0f,    1.0f,   0.2f, 1.0f },
    { "tone",     "TONE",     200.0f, 8000.0f, 2000.0f, 0.4f },
    { "drive",    "DRIVE",      0.0f,    1.0f,   0.2f, 1.0f },
};

// Kind values mirror DrumVoice::Kind (keep in sync!).
enum TrackKind { kindKick = 0, kindSnare, kindClap, kindHatClosed,
                 kindHatOpen, kindPercA, kindPercB, kindFlex };

static const TrackDef trackDefs[] = {
    { "kick",  "KICK",   kindKick,      36, kickParams,      7 },
    { "snare", "SNARE",  kindSnare,     38, snareParams,     5 },
    { "clap",  "CLAP",   kindClap,      39, clapParams,      5 },
    { "hatc",  "HAT-C",  kindHatClosed, 42, hatClosedParams, 6 },
    { "hato",  "HAT-O",  kindHatOpen,   46, hatOpenParams,   6 },
    { "perca", "PERC-A", kindPercA,     45, percAParams,     8 },
    { "percb", "PERC-B", kindPercB,     48, percBParams,     7 },
    { "flex",  "FLEX",   kindFlex,      50, flexParams,      6 },
};

inline constexpr int numTracks = 8;
inline constexpr int maxSynthParamsPerTrack = 8;

inline const TrackDef& getTrackDef (int track) { return trackDefs[track]; }

/** Full parameter ID, e.g. parameterId (0, "pitch") -> "drum.kick.pitch". */
inline juce::String parameterId (int track, const juce::String& paramKey)
{
    return "drum." + juce::String (trackDefs[track].key) + "." + paramKey;
}

/** Maps a MIDI note (channel 10) to a track index, or -1. */
inline int noteToTrack (int midiNote)
{
    for (int t = 0; t < numTracks; ++t)
        if (trackDefs[t].midiNote == midiNote)
            return t;
    return -1;
}

/** Appends all drum parameters (mixer + synth, per track) to a layout. */
inline void appendDrumParameters (std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params)
{
    using namespace juce;

    for (int t = 0; t < numTracks; ++t)
    {
        const auto& def = trackDefs[t];
        const juce::String prefix = "drum." + juce::String (def.key) + ".";

        // Mixer controls (DAW-automatable).
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "volume", 6 }, juce::String (def.name) + " Volume",
            NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.8f));
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "pan", 6 }, juce::String (def.name) + " Pan",
            NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f));
        params.push_back (std::make_unique<AudioParameterBool> (
            ParameterID { prefix + "mute", 6 }, juce::String (def.name) + " Mute", false));
        params.push_back (std::make_unique<AudioParameterBool> (
            ParameterID { prefix + "solo", 6 }, juce::String (def.name) + " Solo", false));

        // ---- Sampler controls (state version 8) --------------------------------
        // Source selection: 0 = procedural synthesis, 1 = sample playback.
        params.push_back (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "source", 8 }, juce::String (def.name) + " Source",
            juce::StringArray { "Synth", "Sample" }, 0));
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "sampPitch", 8 }, juce::String (def.name) + " Sample Pitch",
            NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("st")));
        params.push_back (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "sampLoop", 8 }, juce::String (def.name) + " Sample Mode",
            juce::StringArray { "One-Shot", "Loop" }, 0));
        params.push_back (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "sampReverse", 8 }, juce::String (def.name) + " Sample Direction",
            juce::StringArray { "Forward", "Reverse" }, 0));

        // Synthesis parameters.
        for (int i = 0; i < def.numSynthParams; ++i)
        {
            const auto& pd = def.synthParams[i];
            const juce::String id = prefix + pd.key;
            const juce::String name = juce::String (def.name) + " " + pd.label;

            if (pd.isChoice)
            {
                juce::StringArray choices;
                for (int c = 0; c < pd.numChoices; ++c)
                    choices.add (pd.choices[c]);
                params.push_back (std::make_unique<AudioParameterChoice> (
                    ParameterID { id, 6 }, name, choices, (int) pd.defaultValue));
            }
            else
            {
                params.push_back (std::make_unique<AudioParameterFloat> (
                    ParameterID { id, 6 }, name,
                    NormalisableRange<float> (pd.minValue, pd.maxValue, 0.001f, pd.skew),
                    pd.defaultValue));
            }
        }
    }
}

} // namespace Korv::Drums
