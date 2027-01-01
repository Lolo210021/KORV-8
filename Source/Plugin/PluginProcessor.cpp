#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/Parameters.h"
#include "Drums/FactorySamples.h"

Korv8AudioProcessor::Korv8AudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", Korv::createParameterLayout()),
      engine (parameters),
      presetManager (parameters),
      drumEngine (parameters),
      masterGain (*parameters.getRawParameterValue (Korv::ParamIDs::masterGain))
{
    // Factory samples synthesized in memory (100% royalty-free, no
    // third-party material) so the SAMPLE source works out of the box
    // on all eight drum tracks. Users can still import their own WAVs.
    auto factorySamples = Korv::Drums::createFactorySamples (44100.0);
    for (int t = 0; t < Korv::Drums::numTracks; ++t)
        drumEngine.setSample (t, factorySamples[(size_t) t]);
}

void Korv8AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepareToPlay (sampleRate, samplesPerBlock);
    drumEngine.prepareToPlay (sampleRate, samplesPerBlock);
    blockSize.store (samplesPerBlock);
    sampleRateHz.store (sampleRate);
}

void Korv8AudioProcessor::releaseResources()
{
    engine.reset();
    drumEngine.reset();
}

void Korv8AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Instrument with no input bus: always start from silence.
    buffer.clear();

    // Sequencer: advance the step clock and fire due steps BEFORE rendering
    // so triggered voices sound in this block (block-quantized timing;
    // sample-accurate scheduling is a later phase).
    groovebox.advance (buffer.getNumSamples(), sampleRateHz.load(), hostBpm.load());

    if (const auto mask = groovebox.consumeDrumMask())
        for (int t = 0; t < Korv::Groovebox::numTracks; ++t)
            if (mask & (1u << t))
                drumEngine.pushTrigger (t, 1.0f, groovebox.consumeDecay (t));

    if (const int note = groovebox.consumeSynthNote(); note >= 0)
    {
        const double bpm = hostBpm.load() > 0.0 ? hostBpm.load()
                                                : groovebox.getInternalBpm();
        const int gateSamples = (int) (60.0 / juce::jmax (20.0, bpm) * 0.25
                                       * sampleRateHz.load() * 0.5); // half-step gate
        engine.triggerNote (note, 0.9f, gateSamples);
    }

    // Synth engine (all MIDI channels except 10) + drum engine (channel 10
    // + UI audition triggers + sequencer triggers). Both add into the same
    // master bus.
    engine.renderBlock (buffer, midi);
    drumEngine.renderBlock (buffer, midi);

    // Master bus: safety clipper, then master gain (attenuation only).
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            data[i] = Korv::Dsp::softClip (data[i]);
    }
    buffer.applyGain (masterGain.load());

    // Output metering for the UI (plain atomics, no allocation).
    float peak0 = 0.0f, peak1 = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const float* data = buffer.getReadPointer (ch);
        float peak = 0.0f;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            peak = juce::jmax (peak, std::abs (data[i]));
        if (ch == 0) peak0 = peak; else peak1 = peak;
    }
    peakL.store (peak0);
    peakR.store (buffer.getNumChannels() > 1 ? peak1 : peak0);

    // Host transport info for the top-bar display.
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            if (auto bpm = position->getBpm())
                hostBpm.store (*bpm);
            hostPlaying.store (position->getIsPlaying());
        }
    }
}

juce::AudioProcessorEditor* Korv8AudioProcessor::createEditor()
{
    return new Korv8AudioProcessorEditor (*this);
}

bool Korv8AudioProcessor::loadSampleIntoTrack (int track, const juce::File& file,
                                               juce::String& errorMessage)
{
    if (track < 0 || track >= Korv::Drums::numTracks)
    {
        errorMessage = "Invalid drum track.";
        return false;
    }

    auto data = Korv::Drums::loadSampleFromFile (file, errorMessage);
    if (data == nullptr)
        return false;

    drumEngine.setSample (track, std::move (data));
    samplePaths[(size_t) track] = file.getFullPathName();
    return true;
}

//==============================================================================
// State serialization.
//
// Format (plain XML, documented in docs/ARCHITECTURE.md):
//
//   <KORV8-STATE version="1">
//     <PARAMETERS>
//       <PARAM id="waveform" value="0"/>
//       <PARAM id="cutoff" value="12000"/>
//       ...
//     </PARAMETERS>
//   </KORV8-STATE>
//
// The version attribute drives the migration pipeline in
// setStateInformation(). Sample references, patterns and presets will be
// added as sibling subtrees in later phases without breaking this layout.
//==============================================================================

