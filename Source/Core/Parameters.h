#pragma once

#include <JuceHeader.h>

namespace Korv
{

/** Stable parameter identifiers.

    These strings are part of the saved-state format and of the DAW
    automation contract: NEVER rename an existing ID. New parameters get
    new IDs. The second field of juce::ParameterID is a version hint that
    future migrations can use when a parameter's range changes. */
namespace ParamIDs
{
    inline const juce::String waveform  { "waveform"  };
    inline const juce::String cutoff    { "cutoff"    };
    inline const juce::String resonance { "resonance" };
    inline const juce::String attack    { "attack"    };
    inline const juce::String decay     { "decay"     };
    inline const juce::String sustain   { "sustain"   };
    inline const juce::String release   { "release"   };
    inline const juce::String volume    { "volume"    };
}

/** Version of the serialized plugin state written by getStateInformation().
    Bump this whenever the state format changes, and add a migration step in
    Korv8AudioProcessor::setStateInformation(). */
constexpr int currentStateVersion = 1;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace Korv
