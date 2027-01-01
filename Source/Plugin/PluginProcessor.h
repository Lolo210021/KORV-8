#pragma once

#include <JuceHeader.h>
#include "Audio/SynthEngine.h"
#include "Core/PresetManager.h"
#include "Core/DspUtils.h"
#include "Drums/DrumEngine.h"
#include "Sequencer/Groovebox.h"

class Korv8AudioProcessor final : public juce::AudioProcessor
{
public:
    Korv8AudioProcessor();
    ~Korv8AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KORV-8"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    int getActiveVoiceCount() const { return engine.getActiveVoiceCount(); }

    // ---- Real-time feedback for the UI (lock-free atomics) -------------------
    /** Peak of the last rendered block per channel (0..1). */
    float getOutputPeak (int channel) const
    {
        return channel == 0 ? peakL.load() : peakR.load();
    }

    /** Host tempo from the play head (0 when the host provides none). */
    double getHostBpm() const { return hostBpm.load(); }
    bool isHostPlaying() const { return hostPlaying.load(); }

    juce::AudioProcessorValueTreeState parameters;

    Korv::PresetManager& getPresetManager() noexcept { return presetManager; }

    /** UI drum audition trigger (message thread, lock-free queue). */
    void triggerDrum (int track, float velocity) { drumEngine.pushTrigger (track, velocity); }

    /** Per-track drum peak of the last block (0..1), for UI meters. */
    float getDrumPeak (int track) const { return drumEngine.getTrackPeak (track); }

    /** Transport + pattern state for the sequencer UI (generates no sound). */
    Korv::Groovebox groovebox;

    /** Loads a WAV file into a drum track's sampler (message thread only:
        file decoding never happens in the audio callback). */
    bool loadSampleIntoTrack (int track, const juce::File& file,
                              juce::String& errorMessage);

    /** Currently loaded sample of a track (message thread, for the UI). */
    Korv::Drums::SampleDataPtr getTrackSample (int track) const
    {
        return drumEngine.getSample (track);
    }

    /** Remembered sample file paths, for state serialization. */
    const juce::String& getSamplePath (int track) const
    {
        return samplePaths[(size_t) track];
    }

    /** Current buffer size in samples (for the status bar). */
    int getBlockSize() const { return blockSize.load(); }

private:
    Korv::SynthEngine engine;
    Korv::PresetManager presetManager;
    Korv::Drums::DrumEngine drumEngine;

    std::atomic<float>& masterGain; // bound to the APVTS raw value in the ctor
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<int> blockSize { 512 };
    std::atomic<double> sampleRateHz { 44100.0 }; // set in prepareToPlay
    std::array<juce::String, Korv::Drums::numTracks> samplePaths;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Korv8AudioProcessor)
};
