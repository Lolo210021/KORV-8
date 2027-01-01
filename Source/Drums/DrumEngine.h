#pragma once

#include <JuceHeader.h>
#include "DrumParams.h"

namespace Korv::Drums
{

/**
    One procedural drum voice. All eight instruments are genuinely
    synthesized (no samples):
      Kick      — sine body with pitch envelope (punch), click transient,
                  amp decay, drive, tone low-pass
      Snare     — tonal oscillator with pitch drop + filtered noise,
                  separate envelopes, drive
      Clap      — multi-burst noise sequencer (bursts/spread) + tail,
                  band-pass tone, drive
      Hats      — 6-square metallic oscillator bank (808-style inharmonic
                  ratios) + noise, high-pass tone, decay (closed/open)
      Perc A    — FM percussion (carrier + modulator, fast index env)
      Perc B    — tuned metallic bank (inharmonic bell ratios) + tone osc
      Flex      — waveform-selectable tonal perc + noise

    Real-time contract: no allocation after construction, all preparation
    in prepare(), parameters read via atomics and cached per block.
*/
class DrumVoice
{
public:
    enum Kind { Kick = 0, Snare, Clap, HatClosed, HatOpen, PercA, PercB, Flex };

    /** Parameter binding: each track binds the refs its kind uses. */
    struct Params
    {
        const std::atomic<float>* volume = nullptr;
        const std::atomic<float>* pan = nullptr;
        const std::atomic<float>* pitch = nullptr;
        const std::atomic<float>* decay = nullptr;
        const std::atomic<float>* tone = nullptr;
        const std::atomic<float>* drive = nullptr;
        const std::atomic<float>* noise = nullptr;
        const std::atomic<float>* metallic = nullptr;
        const std::atomic<float>* click = nullptr;
        const std::atomic<float>* punch = nullptr;
        const std::atomic<float>* pitchDecay = nullptr;
        const std::atomic<float>* spread = nullptr;
        const std::atomic<float>* bursts = nullptr;
        const std::atomic<float>* fmAmount = nullptr;
        const std::atomic<float>* fmRatio = nullptr;
        const std::atomic<float>* waveform = nullptr;
    };

    DrumVoice() = default;

    void configure (Kind newKind, const Params& newParams);
    void prepare (double sampleRate);
    void trigger (float newVelocity, juce::uint32 order);

    bool isActive() const noexcept { return active; }
    void stop() noexcept { active = false; }
    juce::uint32 getOrder() const noexcept { return order; }

    /** Adds the voice output (panned, gained) into outL/outR. */
    void render (float* outL, float* outR, int numSamples, float trackGain);

    /** Returns and resets the peak measured since the last call. */
    float takePeak() noexcept { const float p = peak; peak = 0.0f; return p; }

private:
    float renderSample() noexcept;
    void updateCache() noexcept;
    float readParam (const std::atomic<float>* p, float fallback) const noexcept
    {
        return p != nullptr ? p->load() : fallback;
    }

    Kind kind = Kick;
    Params params;

    double sampleRate = 44100.0;
    double phase1 = 0.0, phase2 = 0.0;
    double metalPhases[6] = {};
    float env = 0.0f, pitchEnv = 0.0f, noiseEnv = 0.0f, clickEnv = 0.0f, fmEnv = 0.0f;
    bool attackDone = false;
    int burstIndex = 0;
    int burstSamplesRemaining = 0;
    bool done = false;
    bool active = false;
    float velocity = 0.0f;
    juce::uint32 order = 0;
    float peak = 0.0f;
    juce::Random random;

    juce::dsp::StateVariableTPTFilter<float> filter;

    // Per-block cached parameters and derived coefficients.
    float cachePitch = 100.0f, cacheDecayCoeff = 0.999f, cachePitchDecayCoeff = 0.999f;
    float cacheTone = 2000.0f, cacheDrive = 0.0f, cacheDriveGain = 1.0f, cacheDriveNorm = 1.0f;
    float cacheNoise = 0.0f, cacheMetallic = 0.5f, cacheClick = 0.0f, cachePunch = 1.0f;
    float cacheVolume = 0.8f, panL = 0.707f, panR = 0.707f;
    float cacheFmAmount = 0.0f, cacheFmRatio = 1.0f, cacheFmEnvCoeff = 0.999f;
    float cacheNoiseDecayCoeff = 0.999f, cacheBurstDecayCoeff = 0.999f;
    float cacheAttackRate = 0.01f, cacheClickDecayCoeff = 0.99f;
    int cacheBursts = 3, cacheSpreadSamples = 500, cacheWaveform = 0;

    static constexpr double twoPi = juce::MathConstants<double>::twoPi;
};

/**
    Eight-track drum engine. Triggered by MIDI channel 10 (default note
    mapping in DrumParams.h) and by UI audition triggers through a
    lock-free SPSC FIFO. Mixed into the master bus with per-track
    volume/pan/mute/solo and per-track peak metering.
*/
class DrumEngine
{
public:
    explicit DrumEngine (juce::AudioProcessorValueTreeState& parameters);

    void prepareToPlay (double sampleRate, int maxBlockSize);
    void reset();

    /** Adds drum output into buffer (which already contains the synth).
        Consumes MIDI channel 10 with sample accuracy. */
    void renderBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);

    /** UI audition trigger (message thread): queued lock-free. */
    void pushTrigger (int track, float velocity);

    float getTrackPeak (int track) const noexcept
    {
        return (track >= 0 && track < numTracks) ? trackPeaks[(size_t) track].load() : 0.0f;
    }

    static constexpr int drumChannel = 10;
    static constexpr int voicesPerTrack = 4;

private:
    struct TriggerEvent { int track; float velocity; };

    void renderRange (juce::AudioBuffer<float>& buffer, int start, int count, bool anySolo);
    void triggerTrackInternal (int track, float velocity);
    float trackGain (int track, bool anySolo) const noexcept;

    juce::AudioProcessorValueTreeState& parameters;

    struct Track
    {
        DrumVoice::Kind kind;
        std::array<DrumVoice, voicesPerTrack> voices;
        const std::atomic<float>* volume = nullptr;
        const std::atomic<float>* pan = nullptr;
        const std::atomic<float>* mute = nullptr;
        const std::atomic<float>* solo = nullptr;
    };
    std::array<Track, numTracks> tracks;

    std::array<std::atomic<float>, numTracks> trackPeaks;
    juce::uint32 triggerCounter = 0;
    double sampleRate = 44100.0;

    // SPSC trigger queue (UI thread -> audio thread), preallocated.
    std::array<TriggerEvent, 64> triggerEvents;
    juce::AbstractFifo triggerFifo { 64 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumEngine)
};

} // namespace Korv::Drums
