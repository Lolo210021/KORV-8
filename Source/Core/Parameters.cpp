#include "Parameters.h"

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

    return { params.begin(), params.end() };
}

} // namespace Korv
