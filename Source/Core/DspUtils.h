#pragma once

#include <JuceHeader.h>

namespace Korv::Dsp
{

/** Soft-knee safety clipper, perfectly transparent below the knee.
    Applied on the master bus in the processor (after all engines sum). */
inline float softClip (float x) noexcept
{
    constexpr float knee = 0.8f;
    const float a = std::abs (x);
    if (a <= knee)
        return x;
    const float compressed = knee + (1.0f - knee) * std::tanh ((a - knee) / (1.0f - knee));
    return x < 0.0f ? -compressed : compressed;
}

} // namespace Korv::Dsp
