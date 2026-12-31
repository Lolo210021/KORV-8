/**
    KORV-8 automated tests — Phase 1 (core foundation).

    Run after building:
        ./build/KORV-8-Tests_artefacts/Release/KORV-8\ Tests

    Exit code 0 = all tests passed. See docs/TESTING.md.
*/

#include <JuceHeader.h>
#include "Plugin/PluginProcessor.h"
#include "Core/Parameters.h"

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& message)
    {
        if (condition)
            std::cout << "[PASS] " << message << "\n";
        else
        {
            std::cout << "[FAIL] " << message << "\n";
            ++failures;
        }
    }

    float getParam (Korv8AudioProcessor& proc, const juce::String& id)
    {
        return proc.parameters.getRawParameterValue (id)->load();
    }

    void setParamNormalized (Korv8AudioProcessor& proc, const juce::String& id, float normalized)
    {
        if (auto* p = proc.parameters.getParameter (id))
            p->setValueNotifyingHost (normalized);
    }

    float bufferPeak (const juce::AudioBuffer<float>& buffer)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                peak = juce::jmax (peak, std::abs (buffer.getSample (ch, i)));
        return peak;
    }

    bool bufferIsFinite (const juce::AudioBuffer<float>& buffer)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (buffer.getSample (ch, i)))
                    return false;
        return true;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::cout << "KORV-8 test suite — Phase 1\n\n";

    // ---- 1. Parameter layout ------------------------------------------------
    std::cout << "-- Parameter layout\n";
    {
        Korv8AudioProcessor proc;

        const juce::StringArray ids { Korv::ParamIDs::waveform, Korv::ParamIDs::cutoff,
                                      Korv::ParamIDs::resonance, Korv::ParamIDs::attack,
                                      Korv::ParamIDs::decay, Korv::ParamIDs::sustain,
                                      Korv::ParamIDs::release, Korv::ParamIDs::volume };
        for (auto& id : ids)
            check (proc.parameters.getParameter (id) != nullptr,
                   "parameter exists: " + id);

        check (getParam (proc, Korv::ParamIDs::cutoff) >= 30.0f
                   && getParam (proc, Korv::ParamIDs::cutoff) <= 18000.0f,
               "cutoff default is inside its range");
    }

    // ---- 2. State round-trip --------------------------------------------------
    std::cout << "\n-- State round-trip\n";
    {
        Korv8AudioProcessor a;
        setParamNormalized (a, Korv::ParamIDs::cutoff, 0.5f);
        setParamNormalized (a, Korv::ParamIDs::release, 0.9f);
        setParamNormalized (a, Korv::ParamIDs::waveform, 1.0f); // last choice = Sine

        juce::MemoryBlock blob;
        a.getStateInformation (blob);
        check (blob.getSize() > 0, "state serializes to a non-empty blob");

        Korv8AudioProcessor b;
        b.setStateInformation (blob.getData(), (int) blob.getSize());

        check (std::abs (getParam (a, Korv::ParamIDs::cutoff)
                       - getParam (b, Korv::ParamIDs::cutoff)) < 1.0e-2f,
               "cutoff survives state round-trip");
        check (std::abs (getParam (a, Korv::ParamIDs::release)
                       - getParam (b, Korv::ParamIDs::release)) < 1.0e-3f,
               "release survives state round-trip");
        check (std::abs (getParam (a, Korv::ParamIDs::waveform)
                       - getParam (b, Korv::ParamIDs::waveform)) < 1.0e-3f,
               "waveform survives state round-trip");
    }

    // ---- 3. Robustness against bad state data ---------------------------------
    std::cout << "\n-- State robustness\n";
    {
        Korv8AudioProcessor proc;

        const char garbage[] = "this is not a KORV-8 state";
        proc.setStateInformation (garbage, (int) sizeof (garbage));
        check (true, "garbage blob rejected without crashing");

        const char* wrongRoot = "<OTHER-PLUGIN version=\"1\"><PARAMETERS/></OTHER-PLUGIN>";
        proc.setStateInformation (wrongRoot, (int) std::strlen (wrongRoot));
        check (true, "foreign XML root rejected without crashing");

        // A state from a NEWER version must load best-effort, not crash.
        const char* futureState =
            "<KORV8-STATE version=\"999\"><PARAMETERS>"
            "<PARAM id=\"cutoff\" value=\"440\"/>"
            "<PARAM id=\"release\" value=\"1.5\"/>"
            "</PARAMETERS></KORV8-STATE>";
        proc.setStateInformation (futureState, (int) std::strlen (futureState));
        check (std::abs (getParam (proc, Korv::ParamIDs::cutoff) - 440.0f) < 1.0f,
               "newer-version state loads best-effort (cutoff restored)");
        check (std::abs (getParam (proc, Korv::ParamIDs::release) - 1.5f) < 1.0e-3f,
               "newer-version state loads best-effort (release restored)");
    }

    // ---- 4. Audio rendering -----------------------------------------------------
    std::cout << "\n-- Audio rendering (44.1 kHz)\n";
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
        midi.addEvent (juce::MidiMessage::noteOff (1, 60), 400);

        proc.processBlock (buffer, midi);

        check (bufferIsFinite (buffer), "output contains no NaN/Inf samples");
        const float peak = bufferPeak (buffer);
        check (peak > 0.001f, "note-on produces an audible signal (peak "
                              + juce::String (peak, 4) + ")");
        check (peak <= 1.0f, "output stays below full scale (soft clipper active)");
        check (proc.getActiveVoiceCount() == 1, "one voice active while note is held");

        // Release tail: default release is 0.4 s; render ~0.5 s of silence.
        juce::MidiBuffer empty;
        float tailPeak = 0.0f;
        for (int block = 0; block < 44; ++block)
        {
            buffer.clear();
            proc.processBlock (buffer, empty);
            tailPeak = juce::jmax (tailPeak, bufferPeak (buffer));
        }
        check (tailPeak < peak, "signal decays after note-off (release envelope works)");
        check (proc.getActiveVoiceCount() == 0, "voice is freed after release completes");
    }

    // ---- 5. Polyphony and voice stealing ----------------------------------------
    std::cout << "\n-- Polyphony\n";
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        for (int n = 0; n < 20; ++n) // more notes than voices
            midi.addEvent (juce::MidiMessage::noteOn (1, 36 + n, 0.8f), n * 16);

        proc.processBlock (buffer, midi);

        check (bufferIsFinite (buffer), "20 simultaneous notes: no NaN/Inf");
        check (proc.getActiveVoiceCount() <= Korv::SynthEngine::maxVoices,
               "voice count never exceeds the polyphony limit ("
               + juce::String (proc.getActiveVoiceCount()) + " active)");
        check (proc.getActiveVoiceCount() == Korv::SynthEngine::maxVoices,
               "all 16 voices allocated under heavy polyphony");
    }

    // ---- 6. Sample-rate robustness ------------------------------------------------
    std::cout << "\n-- Sample rates\n";
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (sr, 256);

        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 69, 0.8f), 0);

        proc.processBlock (buffer, midi);

        check (bufferIsFinite (buffer) && bufferPeak (buffer) > 0.001f,
               "renders cleanly at " + juce::String ((int) sr) + " Hz");
    }

    // ---- Summary --------------------------------------------------------------------
    std::cout << "\n";
    if (failures == 0)
        std::cout << "ALL TESTS PASSED\n";
    else
        std::cout << failures << " TEST(S) FAILED\n";

    return failures == 0 ? 0 : 1;
}
