#include "Parameters.h"
#include "../Drums/DrumParams.h"

namespace Korv
{

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;

    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::waveform, 1 }, "Waveform",
        StringArray { "Saw", "Square", "Triangle", "Sine" }, 0));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::cutoff, 1 }, "Cutoff",
        NormalisableRange<float> (30.0f, 18000.0f, 1.0f, 0.35f), 12000.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::resonance, 1 }, "Resonance",
        NormalisableRange<float> (0.1f, 8.0f, 0.01f), 0.7f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::attack, 1 }, "Attack",
        NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.4f), 0.01f,
        AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::decay, 1 }, "Decay",
        NormalisableRange<float> (0.01f, 5.0f, 0.001f, 0.4f), 0.25f,
        AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::sustain, 1 }, "Sustain",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.75f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::release, 1 }, "Release",
        NormalisableRange<float> (0.01f, 8.0f, 0.001f, 0.4f), 0.4f,
        AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::volume, 1 }, "Volume",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.8f));

    // ---- State version 2 (Phase 2, part 1) ----------------------------------

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::filterType, 2 }, "Filter Type",
        StringArray { "LP 12 dB", "LP 24 dB", "HP 12 dB", "BP 12 dB" }, 0));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterDrive, 2 }, "Filter Drive",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::subLevel, 2 }, "Sub Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::noiseLevel, 2 }, "Noise Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::noiseColor, 2 }, "Noise Color",
        StringArray { "White", "Pink" }, 0));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::glideTime, 2 }, "Glide",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f, 0.5f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("s")));

    // ---- State version 3 (UI redesign) ---------------------------------------

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::masterGain, 3 }, "Master",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.8f));

    // ---- State version 5 (FM engine + filter envelope) -------------------------

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::oscLevel, 5 }, "Osc Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fmLevel, 5 }, "FM Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fmRatio, 5 }, "FM Ratio",
        NormalisableRange<float> (0.25f, 16.0f, 0.001f, 0.4f), 1.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fmIndex, 5 }, "FM Index",
        NormalisableRange<float> (0.0f, 12.0f, 0.001f, 0.5f), 0.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fmFeedback, 5 }, "FM Feedback",
        NormalisableRange<float> (0.0f, 0.95f, 0.001f), 0.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fmEnvAmount, 5 }, "FM Env Amount",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fmEnvDecay, 5 }, "FM Env Decay",
        NormalisableRange<float> (0.005f, 2.0f, 0.001f, 0.4f), 0.2f,
        AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterEnvAmount, 5 }, "Filter Env Amount",
        NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterEnvDecay, 5 }, "Filter Env Decay",
        NormalisableRange<float> (0.005f, 2.0f, 0.001f, 0.4f), 0.2f,
        AudioParameterFloatAttributes().withLabel ("s")));

    // ---- State version 6 (drum engine) ----------------------------------------
    Drums::appendDrumParameters (params);

    return { params.begin(), params.end() };
}

} // namespace Korv
