#pragma once

#include <JuceHeader.h>
#include "DrumParams.h"
#include "SampleData.h"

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
    enum Kind { Kick = 0, Clap, HatClosed, Bass, Pad, Lead };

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
        const std::atomic<float>* attack = nullptr;
        const std::atomic<float>* detune = nullptr;
        // Sampler controls (sample playback mode).
        const std::atomic<float>* sampPitch = nullptr;
        const std::atomic<float>* sampLoop = nullptr;
        const std::atomic<float>* sampReverse = nullptr;
    };

    DrumVoice() = default;

    void configure (Kind newKind, const Params& newParams);
    void prepare (double sampleRate);
    void trigger (float newVelocity, juce::uint32 order);

    bool isActive() const noexcept { return active; }
    void stop() noexcept { active = false; }
    juce::uint32 getOrder() const noexcept { return order; }

    /** Per-voice decay override in seconds (P-Locks); -1 = use the
        track's decay parameter. */
    void setDecayOverride (float seconds) noexcept { decayOverrideSeconds = seconds; }

    /** Attaches (or detaches with nullptr) sample playback to this voice.
        Called on the audio thread at trigger time. The engine keeps all
        loaded samples alive, so the raw pointer is safe to use. */
    void setSample (const SampleData* s) noexcept
    {
        sample = s;
        samplePos = -1.0; // -1 = initialize position on next rendered sample
    }

    /** Adds the voice output (panned, gained) into outL/outR. */
    void render (float* outL, float* outR, int numSamples, float trackGain);

    /** Returns and resets the peak measured since the last call. */
    float takePeak() noexcept { const float p = peak; peak = 0.0f; return p; }

private:
    float renderSample() noexcept;
    float renderSamplePlay() noexcept;
    void updateCache() noexcept;
    float readParam (const std::atomic<float>* p, float fallback) const noexcept
    {
        return p != nullptr ? p->load() : fallback;
    }

    Kind kind = Kick;
    Params params;

    // Sample playback (sampler mode): null = procedural synthesis.
    // Raw pointer: the engine keeps every loaded sample alive, so this
    // is safe on the audio thread without locking.
    const SampleData* sample = nullptr;
    double samplePos = -1.0;
    float decayOverrideSeconds = -1.0f;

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
    float cacheDetuneCents = 0.0f;
    float cacheSampStep = 1.0f;
    int cacheSampLoop = 0, cacheSampReverse = 0;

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
    void pushTrigger (int track, float velocity, float decaySeconds = -1.0f);

    /** Attaches a loaded sample to a track (message thread only).
        The track still needs its Source parameter set to "Sample".
        All loaded samples are kept alive for the engine's lifetime,
        which makes the audio-thread raw pointer access lock-free. */
    void setSample (int track, SampleDataPtr s)
    {
        if (track < 0 || track >= numTracks)
            return;
        sampleKeepAlive.push_back (s); // never freed while the engine lives
        currentSamples[(size_t) track] = s;
        tracks[(size_t) track].samplePtr.store (s != nullptr ? s.get() : nullptr);
    }

    /** Message-thread access for the UI (sample name etc.). */
    SampleDataPtr getSample (int track) const
    {
        return (track >= 0 && track < numTracks) ? currentSamples[(size_t) track] : nullptr;
    }

    float getTrackPeak (int track) const noexcept
    {
        return (track >= 0 && track < numTracks) ? trackPeaks[(size_t) track].load() : 0.0f;
    }

    static constexpr int drumChannel = 10;
    static constexpr int voicesPerTrack = 4;

private:
    struct TriggerEvent { int track; float velocity; float decaySeconds = -1.0f; };

    void renderRange (juce::AudioBuffer<float>& buffer, int start, int count, bool anySolo);
    void triggerTrackInternal (int track, float velocity, float decaySeconds = -1.0f);
    float trackGain (int track, bool anySolo) const noexcept;

    juce::AudioProcessorValueTreeState& parameters;

    struct Track
    {
        DrumVoice::Kind kind;
        std::array<DrumVoice, voicesPerTrack> voices;
        DrumVoice::Params params;
        const std::atomic<float>* volume = nullptr;
        const std::atomic<float>* pan = nullptr;
        const std::atomic<float>* mute = nullptr;
        const std::atomic<float>* solo = nullptr;
        const std::atomic<float>* source = nullptr; // 0 = synth, 1 = sample
        std::atomic<const SampleData*> samplePtr { nullptr };
    };
    std::array<Track, numTracks> tracks;

    // Message-thread only: keeps every loaded sample alive and tracks
    // the current one per track for the UI.
    std::vector<SampleDataPtr> sampleKeepAlive;
    std::array<SampleDataPtr, numTracks> currentSamples;

    std::array<std::atomic<float>, numTracks> trackPeaks;
    juce::uint32 triggerCounter = 0;
    double sampleRate = 44100.0;

    // SPSC trigger queue (UI thread -> audio thread), preallocated.
    std::array<TriggerEvent, 64> triggerEvents;
    juce::AbstractFifo triggerFifo { 64 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumEngine)
};

} // namespace Korv::Drums
