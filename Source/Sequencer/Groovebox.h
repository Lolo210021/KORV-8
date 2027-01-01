#pragma once

#include <JuceHeader.h>

namespace Korv
{

/**
    Groovebox — transport, pattern and step-trigger state for the step
    sequencer.

    The audio thread calls advance() once per block; when the clock lands
    on a step, active steps queue their triggers (drum track mask + synth
    note) which the processor consumes right before rendering. Triggers
    are block-quantized in this version (constant offset, no jitter);
    sample-accurate scheduling is a later phase.

    Lanes: 0..7 = drum tracks, lane 8 = synth sequencer (per-step note).

    Threading: step/note data is atomic (UI writes on the message thread,
    the audio thread reads it on step boundaries). Scalar transport fields
    are atomic as well. No allocation anywhere.
*/
class Groovebox
{
public:
    static constexpr int numPatterns = 8;
    static constexpr int numTracks   = 8;    // drum tracks
    static constexpr int synthLane   = 8;    // synth sequencer lane
    static constexpr int numLanes    = 9;
    static constexpr int maxSteps    = 64;

    Groovebox()
    {
        for (int p = 0; p < numPatterns; ++p)
            for (int s = 0; s < maxSteps; ++s)
            {
                synthNotes[p][s] = 60; // middle C default for new synth steps
                for (int l = 0; l < numLanes; ++l)
                    lockValues[p][l][s] = -1.0f;
            }
        for (auto& v : pendingDecayValues)
            v = -1.0f;
        loadFactoryDemoPattern();
    }

    // ---- Transport (audio-thread safe) --------------------------------------
    void start()
    {
        stepAccumulator = 0.0;
        currentStep.store (0);
        needsInitialTrigger = true;
        playing.store (true);
    }

    void stop()
    {
        playing.store (false);
        currentStep.store (0);
        stepAccumulator = 0.0;
        needsInitialTrigger = false;
        pendingDrumMask.store (0);
        pendingSynthNote.store (-1);
        for (auto& v : pendingDecayValues)
            v = -1.0f;
    }

    bool isPlaying() const noexcept { return playing.load(); }
    int getCurrentStep() const noexcept { return currentStep.load(); }

    /** Advances the clock and queues triggers for every step crossed.
        Called from processBlock; generates no audio by itself. */
    void advance (int numSamples, double sampleRate, double hostBpm) noexcept
    {
        if (! playing.load() || sampleRate <= 0.0)
            return;

        const double bpm = hostBpm > 0.0 ? hostBpm : internalBpm.load();
        const double stepSamples = 60.0 / juce::jmax (20.0, bpm) * 0.25 * sampleRate;

        if (needsInitialTrigger)
        {
            needsInitialTrigger = false;
            fireStep (currentStep.load());
        }

        stepAccumulator += (double) numSamples;
        while (stepAccumulator >= stepSamples)
        {
            stepAccumulator -= stepSamples;
            const int next = (currentStep.load() + 1) % juce::jmax (1, length.load());
            currentStep = next;
            fireStep (next);
        }
    }

    /** Drains the queued drum triggers (bitmask of track indices). */
    juce::uint32 consumeDrumMask() noexcept { return pendingDrumMask.exchange (0); }

    /** Drains the queued synth note (-1 when none). */
    int consumeSynthNote() noexcept { return pendingSynthNote.exchange (-1); }

    // ---- Pattern / length selection (message thread) -------------------------
    int getPattern() const noexcept { return pattern.load(); }
    void setPattern (int p) noexcept { pattern.store (juce::jlimit (0, numPatterns - 1, p)); }

    int getLength() const noexcept { return length.load(); }
    void setLength (int newLength) noexcept
    {
        length.store (newLength == 32 ? 32 : (newLength == 64 ? 64 : 16));
        currentStep = currentStep.load() % getLength();
    }

    double getInternalBpm() const noexcept { return internalBpm.load(); }
    void setInternalBpm (double bpm) noexcept { internalBpm.store (juce::jlimit (20.0, 300.0, bpm)); }

    // ---- Pattern data -----------------------------------------------------------
    bool isStepActive (int pat, int lane, int step) const noexcept
    {
        return isInside (pat, lane, step) && steps[pat][lane][step].load();
    }

    void toggleStep (int pat, int lane, int step) noexcept
    {
        if (isInside (pat, lane, step))
        {
            auto& s = steps[pat][lane][step];
            s = ! s.load();
        }
    }

    bool hasLock (int pat, int lane, int step) const noexcept
    {
        return isInside (pat, lane, step) && locks[pat][lane][step];
    }

    void toggleLock (int pat, int lane, int step) noexcept
    {
        if (isInside (pat, lane, step))
        {
            locks[pat][lane][step] = ! locks[pat][lane][step];
            if (! locks[pat][lane][step])
                lockValues[pat][lane][step] = -1.0f;
        }
    }