void Korv8AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto xml = std::make_unique<juce::XmlElement> ("KORV8-STATE");
    xml->setAttribute ("version", Korv::currentStateVersion);
    xml->setAttribute ("preset", presetManager.getCurrentPresetName());
    xml->setAttribute ("presetCategory", presetManager.getCurrentCategory());
    xml->addChildElement (parameters.copyState().createXml().release());

    // Sample references (state version 8): file paths per track, so a
    // project reopens with its samples (missing files are reported by
    // the UI when loading fails).
    auto* samplesXml = xml->createNewChildElement ("SAMPLES");
    for (int t = 0; t < Korv::Drums::numTracks; ++t)
    {
        if (samplePaths[(size_t) t].isNotEmpty())
        {
            auto* trackXml = samplesXml->createNewChildElement ("TRACK");
            trackXml->setAttribute ("index", t);
            trackXml->setAttribute ("path", samplePaths[(size_t) t]);
        }
    }

    destData.reset();
    juce::MemoryOutputStream stream (destData, false);
    xml->writeTo (stream);
}

void Korv8AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream (data, (size_t) sizeInBytes, false);
    auto xml = juce::XmlDocument::parse (stream.readEntireStreamAsString());

    if (xml == nullptr || ! xml->hasTagName ("KORV8-STATE"))
        return; // Not a KORV-8 state blob: ignore safely.

    const int version = xml->getIntAttribute ("version", 0);

    auto* stateXml = xml->getChildByName (parameters.state.getType());
    if (stateXml == nullptr)
        return;

    // ---- State migration pipeline ----------------------------------------
    // Version 1 -> 2 (Phase 2, part 1): new parameters (filterType,
    // filterDrive, subLevel, noiseLevel, noiseColor, glideTime) appear as
    // optional PARAM children. A version-1 tree simply has no such children;
    // APVTS keeps the current (default) values for missing parameters, so
    // no data transformation is required.
    if (version < 2)
        DBG ("KORV-8: migrating state version " << version << " to version 2");
    // Version 2 -> 3 (UI redesign): adds the optional masterGain parameter;
    // same optional-child mechanism, no data transformation required.
    if (version < 3)
        DBG ("KORV-8: migrating state version " << version << " to version 3");
    // Version 3 -> 4 (preset system): adds the optional "preset" /
    // "presetCategory" root attributes (display only, no DSP impact).
    if (version < 4)
        DBG ("KORV-8: migrating state version " << version << " to version 4");
    // Version 4 -> 5 (FM engine + filter envelope): adds optional parameters
    // (oscLevel, fm*, filterEnv*). Defaults keep old patches sounding
    // identical (fmLevel = 0, filterEnvAmount = 0, oscLevel = 1).
    if (version < 5)
        DBG ("KORV-8: migrating state version " << version << " to version 5");
    // Version 5 -> 6 (drum engine): adds the optional drum.* parameters
    // (per-track mixer + synthesis). Older states load unchanged.
    if (version < 6)
        DBG ("KORV-8: migrating state version " << version << " to version 6");
    // Version 6 -> 7 (multi-oscillator): adds osc1Tune/osc1Fine and the
    // osc2/osc3 wave/tune/fine/level parameters. Defaults keep old
    // patches bit-identical (osc 2/3 level = 0).
    if (version < 7)
        DBG ("KORV-8: migrating state version " << version << " to version 7");
    // Version 7 -> 8 (sampler): adds per-track source/sampPitch/sampLoop/
    // sampReverse parameters (default: synth source) and the optional
    // SAMPLES subtree with sample file paths.
    if (version < 8)
        DBG ("KORV-8: migrating state version " << version << " to version 8");
    // Future migrations go here, e.g.:
    //     if (version < 7) { ...upgrade a version-6 tree to version 7... }
    // ----------------------------------------------------------------------

    if (version > Korv::currentStateVersion)
        DBG ("KORV-8: loading state version " << version
             << " with a build that supports up to version "
             << Korv::currentStateVersion << " (best effort)");

    presetManager.setCurrentPresetName (xml->getStringAttribute ("preset", "Init Patch"));
    presetManager.setCurrentCategory (xml->getStringAttribute ("presetCategory", "Bass"));

    parameters.replaceState (juce::ValueTree::fromXml (*stateXml));

    // Reload sample references (message thread: file decoding is safe
    // here, never in the audio callback). Missing files are skipped;
    // the track keeps its previous sample.
    if (auto* samplesXml = xml->getChildByName ("SAMPLES"))
    {
        for (int i = 0; i < samplesXml->getNumChildElements(); ++i)
        {
            const auto* trackXml = samplesXml->getChildElement (i);
            if (! trackXml->hasTagName ("TRACK"))
                continue;
            const int track = trackXml->getIntAttribute ("index", -1);
            const auto path = trackXml->getStringAttribute ("path");
            if (track < 0 || track >= Korv::Drums::numTracks || path.isEmpty())
                continue;

            const juce::File file (path);
            if (! file.existsAsFile())
            {
                DBG ("KORV-8: missing sample file " << path);
                continue;
            }

            juce::String error;
            loadSampleIntoTrack (track, file, error);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Korv8AudioProcessor();
}
