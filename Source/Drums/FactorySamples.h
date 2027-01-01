#pragma once

#include <JuceHeader.h>
#include "SampleData.h"
#include "DrumParams.h"

namespace Korv::Drums
{

/**
    Factory samples synthesized IN MEMORY at startup — one per drum
    track. They are 100% created for KORV-8 (no third-party rights, no
    copyrighted material, no audio files needed), so the SAMPLE source
    works out of the box in the standalone app and as a plugin.

    Users can still import their own freely-licensed WAVs via LOAD,
    which replaces the factory sample of a track.
*/
inline std::array<SampleDataPtr, numTracks> createFactorySamples (double sampleRate)
{
    std::array<SampleDataPtr, numTracks> result;
    juce::Random random (12345);
    const double twoPi = juce::MathConstants<double>::twoPi;

    auto makeSample = [&] (const juce::String& name, double seconds,
                           const std::function<float (double)>& gen)
    {
        auto data = std::make_shared<SampleData>();
        data->name = name;
        data->sampleRate = sampleRate;
        data->numFrames = (int) (seconds * sampleRate);
        data->buffer.setSize (1, data->numFrames);
        auto* d = data->buffer.getWritePointer (0);
        for (int i = 0; i < data->numFrames; ++i)
            d[i] = gen ((double) i / sampleRate);
        return SampleDataPtr (data);
    };

    // 0 KICK: pitch-envelope sine 150 -> 55 Hz, short decay.
    result[0] = makeSample ("Factory Kick", 0.35, [&] (double t)
    {
        const double f = 55.0 + 95.0 * std::exp (-t / 0.03);
        const double phase = f * t; // approximate integrated pitch envelope
        return (float) (0.9 * std::sin (twoPi * phase) * std::exp (-t / 0.16));
    });

    // 1 SNARE: 190 Hz tone + noise, short decay.
    result[1] = makeSample ("Factory Snare", 0.2, [&] (double t)
    {
        const float noise = random.nextFloat() * 2.0f - 1.0f;
        const float tone = (float) std::sin (twoPi * 190.0 * t) * 0.5f;
        return (tone + noise * 0.5f) * (float) std::exp (-t / 0.05) * 0.8f;
    });

    // 2 CLAP: three noise bursts + tail.
    result[2] = makeSample ("Factory Clap", 0.25, [&] (double t)
    {
        float s = 0.0f;
        for (const double burst : { 0.0, 0.012, 0.024 })
        {
            if (t >= burst)
            {
                const float noise = random.nextFloat() * 2.0f - 1.0f;
                s += noise * (float) std::exp (-(t - burst) / 0.008) * 0.5f;
            }
        }
        const float noise = random.nextFloat() * 2.0f - 1.0f;
        s += noise * (float) std::exp (-t / 0.12) * 0.25f;
        return s;
    });

    // 3 HAT-C / 4 HAT-O: high-passed noise (first difference).
    auto hat = [&] (const juce::String& name, double seconds, double decay)
    {
        float prev = 0.0f;
        return makeSample (name, seconds, [&, prev] (double t) mutable
        {
            const float n = random.nextFloat() * 2.0f - 1.0f;
            const float hp = n - prev;
            prev = n;
            return hp * (float) std::exp (-t / decay) * 0.5f;
        });
    };
    result[3] = hat ("Factory Hat-C", 0.08, 0.02);
    result[4] = hat ("Factory Hat-O", 0.4, 0.12);

    // 5 PERC-A: short FM blip.
    result[5] = makeSample ("Factory Perc-A", 0.3, [&] (double t)
    {
        const double mod = 3.0 * std::exp (-t / 0.05) * std::sin (twoPi * 550.0 * t);
        return (float) (std::sin (twoPi * 220.0 * t + mod) * std::exp (-t / 0.12) * 0.6);
    });

    // 6 PERC-B: inharmonic bell.
    result[6] = makeSample ("Factory Perc-B", 0.6, [&] (double t)
    {
        double s = 0.0;
        for (const double ratio : { 1.0, 2.76, 5.4 })
            s += std::sin (twoPi * 330.0 * ratio * t) / 3.0;
        return (float) (s * std::exp (-t / 0.25) * 0.5);
    });

    // 7 FLEX: tonal saw blip.
    result[7] = makeSample ("Factory Flex", 0.4, [&] (double t)
    {
        const double phase = 110.0 * t - std::floor (110.0 * t);
        return (float) ((2.0 * phase - 1.0) * std::exp (-t / 0.2) * 0.4);
    });

    return result;
}

} // namespace Korv::Drums
