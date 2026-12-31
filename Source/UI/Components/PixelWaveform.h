#pragma once

#include <JuceHeader.h>
#include "../Theme.h"

namespace Korv::UI
{

/**
    PixelWaveform — monochrome oscilloscope-style display that renders a
    waveform as a grid of square pixels. Used on the SYNTH page to show the
    currently selected oscillator waveform (real feedback tied to the
    waveform parameter). Can also display sample waveforms later.
*/
class PixelWaveform final : public juce::Component
{
public:
    enum WaveformType { saw = 0, square, triangle, sine };

    PixelWaveform()
    {
        setInterceptsMouseClicks (false, false);
    }

    void setWaveformType (int type) { waveformType = type; repaint(); }

    /** Provides a custom sampler: phase 0..1 -> amplitude -1..1. */
    void setSampler (std::function<float (float)> sampler)
    {
        customSampler = std::move (sampler);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().reduced (2);
        g.setColour (Theme::background);
        g.fillRect (bounds);
        g.setColour (Theme::border);
        g.drawRect (bounds, 1);

        // Centre line (dotted pixels).
        g.setColour (Theme::panelAlt);
        for (int x = bounds.getX(); x < bounds.getRight(); x += 6)
            g.fillRect (x, bounds.getCentreY(), 3, 1);

        constexpr int px = 3;
        const int cols = bounds.getWidth() / px;
        const float midY = (float) bounds.getCentreY();
        const float amp = (float) bounds.getHeight() * 0.42f;

        g.setColour (Theme::active);
        for (int c = 0; c < cols; ++c)
        {
            const float phase = (float) c / (float) juce::jmax (1, cols - 1);
            const float v = sample (phase);
            const int y = (int) std::lround (midY - v * amp);
            g.fillRect (bounds.getX() + c * px, y - px / 2, px, px);
        }
    }

private:
    float sample (float phase) const
    {
        if (customSampler != nullptr)
            return customSampler (phase);

        switch (waveformType)
        {
            case saw:      return 2.0f * phase - 1.0f;
            case square:   return phase < 0.5f ? 1.0f : -1.0f;
            case triangle: return 1.0f - 4.0f * std::abs (phase - 0.5f);
            case sine:     return std::sin (juce::MathConstants<float>::twoPi * phase);
            default:       return 0.0f;
        }
    }

    int waveformType = saw;
    std::function<float (float)> customSampler;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelWaveform)
};

} // namespace Korv::UI
