#pragma once

#include <JuceHeader.h>
#include "Drums/DrumParams.h"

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

    // Added in state version 5 (FM engine + filter envelope)
    inline const juce::String oscLevel       { "oscLevel" };
    inline const juce::String fmLevel        { "fmLevel" };
    inline const juce::String fmRatio        { "fmRatio" };
    inline const juce::String fmIndex        { "fmIndex" };
    inline const juce::String fmFeedback     { "fmFeedback" };
    inline const juce::String fmEnvAmount    { "fmEnvAmount" };
    inline const juce::String fmEnvDecay     { "fmEnvDecay" };
    inline const juce::String filterEnvAmount{ "filterEnvAmount" };
    inline const juce::String filterEnvDecay { "filterEnvDecay" };

    // Added in state version 7 (multi-oscillator: osc 1 tune/fine,
    // oscillators 2 and 3 with wave/tune/fine/level each).
    inline const juce::String osc1Tune  { "osc1Tune"  };
    inline const juce::String osc1Fine  { "osc1Fine"  };
    inline const juce::String osc2Wave  { "osc2Wave"  };
    inline const juce::String osc2Tune  { "osc2Tune"  };
    inline const juce::String osc2Fine  { "osc2Fine"  };
    inline const juce::String osc2Level { "osc2Level" };
    inline const juce::String osc3Wave  { "osc3Wave"  };
    inline const juce::String osc3Tune  { "osc3Tune"  };
    inline const juce::String osc3Fine  { "osc3Fine"  };
    inline const juce::String osc3Level { "osc3Level" };

    // Added in state version 8+ (wavetable engine).
    inline const juce::String wtLevel    { "wtLevel"    };
    inline const juce::String wtPosition { "wtPosition" };
    inline const juce::String wtScan     { "wtScan"     };
}

/** Stable parameter count of independently tunable oscillators. */
inline constexpr int numOscillators = 3;

/** Parameter ID for one oscillator control.
    osc = 0..2, key in { "wave", "tune", "fine", "level" }.
    Oscillator 1 reuses the original IDs (waveform / oscLevel) so existing
    presets and states keep working unchanged. */
inline juce::String oscillatorParamId (int osc, const juce::String& key)
{
    if (osc == 0)
    {
        if (key == "wave")  return ParamIDs::waveform;
        if (key == "level") return ParamIDs::oscLevel;
        if (key == "tune")  return ParamIDs::osc1Tune;
        return ParamIDs::osc1Fine;
    }

    const juce::String prefix = "osc" + juce::String (osc + 1);
    if (key == "wave")  return prefix + "Wave";
    if (key == "tune")  return prefix + "Tune";
    if (key == "fine")  return prefix + "Fine";
    return prefix + "Level";
}

/** All patch (sound-design) parameter IDs, in a stable order.
    masterGain is deliberately excluded: it is a performance control,
    not part of a patch. Used by the preset system. */
inline const juce::StringArray& allPatchParameterIds()
{
    // Built once: synth parameters + every drum track's volume/pan and
    // synthesis parameters (mute/solo are performance states, not sound,
    // so they are intentionally excluded from presets).
    static const juce::StringArray ids = [] {
        juce::StringArray list {
            ParamIDs::waveform, ParamIDs::cutoff, ParamIDs::resonance,
            ParamIDs::attack, ParamIDs::decay, ParamIDs::sustain, ParamIDs::release,
            ParamIDs::volume, ParamIDs::filterType, ParamIDs::filterDrive,
            ParamIDs::subLevel, ParamIDs::noiseLevel, ParamIDs::noiseColor,
            ParamIDs::glideTime, ParamIDs::oscLevel,
            ParamIDs::fmLevel, ParamIDs::fmRatio, ParamIDs::fmIndex,
            ParamIDs::fmFeedback, ParamIDs::fmEnvAmount, ParamIDs::fmEnvDecay,
            ParamIDs::filterEnvAmount, ParamIDs::filterEnvDecay,
            ParamIDs::wtLevel, ParamIDs::wtPosition, ParamIDs::wtScan
        };

        // Multi-oscillator controls (oscillator 1 tune/fine + oscillators
        // 2 and 3 wave/tune/fine/level).
        for (int o = 0; o < numOscillators; ++o)
            for (const auto* key : { "wave", "tune", "fine", "level" })
            {
                const auto id = oscillatorParamId (o, key);
                if (! list.contains (id))
                    list.add (id);
            }

        for (int t = 0; t < Drums::numTracks; ++t)
        {
            list.add (Drums::parameterId (t, "volume"));
            list.add (Drums::parameterId (t, "pan"));
            const auto& def = Drums::getTrackDef (t);
            for (int i = 0; i < def.numSynthParams; ++i)
                list.add (Drums::parameterId (t, def.synthParams[i].key));
        }
        return list;
    }();
    return ids;
}

/** Version of the serialized plugin state written by getStateInformation().
    Bump this whenever the state format changes, and add a migration step in
    Korv8AudioProcessor::setStateInformation().

    v1: initial 8 parameters.
    v2: adds filterType, filterDrive, subLevel, noiseLevel, noiseColor,
        glideTime. v1 states load unchanged: missing parameters keep their
        default values (no data transformation required).
    v3: adds masterGain. v2 states load unchanged (same optional-child
        mechanism).
    v4: adds the "preset"/"presetCategory" attributes on the root element
        (current preset name display). Additive; older states load unchanged.
    v5: adds oscLevel, the FM engine parameters (fmLevel, fmRatio, fmIndex,
        fmFeedback, fmEnvAmount, fmEnvDecay) and the filter envelope
        (filterEnvAmount, filterEnvDecay). Optional children; older states
        load unchanged with the new parameters at their defaults
        (fmLevel = 0 and filterEnvAmount = 0, so old patches sound
        identical).
    v6: adds the drum engine parameters (per-track volume/pan/mute/solo +
        synthesis params, IDs "drum.<track>.<param>"). Optional children;
        older states load unchanged. */
constexpr int currentStateVersion = 8;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace Korv
