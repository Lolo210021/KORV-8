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

    // Added in state version 2 (Phase 2, part 1)
    inline const juce::String filterType { "filterType" };
    inline const juce::String filterDrive{ "filterDrive" };
    inline const juce::String subLevel   { "subLevel"   };
    inline const juce::String noiseLevel { "noiseLevel" };
    inline const juce::String noiseColor { "noiseColor" };
    inline const juce::String glideTime  { "glideTime"  };

    // Added in state version 3 (UI redesign)
    inline const juce::String masterGain { "masterGain" };
}

/** Version of the serialized plugin state written by getStateInformation().
    Bump this whenever the state format changes, and add a migration step in
    Korv8AudioProcessor::setStateInformation().

    v1: initial 8 parameters.
    v2: adds filterType, filterDrive, subLevel, noiseLevel, noiseColor,
        glideTime. v1 states load unchanged: missing parameters keep their
        default values (no data transformation required).
    v3: adds masterGain. v2 states load unchanged (same optional-child
        mechanism). */
constexpr int currentStateVersion = 3;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace Korv
