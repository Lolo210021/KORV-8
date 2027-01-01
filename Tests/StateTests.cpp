/**
    KORV-8 automated tests — Phase 1 (core foundation).

    Run after building:
        ./build/KORV-8-Tests_artefacts/Release/KORV-8\ Tests

    Exit code 0 = all tests passed. See docs/TESTING.md.
*/

#include <JuceHeader.h>
#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"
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

    /** Sets a parameter to a denormalised value (e.g. cutoff = 800 Hz). */
    void setParamValue (Korv8AudioProcessor& proc, const juce::String& id, float value)
    {
        if (auto* p = proc.parameters.getParameter (id))
            p->setValueNotifyingHost (p->getNormalisableRange().convertTo0to1 (value));
    }

    struct RenderResult { float peak = 0.0f; int crossings = 0; bool finite = true;
                          double sumAbsDiff = 0.0; int diffCount = 0; };

    /** Renders a held note for numBlocks and counts positive-going zero
        crossings after skipSamples (for frequency analysis). Also accumulates
        the mean absolute sample-to-sample difference over the same window,
        a simple high-frequency energy (brightness) metric. */
    RenderResult renderNote (Korv8AudioProcessor& proc, int midiNote, int numBlocks, int skipSamples)
    {
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, midiNote, 0.9f), 0);

        RenderResult r;
        float prev = 0.0f;
        int sampleIndex = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            buf.clear();
            proc.processBlock (buf, midi);
            midi.clear();

            for (int i = 0; i < buf.getNumSamples(); ++i, ++sampleIndex)
            {
                const float s = buf.getSample (0, i);
                if (! std::isfinite (s))
                    r.finite = false;
                r.peak = juce::jmax (r.peak, std::abs (s));
                if (sampleIndex >= skipSamples)
                {
                    if (prev <= 0.0f && s > 0.0f)
                        ++r.crossings;
                    r.sumAbsDiff += std::abs (s - prev);
                    ++r.diffCount;
                }
                prev = s;
            }
        }
        return r;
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

    /** Saves a website-ready screenshot into docs/screenshots/. */
    void saveWebsiteShot (const juce::Image& image, const juce::String& name)
    {
        const auto dir = juce::File (__FILE__).getParentDirectory()
                              .getParentDirectory().getChildFile ("docs/screenshots");
        dir.createDirectory();
        auto copy = image; // writeImageToStream needs a non-const reference
        juce::FileOutputStream stream (dir.getChildFile (name + ".png"));
        juce::PNGImageFormat fmt;
        if (stream.openedOk())
            fmt.writeImageToStream (copy, stream);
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
                                      Korv::ParamIDs::release, Korv::ParamIDs::volume,
                                      Korv::ParamIDs::filterType, Korv::ParamIDs::filterDrive,
                                      Korv::ParamIDs::subLevel, Korv::ParamIDs::noiseLevel,
                                      Korv::ParamIDs::noiseColor, Korv::ParamIDs::glideTime,
                                      Korv::ParamIDs::masterGain, Korv::ParamIDs::oscLevel,
                                      Korv::ParamIDs::fmLevel, Korv::ParamIDs::fmRatio,
                                      Korv::ParamIDs::fmIndex, Korv::ParamIDs::fmFeedback,
                                      Korv::ParamIDs::fmEnvAmount, Korv::ParamIDs::fmEnvDecay,
                                      Korv::ParamIDs::filterEnvAmount, Korv::ParamIDs::filterEnvDecay };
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

        // A legacy version-1 state (before the Phase 2 parameters existed)
        // must load with the new parameters left at their defaults.
        Korv8AudioProcessor legacy;
        const char* v1State =
            "<KORV8-STATE version=\"1\"><PARAMETERS>"
            "<PARAM id=\"cutoff\" value=\"500\"/>"
            "</PARAMETERS></KORV8-STATE>";
        legacy.setStateInformation (v1State, (int) std::strlen (v1State));
        check (std::abs (getParam (legacy, Korv::ParamIDs::cutoff) - 500.0f) < 1.0f,
               "v1 state migrates to v2 (cutoff restored)");
        check (std::abs (getParam (legacy, Korv::ParamIDs::filterType)) < 1.0e-3f
                   && std::abs (getParam (legacy, Korv::ParamIDs::glideTime)) < 1.0e-3f,
               "v1 state migrates to v2 (new parameters keep defaults)");

        // A version-2 state (before masterGain existed) must load with
        // masterGain at its default.
        Korv8AudioProcessor legacy2;
        const char* v2State =
            "<KORV8-STATE version=\"2\"><PARAMETERS>"
            "<PARAM id=\"cutoff\" value=\"800\"/>"
            "<PARAM id=\"glideTime\" value=\"0.2\"/>"
            "</PARAMETERS></KORV8-STATE>";
        legacy2.setStateInformation (v2State, (int) std::strlen (v2State));
        check (std::abs (getParam (legacy2, Korv::ParamIDs::cutoff) - 800.0f) < 1.0f
                   && std::abs (getParam (legacy2, Korv::ParamIDs::glideTime) - 0.2f) < 1.0e-3f,
               "v2 state migrates to v3 (v2 parameters restored)");
        check (std::abs (getParam (legacy2, Korv::ParamIDs::masterGain) - 0.8f) < 1.0e-3f,
               "v2 state migrates to v3 (masterGain keeps default)");
        check (std::abs (getParam (legacy2, Korv::ParamIDs::fmLevel)) < 1.0e-3f
                   && std::abs (getParam (legacy2, Korv::ParamIDs::filterEnvAmount)) < 1.0e-3f
                   && std::abs (getParam (legacy2, Korv::ParamIDs::oscLevel) - 1.0f) < 1.0e-3f,
               "old states keep v5 defaults (FM off, filter env off, osc full)");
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

    // ---- 7. DSP: oscillator frequency accuracy ---------------------------------
    std::cout << "\n-- DSP: oscillator frequency accuracy\n";
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);

        // Sine wave, A4 = 440 Hz, default filter (12 kHz) passes it unchanged.
        setParamNormalized (proc, Korv::ParamIDs::waveform, 1.0f); // Sine (last choice)

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 69, 0.8f), 0);

        int crossings = 0;
        float previous = 0.0f;
        const int totalSamples = 44100 * 2; // 2 seconds
        int rendered = 0;

        while (rendered < totalSamples)
        {
            buffer.clear();
            proc.processBlock (buffer, midi);
            midi.clear();

            for (int i = 0; i < buffer.getNumSamples() && rendered < totalSamples; ++i, ++rendered)
            {
                const float s = buffer.getSample (0, i);
                // Count positive-going zero crossings after the attack transient.
                if (rendered > 4410 && previous <= 0.0f && s > 0.0f)
                    ++crossings;
                previous = s;
            }
        }

        const float measuredHz = (float) crossings / ((totalSamples - 4410) / 44100.0f);
        check (std::abs (measuredHz - 440.0f) < 8.0f,
               "sine oscillator frequency accurate: measured "
               + juce::String (measuredHz, 1) + " Hz for A4 (440 Hz)");
    }

    // ---- 8. DSP: filter stability at extreme settings -------------------------------
    std::cout << "\n-- DSP: filter stability\n";
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);

        setParamNormalized (proc, Korv::ParamIDs::resonance, 1.0f);   // max resonance
        setParamNormalized (proc, Korv::ParamIDs::cutoff, 0.2f);      // low cutoff
        setParamNormalized (proc, Korv::ParamIDs::filterDrive, 1.0f); // max drive
        setParamNormalized (proc, Korv::ParamIDs::filterType, 1.0f); // LP 24 dB

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 40, 1.0f), 0);

        bool finite = true;
        float peak = 0.0f;
        for (int block = 0; block < 100; ++block)
        {
            buffer.clear();
            proc.processBlock (buffer, midi);
            midi.clear();
            finite = finite && bufferIsFinite (buffer);
            peak = juce::jmax (peak, bufferPeak (buffer));
        }

        check (finite, "max resonance + drive + LP24: no NaN/Inf over 100 blocks");
        check (peak <= 1.0f, "max resonance + drive: output bounded (peak "
                              + juce::String (peak, 3) + ")");
    }

    // ---- 9. DSP: sub oscillator and noise sources --------------------------------------
    std::cout << "\n-- DSP: sub oscillator and noise\n";
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);

        setParamNormalized (proc, Korv::ParamIDs::subLevel, 1.0f);
        setParamNormalized (proc, Korv::ParamIDs::noiseLevel, 1.0f);
        setParamNormalized (proc, Korv::ParamIDs::noiseColor, 1.0f); // pink

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);

        proc.processBlock (buffer, midi);

        check (bufferIsFinite (buffer) && bufferPeak (buffer) > 0.001f,
               "sub oscillator + pink noise render audible, finite output");
    }

    // ---- 10. Master gain and output metering ----------------------------------------
    std::cout << "\n-- Master gain and metering\n";
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);

        // Master at maximum: signal present, meter reads a real peak.
        setParamNormalized (proc, Korv::ParamIDs::masterGain, 1.0f);
        proc.processBlock (buffer, midi);
        const float peakFull = bufferPeak (buffer);
        check (peakFull > 0.001f, "master gain 1.0: audible output");
        check (proc.getOutputPeak (0) > 0.001f && proc.getOutputPeak (1) > 0.001f,
               "output metering reports real peaks on both channels");

        // Master at zero: complete silence.
        setParamNormalized (proc, Korv::ParamIDs::masterGain, 0.0f);
        buffer.clear();
        proc.processBlock (buffer, midi);
        check (bufferPeak (buffer) < 1.0e-6f, "master gain 0.0: silent output");
        check (proc.getOutputPeak (0) < 1.0e-6f, "metering follows master gain");
    }

    // ---- 11. UI render smoke test (offscreen) ------------------------------------------
    std::cout << "\n-- UI render (offscreen)\n";
    {
        // Minimal PixelButton check: the reusable component renders offscreen.
        {
            juce::Component parent;
            parent.setBounds (0, 0, 200, 100);
            auto* b = new Korv::UI::PixelButton ("TEST");
            parent.addAndMakeVisible (b);
            b->setBounds (10, 10, 80, 30);

            juce::Image img2 (juce::Image::RGB, 200, 100, true);
            {
                juce::Graphics g2 (img2);
                parent.paintEntireComponent (g2, false);
            }

            int lit = 0;
            for (int y = 10; y < 40; ++y)
                for (int x = 10; x < 90; ++x)
                    if (img2.getPixelAt (x, y).getRed() > 60)
                        ++lit;
            check (lit > 50, "PixelButton component renders offscreen (lit pixels: "
                             + juce::String (lit) + ")");
        }

        Korv8AudioProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        check (editor != nullptr, "editor created");

        editor->setBounds (0, 0, 1400, 940);

        juce::Image img (juce::Image::RGB, 1400, 940, true);
        {
            juce::Graphics g (img);
            editor->paintEntireComponent (g, false);
        }

        // The nav bar strip (y 76..112) must contain painted button pixels
        // (borders #444, text #AAA, active white) above the #080808/#111111 background.
        int litPixels = 0;
        for (int y = 80; y < 108; ++y)
            for (int x = 0; x < 1400; x += 2)
                if (img.getPixelAt (x, y).getRed() > 60)
                    ++litPixels;
        check (litPixels > 100, "nav bar buttons render (lit pixels: "
                                 + juce::String (litPixels) + ")");

        // The oscillator panel must contain the waveform display and knobs.
        int oscLit = 0;
        for (int y = 130; y < 420; ++y)
            for (int x = 20; x < 500; x += 2)
                if (img.getPixelAt (x, y).getRed() > 60)
                    ++oscLit;
        check (oscLit > 500, "synth page controls render (lit pixels: "
                             + juce::String (oscLit) + ")");

        // Save a render for visual inspection.
        juce::File out ("/tmp/korv_editor_render.png");
        out.deleteFile();
        juce::FileOutputStream stream (out);
        juce::PNGImageFormat fmt;
        check (stream.openedOk() && fmt.writeImageToStream (img, stream),
               "editor render saved to /tmp/korv_editor_render.png");
        saveWebsiteShot (img, "korv-8-synth");

        // Switch to the PRESETS page via its nav button and render it too.
        std::function<juce::TextButton* (juce::Component*, const juce::String&)> findBtn =
            [&] (juce::Component* c, const juce::String& text) -> juce::TextButton*
        {
            for (int i = 0; i < c->getNumChildComponents(); ++i)
            {
                auto* child = c->getChildComponent (i);
                if (auto* tb = dynamic_cast<juce::TextButton*> (child))
                    if (tb->getButtonText() == text)
                        return tb;
                if (auto* found = findBtn (child, text))
                    return found;
            }
            return nullptr;
        };

        if (auto* presetsNav = findBtn (editor.get(), "PRESETS"))
        {
            presetsNav->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

            juce::Image img2 (juce::Image::RGB, 1400, 940, true);
            {
                juce::Graphics g2 (img2);
                editor->paintEntireComponent (g2, false);
            }

            int presetPageLit = 0;
            for (int y = 130; y < 690; ++y)
                for (int x = 0; x < 1400; x += 2)
                    if (img2.getPixelAt (x, y).getRed() > 60)
                        ++presetPageLit;
            check (presetPageLit > 2000, "PRESETS page renders (lit pixels: "
                                          + juce::String (presetPageLit) + ")");

            juce::File out2 ("/tmp/korv_presets_render.png");
            out2.deleteFile();
            juce::FileOutputStream stream2 (out2);
            check (stream2.openedOk() && fmt.writeImageToStream (img2, stream2),
                   "PRESETS page render saved to /tmp/korv_presets_render.png");
            saveWebsiteShot (img2, "korv-8-presets");
        }
        else
        {
            check (false, "PRESETS nav button found");
        }

        // Switch to the DRUMS page via its nav button and render it too.
        if (auto* drumsNav = findBtn (editor.get(), "SEQUENCER"))
        {
            drumsNav->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

            juce::Image img3 (juce::Image::RGB, 1400, 940, true);
            {
                juce::Graphics g3 (img3);
                editor->paintEntireComponent (g3, false);
            }

            int drumPageLit = 0;
            for (int y = 130; y < 690; ++y)
                for (int x = 0; x < 1400; x += 2)
                    if (img3.getPixelAt (x, y).getRed() > 60)
                        ++drumPageLit;
            check (drumPageLit > 2000, "DRUMS page renders (lit pixels: "
                                        + juce::String (drumPageLit) + ")");

            juce::File out3 ("/tmp/korv_drums_render.png");
            out3.deleteFile();
            juce::FileOutputStream stream3 (out3);
            check (stream3.openedOk() && fmt.writeImageToStream (img3, stream3),
                   "DRUMS page render saved to /tmp/korv_drums_render.png");
            saveWebsiteShot (img3, "korv-8-drums");
        }
        else
        {
            check (false, "DRUMS nav button found");
        }
    }

    // ---- 12. End-to-end UI interaction ---------------------------------------------------
    std::cout << "\n-- UI interaction (button -> parameter)\n";
    {
        Korv8AudioProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setBounds (0, 0, 1400, 940);

        // Recursively find a TextButton by its label in the component tree.
        std::function<juce::TextButton* (juce::Component*, const juce::String&)> findButton =
            [&] (juce::Component* c, const juce::String& text) -> juce::TextButton*
        {
            for (int i = 0; i < c->getNumChildComponents(); ++i)
            {
                auto* child = c->getChildComponent (i);
                if (auto* tb = dynamic_cast<juce::TextButton*> (child))
                    if (tb->getButtonText() == text)
                        return tb;
                if (auto* found = findButton (child, text))
                    return found;
            }
            return nullptr;
        };

        if (auto* sqr = findButton (editor.get(), "SQR"))
        {
            const float before = getParam (proc, Korv::ParamIDs::waveform);
            sqr->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
            const float after = getParam (proc, Korv::ParamIDs::waveform);
            check (std::abs (after - before) > 0.01f,
                   "clicking the SQR pixel button changes the waveform parameter ("
                   + juce::String (before, 2) + " -> " + juce::String (after, 2) + ")");
        }
        else
        {
            check (false, "SQR button found in the editor component tree");
        }

        if (auto* lp24 = findButton (editor.get(), "LP24"))
        {
            lp24->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
            // Choice parameters expose the raw option index as their value.
            check (std::abs (getParam (proc, Korv::ParamIDs::filterType) - 1.0f) < 0.01f,
                   "clicking LP24 selects filter type index 1 (raw value "
                   + juce::String (getParam (proc, Korv::ParamIDs::filterType), 2) + ")");
        }
        else
        {
            check (false, "LP24 button found in the editor component tree");
        }

        // Tempo -/+ buttons in the top bar change the internal BPM.
        if (auto* plus = findButton (editor.get(), "+"))
        {
            const double before = proc.groovebox.getInternalBpm();
            plus->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
            check (proc.groovebox.getInternalBpm() == before + 1.0,
                   "tempo + button raises internal BPM (" + juce::String (before, 1)
                   + " -> " + juce::String (proc.groovebox.getInternalBpm(), 1) + ")");
        }
        else
        {
            check (false, "tempo + button found in the editor component tree");
        }

        if (auto* minus = findButton (editor.get(), "-"))
        {
            const double before = proc.groovebox.getInternalBpm();
            minus->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
            check (proc.groovebox.getInternalBpm() == before - 1.0,
                   "tempo - button lowers internal BPM");
        }
        else
        {
            check (false, "tempo - button found in the editor component tree");
        }

        // SEQUENCER page + individual sound choice (SOUND > button).
        if (auto* seqNav = findButton (editor.get(), "SEQUENCER"))
        {
            seqNav->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);

            if (auto* soundBtn = findButton (editor.get(), "SOUND >"))
            {
                const auto nameBefore = proc.getPresetManager().getCurrentPresetName();
                const float pitchBefore = getParam (proc, Korv::Drums::parameterId (0, "pitch"));
                soundBtn->triggerClick();
                juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
                const float pitchAfter = getParam (proc, Korv::Drums::parameterId (0, "pitch"));
                check (proc.getPresetManager().getCurrentPresetName() != nameBefore
                           || std::abs (pitchAfter - pitchBefore) > 0.01f,
                       "SOUND > button loads the next individual track sound ("
                       + proc.getPresetManager().getCurrentPresetName() + ")");
            }
            else
            {
                check (false, "SOUND > button found on the SEQUENCER page");
            }
        }
        else
        {
            check (false, "SEQUENCER nav button found in the editor component tree");
        }
    }

    // ---- 13. Preset system -------------------------------------------------------------
    std::cout << "\n-- Preset system\n";
    {
        Korv8AudioProcessor proc;
        auto& pm = proc.getPresetManager();
        pm.refresh();

        const int factoryCount = Korv::PresetManager::getNumFactoryPresets();
        check (factoryCount >= 20, "factory library contains " + juce::String (factoryCount) + " presets");

        for (const auto& cat : Korv::PresetManager::getCategories())
        {
            // "Favorites" is a virtual category: empty until the user
            // favorites something (covered by a dedicated test below).
            if (cat == Korv::PresetManager::favoritesCategory)
                continue;
            check (pm.getNumEntriesInCategory (cat) > 0, "category has presets: " + cat);
        }

        // Every factory preset: loads, is distinct, renders audible finite audio.
        juce::StringArray signatures;
        proc.prepareToPlay (44100.0, 512);
        juce::AudioBuffer<float> buf (2, 512);

        for (int i = 0; i < factoryCount; ++i)
        {
            Korv::PresetEntry e;
            juce::String values;
            Korv::PresetManager::getFactoryPreset (i, e, values);
            signatures.add (values);

            if (! pm.loadPreset (e))
            {
                check (false, "factory preset loads: " + e.name);
                continue;
            }
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            // Silence any previous tail, then render ~1.5 s of a held note.
            juce::MidiBuffer reset;
            reset.addEvent (juce::MidiMessage::controllerEvent (1, 120, 0), 0);
            proc.processBlock (buf, reset);

            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0);
            float peak = 0.0f;
            bool finite = true;
            for (int block = 0; block < 130; ++block)
            {
                buf.clear();
                proc.processBlock (buf, midi);
                midi.clear();
                finite = finite && bufferIsFinite (buf);
                peak = juce::jmax (peak, bufferPeak (buf));
            }
            check (finite && peak > 0.0005f, "factory preset renders audible: " + e.name);
        }

        juce::StringArray uniqueSigs;
        for (const auto& s : signatures)
            if (! uniqueSigs.contains (s))
                uniqueSigs.add (s);
        check (uniqueSigs.size() == factoryCount,
               "all factory presets are distinct (" + juce::String (uniqueSigs.size())
               + "/" + juce::String (factoryCount) + ")");

        // v0.15.0: kits removed — each track offers individual one-shot sounds.
        bool anyKit = false;
        for (int i = 0; i < factoryCount; ++i)
        {
            Korv::PresetEntry e;
            juce::String values;
            Korv::PresetManager::getFactoryPreset (i, e, values);
            if (e.name.contains ("Kit"))
                anyKit = true;
        }
        check (! anyKit, "kit presets removed (individual track sounds instead)");

        for (int t = 0; t < Korv::Drums::numTracks; ++t)
        {
            const juce::String prefix = "drum."
                + juce::String (Korv::Drums::getTrackDef (t).key) + ".";
            bool found = false;
            for (int i = 0; i < factoryCount; ++i)
            {
                Korv::PresetEntry e;
                juce::String values;
                Korv::PresetManager::getFactoryPreset (i, e, values);
                if (e.category == "Drums" && values.contains (prefix))
                    found = true;
            }
            check (found, "individual one-shot available for track: "
                          + juce::String (Korv::Drums::getTrackDef (t).key));
        }

        // User preset round-trip: save -> list -> load restores -> delete.
        juce::String error;
        setParamNormalized (proc, Korv::ParamIDs::cutoff, 0.33f);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        const float savedCutoff = getParam (proc, Korv::ParamIDs::cutoff);

        check (pm.saveUserPreset ("ZZ Test Preset", "Bass", error), "user preset saves");
        pm.refresh();

        const Korv::PresetEntry* found = nullptr;
        for (const auto& e : pm.getEntries())
            if (e.name == "ZZ Test Preset")
                found = &e;
        check (found != nullptr && ! found->isFactory, "user preset appears in the list");

        setParamNormalized (proc, Korv::ParamIDs::cutoff, 0.9f);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (found != nullptr)
        {
            check (pm.loadPreset (*found), "user preset loads");
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            check (std::abs (getParam (proc, Korv::ParamIDs::cutoff) - savedCutoff) < 1.0f,
                   "user preset restores parameter values");
            check (pm.getCurrentPresetName() == "ZZ Test Preset", "current preset name updates");
        }

        // Navigation wraps within a category.
        int newIndex = -1;
        const int catCount = pm.getNumEntriesInCategory ("Bass");
        check (pm.selectRelative ("Bass", catCount - 1, +1, newIndex) && newIndex == 0,
               "NEXT wraps to the first preset of the category");
        check (pm.selectRelative ("Bass", 0, -1, newIndex) && newIndex == catCount - 1,
               "PREV wraps to the last preset of the category");

        // Deletion rules.
        if (found != nullptr)
            check (pm.deleteUserPreset (*found, error), "user preset deletes");
        pm.refresh();
        bool stillThere = false;
        for (const auto& e : pm.getEntries())
            if (e.name == "ZZ Test Preset")
                stillThere = true;
        check (! stillThere, "deleted preset is gone from the list");

        Korv::PresetEntry f;
        juce::String v;
        Korv::PresetManager::getFactoryPreset (0, f, v);
        check (! pm.deleteUserPreset (f, error), "factory presets are protected from deletion");

        // Preset name survives a state round-trip.
        pm.setCurrentPresetName ("State Test Preset");
        juce::MemoryBlock blob;
        proc.getStateInformation (blob);
        Korv8AudioProcessor proc2;
        proc2.setStateInformation (blob.getData(), (int) blob.getSize());
        check (proc2.getPresetManager().getCurrentPresetName() == "State Test Preset",
               "preset name survives state round-trip");
    }

    // ---- 14. FM engine and filter envelope DSP ------------------------------------------
    std::cout << "\n-- FM engine and filter envelope\n";
    {
        // 1. All sources muted -> silence.
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            setParamValue (proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::fmLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::subLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::noiseLevel, 0.0f);
            const auto r = renderNote (proc, 69, 20, 0);
            check (r.peak < 1.0e-6f, "all sources muted: silent output");
        }

        // 2. FM with index 0 is a pure sine carrier at the note frequency.
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            setParamValue (proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::fmLevel, 1.0f);
            setParamValue (proc, Korv::ParamIDs::fmIndex, 0.0f);
            // ~2 s render, analyse the last 1.5 s (skip 0.5 s attack).
            const auto r = renderNote (proc, 69, 172, 22050);
            const float hz = (float) r.crossings / 1.5f;
            check (r.finite && std::abs (hz - 440.0f) < 8.0f,
                   "FM index 0: pure sine carrier at " + juce::String (hz, 1) + " Hz (A4 = 440)");
        }

        // 3. FM sidebands: a high index with ratio 2 produces many more
        //    zero crossings than the pure carrier (real spectral enrichment).
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            setParamValue (proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::fmLevel, 1.0f);
            setParamValue (proc, Korv::ParamIDs::fmRatio, 2.0f);
            setParamValue (proc, Korv::ParamIDs::fmIndex, 8.0f);
            const auto rich = renderNote (proc, 69, 172, 22050);

            Korv8AudioProcessor proc2;
            proc2.prepareToPlay (44100.0, 512);
            setParamValue (proc2, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (proc2, Korv::ParamIDs::fmLevel, 1.0f);
            setParamValue (proc2, Korv::ParamIDs::fmIndex, 0.0f);
            const auto plain = renderNote (proc2, 69, 172, 22050);

            check (rich.finite && rich.crossings > plain.crossings * 1.3,
                   "FM index 8 ratio 2: sidebands enrich the spectrum (crossings "
                   + juce::String (plain.crossings) + " -> " + juce::String (rich.crossings) + ")");
        }

        // 4. Filter envelope: bright attack that darkens. Brightness is
        //    measured as mean absolute sample-to-sample difference (high
        //    frequency energy), early vs late in the note.
        {
            auto renderBrightness = [] (float envAmount)
            {
                auto makeProc = [envAmount]
                {
                    auto proc = std::make_unique<Korv8AudioProcessor>();
                    proc->prepareToPlay (44100.0, 512);
                    setParamValue (*proc, Korv::ParamIDs::waveform, 0.0f); // saw
                    setParamValue (*proc, Korv::ParamIDs::cutoff, 200.0f);
                    setParamValue (*proc, Korv::ParamIDs::filterEnvAmount, envAmount);
                    setParamValue (*proc, Korv::ParamIDs::filterEnvDecay, 0.05f);
                    return proc;
                };

                // Early window: first ~35 ms. Late window: 400-511 ms.
                auto early = renderNote (*makeProc(), 69, 3, 0);
                auto late = renderNote (*makeProc(), 69, 44, 17640);

                const float earlyBright = (float) (early.sumAbsDiff / juce::jmax (1, early.diffCount));
                const float lateBright  = (float) (late.sumAbsDiff / juce::jmax (1, late.diffCount));
                return earlyBright / juce::jmax (1.0e-6f, lateBright);
            };

            const float withEnv = renderBrightness (1.0f);
            const float withoutEnv = renderBrightness (0.0f);
            check (withEnv > 1.5f, "filter envelope opens then closes the filter (brightness ratio "
                                   + juce::String (withEnv, 2) + ")");
            check (withoutEnv < 1.3f, "no filter envelope: steady brightness (ratio "
                                      + juce::String (withoutEnv, 2) + ")");
        }
    }

    // ---- 15. Drum engine -------------------------------------------------------------
    std::cout << "\n-- Drum engine\n";
    {
        auto makeDrumProc = []
        {
            auto proc = std::make_unique<Korv8AudioProcessor>();
            proc->prepareToPlay (44100.0, 512);
            // Silence the synth so only drums are measured.
            setParamValue (*proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::fmLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::subLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::noiseLevel, 0.0f);
            return proc;
        };

        // Renders numBlocks and counts positive-going zero crossings of
        // channel 0 within [startBlock, endBlock).
        auto renderCrossings = [] (Korv8AudioProcessor& proc, juce::MidiBuffer& midi,
                                   int startBlock, int endBlock, float& peakOut, bool& finiteOut)
        {
            juce::AudioBuffer<float> buf (2, 512);
            int crossings = 0;
            float prev = 0.0f;
            peakOut = 0.0f;
            finiteOut = true;

            for (int b = 0; b < endBlock; ++b)
            {
                buf.clear();
                proc.processBlock (buf, midi);
                midi.clear();

                for (int i = 0; i < buf.getNumSamples(); ++i)
                {
                    const float s = buf.getSample (0, i);
                    if (! std::isfinite (s)) finiteOut = false;
                    peakOut = juce::jmax (peakOut, std::abs (s));
                    if (b >= startBlock && prev <= 0.0f && s > 0.0f)
                        ++crossings;
                    prev = s;
                }
            }
            return crossings;
        };

        // 1. Every track renders audible, finite output from its MIDI note (ch 10).
        for (int t = 0; t < Korv::Drums::numTracks; ++t)
        {
            auto proc = makeDrumProc();
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (10, Korv::Drums::getTrackDef (t).midiNote, 0.9f), 0);

            float peak = 0.0f; bool finite = true;
            renderCrossings (*proc, midi, 0, 30, peak, finite);
            check (finite && peak > 0.005f,
                   "drum track audible via MIDI ch10: " + juce::String (Korv::Drums::getTrackDef (t).name)
                   + " (peak " + juce::String (peak, 3) + ")");
        }

        // 2. UI trigger path (SPSC FIFO) produces sound.
        {
            auto proc = makeDrumProc();
            proc->triggerDrum (0, 1.0f);
            juce::MidiBuffer empty;
            float peak = 0.0f; bool finite = true;
            renderCrossings (*proc, empty, 0, 20, peak, finite);
            check (finite && peak > 0.005f,
                   "UI trigger FIFO produces kick sound (peak " + juce::String (peak, 3) + ")");
        }

        // 3. Mute silences the track.
        {
            auto proc = makeDrumProc();
            setParamValue (*proc, Korv::Drums::parameterId (0, "mute"), 1.0f);
            proc->triggerDrum (0, 1.0f);
            juce::MidiBuffer empty;
            float peak = 0.0f; bool finite = true;
            renderCrossings (*proc, empty, 0, 20, peak, finite);
            check (peak < 1.0e-6f, "muted kick track is silent (peak " + juce::String (peak, 6) + ")");
        }

        // 4. Channel-1 notes never trigger drums (synth/drum channel split).
        {
            auto proc = makeDrumProc();
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.9f), 0);
            float peak = 0.0f; bool finite = true;
            renderCrossings (*proc, midi, 0, 10, peak, finite);
            check (proc->getDrumPeak (0) == 0.0f,
                   "channel 1 note 36 does not trigger the kick");
        }

        // 5. Kick pitch envelope: early crossing rate well above late rate.
        {
            auto proc = makeDrumProc();
            setParamValue (*proc, Korv::Drums::parameterId (0, "decay"), 1.2f);
            setParamValue (*proc, Korv::Drums::parameterId (0, "pitchDecay"), 0.08f);
            setParamValue (*proc, Korv::Drums::parameterId (0, "click"), 0.0f);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (10, 36, 0.9f), 0);

            // Early window: blocks 0-1 (23 ms). Late window: blocks 20-30.
            float peak = 0.0f; bool finite = true;
            juce::AudioBuffer<float> buf (2, 512);
            int earlyCross = 0, lateCross = 0;
            float prev = 0.0f;
            for (int b = 0; b < 30; ++b)
            {
                buf.clear();
                proc->processBlock (buf, midi);
                midi.clear();
                for (int i = 0; i < buf.getNumSamples(); ++i)
                {
                    const float s = buf.getSample (0, i);
                    if (prev <= 0.0f && s > 0.0f)
                    {
                        if (b < 2) ++earlyCross;
                        else if (b >= 20) ++lateCross;
                    }
                    prev = s;
                }
            }
            const float earlyRate = (float) earlyCross / (2.0f * 512.0f);
            const float lateRate  = (float) lateCross / (10.0f * 512.0f);
            check (finite && earlyRate > lateRate * 1.5f,
                   "kick pitch envelope falls (crossing rate "
                   + juce::String (earlyRate * 44100.0f, 1) + " Hz -> "
                   + juce::String (lateRate * 44100.0f, 1) + " Hz)");
        }

        // 5b. Bass track: pitch envelope gives a punchy techno attack.
        {
            auto proc = makeDrumProc();
            setParamValue (*proc, Korv::Drums::parameterId (1, "pitch"), 110.0f);
            setParamValue (*proc, Korv::Drums::parameterId (1, "punch"), 3.0f);
            setParamValue (*proc, Korv::Drums::parameterId (1, "pitchDecay"), 0.05f);
            setParamValue (*proc, Korv::Drums::parameterId (1, "decay"), 1.0f);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (10, 38, 0.9f), 0);

            float peak = 0.0f; bool finite = true;
            juce::AudioBuffer<float> buf (2, 512);
            int earlyCross = 0, lateCross = 0;
            float prev = 0.0f;
            for (int b = 0; b < 30; ++b)
            {
                buf.clear();
                proc->processBlock (buf, midi);
                midi.clear();
                for (int i = 0; i < buf.getNumSamples(); ++i)
                {
                    const float smp = buf.getSample (0, i);
                    if (prev <= 0.0f && smp > 0.0f)
                    {
                        if (b < 2) ++earlyCross;
                        else if (b >= 20) ++lateCross;
                    }
                    prev = smp;
                }
            }
            const float earlyRate = (float) earlyCross / (2.0f * 512.0f);
            const float lateRate  = (float) lateCross / (10.0f * 512.0f);
            check (finite && earlyRate > lateRate * 1.5f,
                   "bass pitch envelope falls (crossing rate "
                   + juce::String (earlyRate * 44100.0f, 1) + " Hz -> "
                   + juce::String (lateRate * 44100.0f, 1) + " Hz)");
        }

        // 6. Kick pitch parameter audibly changes the tone.
        {
            auto countFor = [&] (float pitch)
            {
                auto proc = makeDrumProc();
                setParamValue (*proc, Korv::Drums::parameterId (0, "pitch"), pitch);
                setParamValue (*proc, Korv::Drums::parameterId (0, "punch"), 1.0f);
                setParamValue (*proc, Korv::Drums::parameterId (0, "click"), 0.0f);
                setParamValue (*proc, Korv::Drums::parameterId (0, "decay"), 1.0f);
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::noteOn (10, 36, 0.9f), 0);
                float peak = 0.0f; bool finite = true;
                return renderCrossings (*proc, midi, 4, 20, peak, finite);
            };
            const int low = countFor (35.0f);
            const int high = countFor (120.0f);
            check (high > low * 3 / 2,
                   "kick pitch parameter changes tone (crossings " + juce::String (low)
                   + " -> " + juce::String (high) + ")");
        }
    }

    // ---- 16. Groovebox transport, step grid & favorites ------------------------
    std::cout << "\n-- Groovebox transport, steps & favorites\n";
    {
        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer empty;
        auto& gb = proc.groovebox;

        // Transport: stopped = no step advance; start = 16th-note clock.
        gb.stop();
        for (int b = 0; b < 40; ++b)
            proc.processBlock (buf, empty);
        check (gb.getCurrentStep() == 0, "stopped transport: playhead stays at step 0");

        gb.start();
        check (gb.isPlaying(), "transport starts");
        for (int b = 0; b < 40; ++b)
            proc.processBlock (buf, empty);
        check (gb.getCurrentStep() > 0, "playing transport: playhead advances (step "
                                        + juce::String (gb.getCurrentStep()) + ")");
        gb.stop();
        check (! gb.isPlaying() && gb.getCurrentStep() == 0, "stop resets the playhead");

        // Step grid data: toggle active steps and P-Locks per pattern/track.
        gb.toggleStep (0, 0, 3);
        gb.toggleStep (0, 0, 7);
        gb.toggleLock (0, 0, 7);
        check (gb.isStepActive (0, 0, 3) && gb.isStepActive (0, 0, 7),
               "steps toggle on for the selected track");
        check (! gb.isStepActive (0, 6, 3), "other tracks stay untouched");
        check (gb.hasLock (0, 0, 7) && ! gb.hasLock (0, 0, 3),
               "P-Locks toggle independently of steps");
        gb.toggleStep (0, 0, 3);
        check (! gb.isStepActive (0, 0, 3), "step toggles back off");

        // Patterns are independent.
        gb.setPattern (1);
        check (! gb.isStepActive (1, 0, 7), "pattern 2 starts empty");
        gb.toggleStep (1, 0, 7);
        gb.setPattern (0);
        check (gb.isStepActive (0, 0, 7) && gb.isStepActive (1, 0, 7),
               "patterns keep independent step data");
        gb.clearPattern (1);
        check (! gb.isStepActive (1, 0, 7), "clearPattern empties the pattern");

        // Length selection (16/32/64) stays within the model.
        gb.setLength (32);
        check (gb.getLength() == 32, "length 32 selectable");
        gb.setLength (64);
        check (gb.getLength() == 64, "length 64 selectable");
        gb.setLength (16);

        // Favorites: toggle, virtual category, persistence file.
        auto& pm = proc.getPresetManager();
        pm.refresh();
        const auto* entry = pm.getEntryInCategory ("Bass", 0);
        check (entry != nullptr, "Bass category has a preset to favorite");
        if (entry != nullptr)
        {
            // Start from a clean slate for this entry (the favorites file
            // may persist between test runs).
            pm.setFavorite (*entry, false);
            const auto favCountBefore = pm.getNumEntriesInCategory (
                Korv::PresetManager::favoritesCategory);
            pm.setFavorite (*entry, true);
            check (pm.isFavorite (*entry), "favorite flag set");
            check (pm.getNumEntriesInCategory (Korv::PresetManager::favoritesCategory)
                       == favCountBefore + 1,
                   "Favorites virtual category lists the preset");
            pm.setFavorite (*entry, false);
            check (! pm.isFavorite (*entry), "favorite flag cleared");
        }
    }

    // ---- 17. Multi-oscillator bank ---------------------------------------------
    std::cout << "\n-- Multi-oscillator bank\n";
    {
        auto makeOscProc = []
        {
            auto proc = std::make_unique<Korv8AudioProcessor>();
            proc->prepareToPlay (44100.0, 512);
            // Clean analog sine baseline: no FM, sub, noise or filter color.
            setParamValue (*proc, Korv::ParamIDs::waveform, 3.0f);   // sine
            setParamValue (*proc, Korv::ParamIDs::fmLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::subLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::noiseLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::cutoff, 18000.0f);
            setParamValue (*proc, Korv::ParamIDs::resonance, 0.1f);
            setParamValue (*proc, Korv::ParamIDs::filterDrive, 0.0f);
            return proc;
        };

        // Baseline: oscillator 1 alone at A4 -> ~440 Hz crossing rate.
        const auto base = renderNote (*makeOscProc(), 69, 172, 22050);
        check (base.finite && base.peak > 0.01f, "oscillator 1 renders audible");

        // Oscillator 1 tune +12 semitones doubles the frequency.
        {
            auto proc = makeOscProc();
            setParamValue (*proc, Korv::ParamIDs::osc1Tune, 12.0f);
            const auto r = renderNote (*proc, 69, 172, 22050);
            check (r.crossings > base.crossings * 3 / 2,
                   "osc 1 tune +12st doubles pitch (crossings "
                   + juce::String (base.crossings) + " -> " + juce::String (r.crossings) + ")");
        }

        // Oscillator 2 alone (osc 1 muted), sine, +12 st: audible at 2x rate.
        {
            auto proc = makeOscProc();
            setParamValue (*proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::osc2Wave, 3.0f);
            setParamValue (*proc, Korv::ParamIDs::osc2Level, 1.0f);
            setParamValue (*proc, Korv::ParamIDs::osc2Tune, 12.0f);
            const auto r = renderNote (*proc, 69, 172, 22050);
            check (r.finite && r.peak > 0.01f && r.crossings > base.crossings * 3 / 2,
                   "osc 2 audible and tracks its tune (crossings "
                   + juce::String (r.crossings) + ")");
        }

        // Oscillator 3 alone, sine at original pitch: same rate as baseline.
        {
            auto proc = makeOscProc();
            setParamValue (*proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::osc3Wave, 3.0f);
            setParamValue (*proc, Korv::ParamIDs::osc3Level, 1.0f);
            const auto r = renderNote (*proc, 69, 172, 22050);
            check (r.finite && r.peak > 0.01f
                       && r.crossings > base.crossings * 4 / 5
                       && r.crossings < base.crossings * 6 / 5,
                   "osc 3 audible at the note pitch (crossings "
                   + juce::String (r.crossings) + " vs " + juce::String (base.crossings) + ")");
        }

        // All oscillator levels at 0: silence (default levels keep old
        // presets/states bit-identical when oscillators 2/3 are untouched).
        {
            auto proc = makeOscProc();
            setParamValue (*proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::osc2Level, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::osc3Level, 0.0f);
            const auto r = renderNote (*proc, 69, 20, 0);
            check (r.peak < 1.0e-6f, "all oscillator levels 0: silent");
        }

        // New parameters exist with backward-compatible defaults.
        {
            Korv8AudioProcessor proc;
            // APVTS normalized round-trip leaves a tiny float epsilon;
            // compare with tolerance, not exact equality.
            const float v2 = proc.parameters.getRawParameterValue (Korv::ParamIDs::osc2Level)->load();
            const float v3 = proc.parameters.getRawParameterValue (Korv::ParamIDs::osc3Level)->load();
            const float v1t = proc.parameters.getRawParameterValue (Korv::ParamIDs::osc1Tune)->load();
            check (std::abs (v2) < 1.0e-4f && std::abs (v3) < 1.0e-4f && std::abs (v1t) < 1.0e-4f,
                   "osc 2/3 default to level 0 (old patches unchanged)");
        }
    }

    // ---- Wavetable engine ---------------------------------------------------------
    std::cout << "\n-- Wavetable engine\n";
    {
        auto makeWtProc = []()
        {
            auto proc = std::make_unique<Korv8AudioProcessor>();
            proc->prepareToPlay (44100.0, 512);
            // Silence every other source: only the wavetable remains.
            setParamValue (*proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::fmLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::subLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::noiseLevel, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::cutoff, 18000.0f);
            setParamValue (*proc, Korv::ParamIDs::resonance, 0.1f);
            setParamValue (*proc, Korv::ParamIDs::filterDrive, 0.0f);
            setParamValue (*proc, Korv::ParamIDs::wtLevel, 1.0f);
            return proc;
        };

        // 1. Default wtLevel = 0: silent (old patches unchanged).
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            setParamValue (proc, Korv::ParamIDs::oscLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::fmLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::subLevel, 0.0f);
            setParamValue (proc, Korv::ParamIDs::noiseLevel, 0.0f);
            const auto r = renderNote (proc, 69, 20, 2048);
            check (r.peak < 0.0001f, "wavetable default level 0 is silent");
        }

        // 2. Position 0 = sine table: audible at the note pitch (~440 Hz).
        {
            auto proc = makeWtProc();
            setParamValue (*proc, Korv::ParamIDs::wtPosition, 0.0f);
            const auto r = renderNote (*proc, 69, 40, 4096);
            const float hz = (float) r.crossings * 44100.0f / (float) (40 * 512 - 4096);
            check (r.finite && r.peak > 0.005f && std::abs (hz - 440.0f) < 30.0f,
                   "wavetable sine renders at note pitch (" + juce::String (hz, 1) + " Hz)");
        }

        // 3. Position morphs the timbre (sine table vs saw table).
        {
            const auto renderWt = [&] (float position)
            {
                auto proc = makeWtProc();
                setParamValue (*proc, Korv::ParamIDs::wtPosition, position);
                juce::AudioBuffer<float> buf (2, 512);
                juce::AudioBuffer<float> out (2, 40 * 512);
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::noteOn (1, 69, 0.9f), 0);
                for (int b = 0; b < 40; ++b)
                {
                    buf.clear();
                    proc->processBlock (buf, midi);
                    midi.clear();
                    out.copyFrom (0, b * 512, buf, 0, 0, 512);
                    out.copyFrom (1, b * 512, buf, 1, 0, 512);
                }
                return out;
            };
            const auto sine = renderWt (0.0f);
            const auto saw = renderWt (1.0f / 7.0f); // table 1 = saw
            int diff = 0;
            double energy = 0.0;
            for (int i = 4096; i < sine.getNumSamples(); ++i)
            {
                if (std::abs (sine.getSample (0, i) - saw.getSample (0, i)) > 0.001f)
                    ++diff;
                energy += std::abs (saw.getSample (0, i));
            }
            check (diff > 1000 && energy > 0.0,
                   "wavetable position morphs the timbre (" + juce::String (diff) + " differing samples)");
        }

        // 4. High notes stay finite and audible (mip-level anti-aliasing).
        {
            auto proc = makeWtProc();
            setParamValue (*proc, Korv::ParamIDs::wtPosition, 1.0f / 7.0f);
            const auto r = renderNote (*proc, 120, 30, 2048); // ~8.4 kHz
            check (r.finite && r.peak > 0.005f, "wavetable high note stays finite (mip levels)");
        }

        // 5. Scan LFO stays finite and audible.
        {
            auto proc = makeWtProc();
            setParamValue (*proc, Korv::ParamIDs::wtScan, 1.0f);
            const auto r = renderNote (*proc, 69, 60, 2048);
            check (r.finite && r.peak > 0.005f, "wavetable scan LFO stays finite and audible");
        }
    }

    // ---- 18. Sequencer audio triggering ---------------------------------------
    std::cout << "\n-- Sequencer audio triggering\n";
    {
        // Factory demo pattern is loaded with a techno groove.
        {
            Korv8AudioProcessor proc;
            auto& gb = proc.groovebox;
            check (gb.isStepActive (0, 0, 0), "demo pattern: kick on step 1");
            check (gb.isStepActive (0, Korv::Groovebox::synthLane, 0),
                   "demo pattern: synth bass on step 1");
            check (gb.getSynthNote (0, 0) == 33, "demo bassline starts on A1 (note 33)");
        }

        // Drum steps produce sound when the transport runs.
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer empty;
            proc.groovebox.start();
            float drumPeak = 0.0f;
            for (int b = 0; b < 30; ++b)
            {
                proc.processBlock (buf, empty);
                drumPeak = juce::jmax (drumPeak, proc.getDrumPeak (0));
            }
            check (drumPeak > 0.005f, "sequencer triggers the kick (drum peak "
                                    + juce::String (drumPeak, 3) + ")");
            proc.groovebox.stop();
        }

        // Synth lane steps start synth voices.
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer empty;
            proc.groovebox.start();
            int maxVoices = 0;
            for (int b = 0; b < 30; ++b)
            {
                proc.processBlock (buf, empty);
                maxVoices = juce::jmax (maxVoices, proc.getActiveVoiceCount());
            }
            check (maxVoices > 0, "sequencer synth lane starts synth voices");
            proc.groovebox.stop();
        }

        // Synth note editing (mouse wheel on a step).
        {
            Korv8AudioProcessor proc;
            auto& gb = proc.groovebox;
            gb.setSynthNote (0, 5, 60);
            gb.changeSynthNote (0, 5, 12);
            check (gb.getSynthNote (0, 5) == 72, "synth step note editing (+12st)");
        }
    }

    // ---- 19. Sampler ------------------------------------------------------------
    std::cout << "\n-- Sampler\n";
    {
        // Create a test WAV (1 s, 440 Hz sine, mono 44.1 kHz, 16-bit).
        const auto wavFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("korv_test_sine.wav");
        {
            juce::WavAudioFormat format;
            juce::AudioBuffer<float> buffer (1, 44100);
            for (int i = 0; i < 44100; ++i)
                buffer.setSample (0, i, 0.8f * std::sin (juce::MathConstants<float>::twoPi
                                                         * 440.0f * (float) i / 44100.0f));
            std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (
                new juce::FileOutputStream (wavFile), 44100.0, 1, 16, {}, 0));
            check (writer != nullptr, "test WAV created");
            if (writer != nullptr)
                writer->writeFromAudioSampleBuffer (buffer, 0, 44100);
        }

        Korv8AudioProcessor proc;
        proc.prepareToPlay (44100.0, 512);
        juce::String error;
        check (proc.loadSampleIntoTrack (0, wavFile, error), "sample loads into kick track");
        check (proc.getTrackSample (0) != nullptr, "track sample available");

        // Missing file reports an error.
        {
            juce::String err;
            check (! proc.loadSampleIntoTrack (0, juce::File ("/nonexistent/nope.wav"), err)
                       && err.isNotEmpty(),
                   "missing sample file reports an error");
        }

        auto playTrack = [&] (float source, float pitch)
        {
            setParamValue (proc, Korv::Drums::parameterId (0, "source"), source);
            setParamValue (proc, Korv::Drums::parameterId (0, "sampPitch"), pitch);
            setParamValue (proc, Korv::Drums::parameterId (0, "sampLoop"), 0.0f);
            setParamValue (proc, Korv::Drums::parameterId (0, "sampReverse"), 0.0f);
            proc.triggerDrum (0, 1.0f);
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer empty;
            float peak = 0.0f;
            for (int b = 0; b < 20; ++b)
            {
                buf.clear();
                proc.processBlock (buf, empty);
                peak = juce::jmax (peak, bufferPeak (buf));
            }
            return peak;
        };

        // Sample source plays audible audio.
        const float samplePeak = playTrack (1.0f, 0.0f);
        check (samplePeak > 0.005f, "sample playback is audible (peak "
                                    + juce::String (samplePeak, 3) + ")");

        // Switching back to synth source still plays the procedural kick.
        const float synthPeak = playTrack (0.0f, 0.0f);
        check (synthPeak > 0.005f, "synth source still works after loading a sample");

        // State round-trip restores the sample reference.
        {
            juce::MemoryBlock state;
            proc.getStateInformation (state);
            Korv8AudioProcessor proc2;
            proc2.setStateInformation (state.getData(), (int) state.getSize());
            check (proc2.getTrackSample (0) != nullptr, "state round-trip reloads the sample");
            check (proc2.getSamplePath (0) == wavFile.getFullPathName(),
                   "sample path restored");
        }

        wavFile.deleteFile();
    }

    // ---- 20. Audible P-Locks (per-step decay overrides) -----------------------
    std::cout << "\n-- Audible P-Locks\n";
    {
        // Renders one kick hit with a P-Lock decay override and measures
        // the peak late in the note (blocks 35-45, ~400-520 ms).
        auto renderLatePeak = [] (float lockDecay)
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            auto& gb = proc.groovebox;
            gb.clearPattern (0);
            gb.toggleStep (0, 0, 0); // kick on step 1 only
            gb.setLock (0, 0, 0, true, lockDecay);
            gb.start();

            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer empty;
            float latePeak = 0.0f;
            for (int b = 0; b < 45; ++b)
            {
                buf.clear();
                proc.processBlock (buf, empty);
                if (b >= 35)
                    latePeak = juce::jmax (latePeak, bufferPeak (buf));
            }
            gb.stop();
            return latePeak;
        };

        const float shortTail = renderLatePeak (0.05f);
        const float longTail = renderLatePeak (1.2f);
        check (shortTail < 0.001f, "P-Lock short decay: tail silent late (peak "
                                   + juce::String (shortTail, 5) + ")");
        check (longTail > 0.005f, "P-Lock long decay: tail audible late (peak "
                                  + juce::String (longTail, 4) + ")");

        // Lock data path: locked step queues its decay override.
        {
            Korv8AudioProcessor proc;
            proc.prepareToPlay (44100.0, 512);
            auto& gb = proc.groovebox;
            gb.clearPattern (0);
            gb.toggleStep (0, 0, 0);
            gb.setLock (0, 0, 0, true, 0.75f);
            check (gb.hasLock (0, 0, 0) && gb.getLockValue (0, 0, 0) == 0.75f,
                   "P-Lock stores its decay value");
            gb.start();
            // Advance directly (the processor would consume the queues
            // during processBlock, so test the Groovebox queue itself).
            gb.advance (512, 44100.0, 0.0);
            check ((gb.consumeDrumMask() & 1u) != 0 && gb.consumeDecay (0) == 0.75f,
                   "P-Lock decay override queued with the trigger");
            gb.stop();
        }
    }

    // ---- Summary --------------------------------------------------------------------
    std::cout << "\n";
    if (failures == 0)
        std::cout << "ALL TESTS PASSED\n";
    else
        std::cout << failures << " TEST(S) FAILED\n";

    return failures == 0 ? 0 : 1;
}
