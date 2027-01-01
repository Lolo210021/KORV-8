#pragma once

#include <JuceHeader.h>

namespace Korv
{

/**
    Groovebox — transport and pattern state for the step sequencer UI.

    This class generates NO sound and touches no DSP: it only keeps
    timing/state data so the interface can offer a working Play/Stop,
    an animated playhead and an editable step grid. Audio triggering of
    steps is the sequencer engine's job (future phase) and will consume
    this same state.

    Threading:
      - The audio thread calls advance() and reads the atomic fields.
      - The message thread (UI) toggles steps/locks and changes pattern
        or length. Pattern data is only ever accessed from the message
        thread; scalar fields shared with the audio thread are atomic.
*/
class Groovebox
{
public:
    static constexpr int numPatterns = 8;
    static constexpr int numTracks   = 8;
    static constexpr int maxSteps    = 64;

    // ---- Transport (audio-thread safe) --------------------------------------
    void start()
    {
        stepAccumulator = 0.0;
        currentStep.store (0);
        playing.store (true);
    }

    void stop()
    {
        playing.store (false);
        currentStep.store (0);
        stepAccumulator = 0.0;
    }

    bool isPlaying() const noexcept { return playing.load(); }
    int getCurrentStep() const noexcept { return currentStep.load(); }

    /** Advances the visual step clock. Called from processBlock; generates
        no audio. Follows the host BPM when the host provides one,
        otherwise the internal BPM. Steps are 16th notes. */
    void advance (int numSamples, double sampleRate, double hostBpm) noexcept
    {
        if (! playing.load() || sampleRate <= 0.0)
            return;

        const double bpm = hostBpm > 0.0 ? hostBpm : internalBpm.load();
        const double stepSamples = 60.0 / juce::jmax (20.0, bpm) * 0.25 * sampleRate;

        stepAccumulator += (double) numSamples;
        while (stepAccumulator >= stepSamples)
        {
            stepAccumulator -= stepSamples;
            currentStep = (currentStep.load() + 1) % juce::jmax (1, length.load());
        }
    }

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

    // ---- Pattern data (message thread only) -----------------------------------
    bool isStepActive (int pat, int track, int step) const noexcept
    {
        return isInside (pat, track, step) && steps[pat][track][step];
    }

    void toggleStep (int pat, int track, int step) noexcept
    {
        if (isInside (pat, track, step))
            steps[pat][track][step] = ! steps[pat][track][step];
    }

    bool hasLock (int pat, int track, int step) const noexcept
    {
        return isInside (pat, track, step) && locks[pat][track][step];
    }

    void toggleLock (int pat, int track, int step) noexcept
    {
        if (isInside (pat, track, step))
            locks[pat][track][step] = ! locks[pat][track][step];
    }

    void clearPattern (int pat) noexcept
    {
        if (pat < 0 || pat >= numPatterns)
            return;
        for (int t = 0; t < numTracks; ++t)
            for (int s = 0; s < maxSteps; ++s)
            {
                steps[pat][t][s] = false;
                locks[pat][t][s] = false;
            }
    }

private:
    static bool isInside (int pat, int track, int step) noexcept
    {
        return pat >= 0 && pat < numPatterns && track >= 0 && track < numTracks
               && step >= 0 && step < maxSteps;
    }

    std::atomic<bool> playing { false };
    std::atomic<int> currentStep { 0 };
    std::atomic<int> pattern { 0 };
    std::atomic<int> length { 16 };
    std::atomic<double> internalBpm { 120.0 };

    double stepAccumulator = 0.0; // audio thread only

    bool steps[numPatterns][numTracks][maxSteps] = {};
    bool locks[numPatterns][numTracks][maxSteps] = {};
};

} // namespace Korv