    /** Sets a parameter-lock on a step with its override value (in
        seconds for the decay parameter; -1 clears the lock). */
    void setLock (int pat, int lane, int step, bool on, float valueSeconds) noexcept
    {
        if (! isInside (pat, lane, step))
            return;
        locks[pat][lane][step] = on;
        lockValues[pat][lane][step] = on ? valueSeconds : -1.0f;
    }

    float getLockValue (int pat, int lane, int step) const noexcept
    {
        return isInside (pat, lane, step) ? lockValues[pat][lane][step].load() : -1.0f;
    }

    /** Drains the queued decay override of a drum track (-1 = none). */
    float consumeDecay (int track) noexcept
    {
        return (track >= 0 && track < numTracks) ? pendingDecayValues[track].exchange (-1.0f) : -1.0f;
    }

    int getSynthNote (int pat, int step) const noexcept
    {
        return isInside (pat, synthLane, step) ? synthNotes[pat][step].load() : 60;
    }

    void setSynthNote (int pat, int step, int note) noexcept
    {
        if (isInside (pat, synthLane, step))
            synthNotes[pat][step] = juce::jlimit (0, 127, note);
    }

    void changeSynthNote (int pat, int step, int delta) noexcept
    {
        setSynthNote (pat, step, getSynthNote (pat, step) + delta);
    }

    void clearPattern (int pat) noexcept
    {
        if (pat < 0 || pat >= numPatterns)
            return;
        for (int l = 0; l < numLanes; ++l)
            for (int s = 0; s < maxSteps; ++s)
            {
                steps[pat][l][s] = false;
                locks[pat][l][s] = false;
                lockValues[pat][l][s] = -1.0f;
            }
    }

private:
    static bool isInside (int pat, int lane, int step) noexcept
    {
        return pat >= 0 && pat < numPatterns && lane >= 0 && lane < numLanes
               && step >= 0 && step < maxSteps;
    }

    /** Queues the triggers of one step of the current pattern. */
    void fireStep (int step) noexcept
    {
        const int pat = pattern.load();
        juce::uint32 mask = 0;
        for (int t = 0; t < numTracks; ++t)
            if (steps[pat][t][step].load())
                mask |= (1u << t);
        if (mask != 0)
            pendingDrumMask.fetch_or (mask);

        if (steps[pat][synthLane][step].load())
            pendingSynthNote = synthNotes[pat][step].load();

        // Audible P-Locks: locked drum steps queue their decay override.
        for (int t = 0; t < numTracks; ++t)
            if (locks[pat][t][step] && (mask & (1u << t)) != 0)
                pendingDecayValues[t] = lockValues[pat][t][step].load();
    }

    /** Factory demo pattern (pattern 1): a classic techno groove —
        four-on-the-floor kick, clap on 2 & 4, offbeat closed hats,
        offbeat rolling BASS 2, a pad swell and a rolling A1 bassline
        on the synth lane. */
    void loadFactoryDemoPattern() noexcept
    {
        const int pat = 0;
        auto on = [&] (int lane, std::initializer_list<int> stepList)
        {
            for (const int s : stepList)
                steps[pat][lane][s] = true;
        };

        on (0, { 0, 4, 8, 12 });          // KICK: four on the floor
        on (1, { 3, 11 });                // BASS: syncopated answers
        on (2, { 4, 12 });                // CLAP: beats 2 & 4
        on (3, { 1, 3, 5, 7, 9, 11, 13, 15 }); // HAT-C: offbeat 16ths
        on (4, { 0 });                    // PAD: one swell per bar
        on (5, { 7, 15 });                // LEAD: sparse stabs
        on (7, { 2, 6, 10, 14 });         // BASS 2: offbeat rolling bass

        // Synth bassline (lane 8), A1 = MIDI 33.
        const std::pair<int, int> bassline[] = {
            { 0, 33 }, { 3, 33 }, { 6, 36 }, { 8, 33 },
            { 11, 39 }, { 14, 36 }, { 15, 33 }
        };
        for (const auto& [step, note] : bassline)
        {
            steps[pat][synthLane][step] = true;
            synthNotes[pat][step] = note;
        }
    }

    std::atomic<bool> playing { false };
    std::atomic<int> currentStep { 0 };
    std::atomic<int> pattern { 0 };
    std::atomic<int> length { 16 };
    std::atomic<double> internalBpm { 120.0 };

    std::atomic<juce::uint32> pendingDrumMask { 0 };
    std::atomic<int> pendingSynthNote { -1 };
    std::atomic<float> pendingDecayValues[numTracks]; // -1 = no override

    bool needsInitialTrigger = false; // audio thread only
    double stepAccumulator = 0.0;     // audio thread only

    std::atomic<bool> steps[numPatterns][numLanes][maxSteps] {};
    bool locks[numPatterns][numLanes][maxSteps] = {}; // message thread only
    std::atomic<float> lockValues[numPatterns][numLanes][maxSteps] {}; // seconds, -1 = none
    std::atomic<int> synthNotes[numPatterns][maxSteps] {};
};

} // namespace Korv
