#pragma once

#include <JuceHeader.h>

namespace Korv::Drums
{

/**
    Immutable sample data, shared between the message thread (WAV loading)
    and the audio thread (playback). Loading happens on the message thread
    only: the audio callback never touches the filesystem.

    Frames are stored deinterleaved (one AudioBuffer, N channels).
    Playback resamples from the file's sample rate to the engine rate with
    linear interpolation, so any common sample rate works.
*/
struct SampleData
{
    juce::AudioBuffer<float> buffer;
    double sampleRate = 44100.0;
    int numFrames = 0;
    juce::String name;
};

using SampleDataPtr = std::shared_ptr<const SampleData>;

/** Decodes a WAV file into SampleData (message thread only).
    Returns nullptr on failure and fills errorMessage. */
inline SampleDataPtr loadSampleFromFile (const juce::File& file, juce::String& errorMessage)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    const auto reader = manager.createReaderFor (file);
    if (reader == nullptr)
    {
        errorMessage = "Unsupported or unreadable audio file: " + file.getFileName();
        return nullptr;
    }

    auto data = std::make_shared<SampleData>();
    data->sampleRate = reader->sampleRate;
    data->numFrames = (int) reader->lengthInSamples;
    data->name = file.getFileNameWithoutExtension();

    // Sampler voices are mono-stereo: clamp to at most 2 channels.
    const int numCh = juce::jmin (2, (int) reader->numChannels);
    data->buffer.setSize (numCh, data->numFrames);

    std::array<float*, 2> channels { data->buffer.getWritePointer (0),
                                     numCh > 1 ? data->buffer.getWritePointer (1) : nullptr };
    if (! reader->read (channels.data(), numCh, data->numFrames, 0))
    {
        errorMessage = "Could not decode audio file: " + file.getFileName();
        return nullptr;
    }

    return data;
}

} // namespace Korv::Drums
