#pragma once

#include <JuceHeader.h>

namespace Korv
{

/**
    Polyphonic synthesis engine.

    Phase 1 scope: one analog-style oscillator per voice (PolyBLEP
    saw/square, band-limited triangle, sine), one ADSR, one resonant
    low-pass filter.
    Phase 2 (part 1) adds: LP12/LP24/HP/BP filter modes with drive,
    sub oscillator, white/pink noise, portamento (glide).
    v0.5.0 adds: oscillator level, a 2-operator FM engine (ratio, index,
    feedback, exponential index envelope) and a bipolar filter envelope
    (±4 octaves). Phase 2 (part 2) will add unison, mono/legato and
    key tracking; Phase 3 will add wavetable and the modulation matrix
    without changing this interface.

    Real-time contract (spec section 15):
      - all voices are allocated at construction time;
      - prepareToPlay() performs all DSP preparation;
      - renderBlock() performs no heap allocation, no locking, no
        filesystem or GUI access;
      - parameters are read through std::atomic<float> (APVTS raw values)
        and smoothed inside the voices.
*/
class SynthEngine
{
public:
    explicit SynthEngine (juce::AudioProcessorValueTreeState& parametersToUse);
    ~SynthEngine(); // defined in the .cpp, where Voice is a complete type

    void prepareToPlay (double newSampleRate, int maxBlockSize);
    void reset();

    /** Renders into `buffer` (which must already be cleared), consuming
        MIDI events with sample accuracy. */
    void renderBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);

    int getActiveVoiceCount() const;

    /** Starts a note directly (audio thread), used by the step sequencer
        and by MIDI note-on handling. gateSamples < 0 = MIDI-style held
        note; otherwise the voice releases itself after that many samples
        (block-quantized gate for sequenced notes). */
    void triggerNote (int midiNote, float velocity, int gateSamples = -1);

    static constexpr int maxVoices = 16;

private:
    class Voice;

    void handleMessage (const juce::MidiMessage& message);
    void renderRange (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    Voice* findFreeVoice();
    Voice* findVoiceToSteal();
    Voice* findVoicePlaying (int midiNote);
    void releaseSustainedVoices();

    juce::AudioProcessorValueTreeState& parameters;
    std::array<std::unique_ptr<Voice>, maxVoices> voices;

    double sampleRate = 44100.0;
    juce::uint32 noteCounter = 0;        // monotonically increasing, for voice ageing
    float pitchBendSemitones = 0.0f;     // -2..+2 semitones
    float pitchFactor = 1.0f;
    float lastNoteFrequency = 0.0f;      // portamento source pitch (0 = none)
    bool sustainPedalDown = false;
    float modWheelValue = 0.0f;          // stored for the Phase 3 modulation matrix

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthEngine)
};

} // namespace Korv
