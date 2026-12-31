#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/Parameters.h"

Korv8AudioProcessor::Korv8AudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", Korv::createParameterLayout()),
      engine (parameters)
{
}

void Korv8AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepareToPlay (sampleRate, samplesPerBlock);
}

void Korv8AudioProcessor::releaseResources()
{
    engine.reset();
}

void Korv8AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Instrument with no input bus: always start from silence.
    buffer.clear();

    engine.renderBlock (buffer, midi);
}

juce::AudioProcessorEditor* Korv8AudioProcessor::createEditor()
{
    return new Korv8AudioProcessorEditor (*this);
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
    xml->addChildElement (parameters.copyState().createXml().release());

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
    // Future migrations go here, e.g.:
    //     if (version < 3) { ...upgrade a version-2 tree to version 3... }
    // ----------------------------------------------------------------------

    if (version > Korv::currentStateVersion)
        DBG ("KORV-8: loading state version " << version
             << " with a build that supports up to version "
             << Korv::currentStateVersion << " (best effort)");

    parameters.replaceState (juce::ValueTree::fromXml (*stateXml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Korv8AudioProcessor();
}
