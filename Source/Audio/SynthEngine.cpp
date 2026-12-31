#include "SynthEngine.h"
#include "Core/Parameters.h"

namespace Korv
{

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    float midiNoteToHz (int note) noexcept
    {
        return 440.0f * std::pow (2.0f, ((float) note - 69.0f) / 12.0f);
    }

    /** PolyBLEP residual for band-limited step discontinuities. */
    float polyBlep (float t, float dt) noexcept
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    /** Soft-knee safety clipper, perfectly transparent below the knee.
        Prevents accidental digital clipping when many voices sum up;
        the mixer phase will replace this with proper gain staging. */
    float softClip (float x) noexcept
    {
        constexpr float knee = 0.8f;
        const float a = std::abs (x);
        if (a <= knee)
            return x;
        const float compressed = knee + (1.0f - knee) * std::tanh ((a - knee) / (1.0f - knee));
        return x < 0.0f ? -compressed : compressed;
    }
}

class SynthEngine::Voice
{
public:
    explicit Voice (juce::AudioProcessorValueTreeState& p)
        : waveform   (*p.getRawParameterValue (ParamIDs::waveform)),
          cutoff     (*p.getRawParameterValue (ParamIDs::cutoff)),
          resonance  (*p.getRawParameterValue (ParamIDs::resonance)),
          attack     (*p.getRawParameterValue (ParamIDs::attack)),
          decay      (*p.getRawParameterValue (ParamIDs::decay)),
          sustain    (*p.getRawParameterValue (ParamIDs::sustain)),
          release    (*p.getRawParameterValue (ParamIDs::release)),
          volume     (*p.getRawParameterValue (ParamIDs::volume))
    {
    }

    void prepare (double sr) noexcept
    {
        sampleRate = sr;

        // All DSP preparation happens here, never in the audio callback.
        juce::dsp::ProcessSpec spec { sr, 1, 1 };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        filter.reset();

        adsr.setSampleRate (sr);
        cutoffSmoothed.reset (sr, 0.02);  // 20 ms parameter smoothing
        volumeSmoothed.reset (sr, 0.02);
    }

    void startNote (int midiNote, float vel, juce::uint32 startOrder_) noexcept
    {
        currentNote   = midiNote;
        baseFrequency = midiNoteToHz (midiNote);
        velocity      = vel;
        startOrder    = startOrder_;
        phase         = 0.0;
        fadeRemaining = 0;
        sustainedByPedal = false;
        gateOpen      = true;

        adsr.setParameters (makeAdsrParams());
        adsr.noteOn();

        cutoffSmoothed.setCurrentAndTargetValue (juce::jlimit (30.0f, 18000.0f, cutoff.load()));
        volumeSmoothed.setCurrentAndTargetValue (volume.load());

        active = true;
    }

    void stopNote (bool allowTailOff) noexcept
    {
        gateOpen = false;
        sustainedByPedal = false;

        if (allowTailOff)
            adsr.noteOff();
        else
        {
            adsr.reset();
            active = false;
        }
    }

    /** Fast linear fade-out used when a voice is stolen or retriggered,
        to avoid clicks. The voice keeps rendering while fading. */
    void kill() noexcept
    {
        gateOpen = false;
        adsr.noteOff();
        fadeRemaining = fadeLength;
    }

    void render (juce::AudioBuffer<float>& output, int start, int count,
                 float pitchFactorPerBlock) noexcept
    {
        if (! active)
            return;

        // Per-block parameter updates: lock-free atomic reads, no allocation.
        adsr.setParameters (makeAdsrParams());
        cutoffSmoothed.setTargetValue (juce::jlimit (30.0f, 18000.0f, cutoff.load()));
        volumeSmoothed.setTargetValue (volume.load());
        filter.setResonance (juce::jlimit (0.1f, 8.0f, resonance.load()));

        const float dt   = baseFrequency * pitchFactorPerBlock / (float) sampleRate;
        const int   wave = (int) waveform.load();

        float* ch0 = output.getWritePointer (0, start);
        float* ch1 = output.getNumChannels() > 1 ? output.getWritePointer (1, start) : nullptr;

        for (int i = 0; i < count; ++i)
        {
            const float env = adsr.getNextSample();
            filter.setCutoffFrequency (cutoffSmoothed.getNextValue());

            const float p = (float) phase;
            float s = 0.0f;

            switch (wave)
            {
                case 0: // saw (PolyBLEP band-limited)
                    s = 2.0f * p - 1.0f - polyBlep (p, dt);
                    break;

                case 1: // square (PolyBLEP band-limited)
                    s = p < 0.5f ? 1.0f : -1.0f;
                    s += polyBlep (p, dt);
                    s -= polyBlep (std::fmod (p + 0.5f, 1.0f), dt);
                    break;

                case 2: // triangle (continuous, mild aliasing; band-limited
                        // version scheduled for Phase 2, see DSP_NOTES.md)
                    s = 1.0f - 4.0f * std::abs (p - 0.5f);
                    break;

                default: // sine (inherently band-limited)
                    s = std::sin (twoPi * p);
                    break;
            }

            phase += dt;
            if (phase >= 1.0)
                phase -= 1.0;

            s = filter.processSample (0, s);

            float gain = env * velocity * volumeSmoothed.getNextValue() * voiceGain;

            if (fadeRemaining > 0)
            {
                gain *= (float) fadeRemaining / (float) fadeLength;
                if (--fadeRemaining == 0)
                    active = false;
            }

            ch0[i] += s * gain;
            if (ch1 != nullptr)
                ch1[i] += s * gain;
        }

        if (! adsr.isActive() && fadeRemaining == 0)
            active = false;
    }

    bool isActive() const noexcept          { return active; }
    bool isGateOpen() const noexcept        { return gateOpen; }
    int getNote() const noexcept            { return currentNote; }
    juce::uint32 getStartOrder() const noexcept { return startOrder; }
    void setSustainedByPedal (bool s) noexcept  { sustainedByPedal = s; }
    bool isSustainedByPedal() const noexcept    { return sustainedByPedal; }

private:
    juce::ADSR::Parameters makeAdsrParams() const noexcept
    {
        juce::ADSR::Parameters p;
        p.attack  = attack.load();
        p.decay   = decay.load();
        p.sustain = sustain.load();
        p.release = release.load();
        return p;
    }

    // Lock-free parameter references (owned by the APVTS, outlive the voice).
    std::atomic<float>& waveform;
    std::atomic<float>& cutoff;
    std::atomic<float>& resonance;
    std::atomic<float>& attack;
    std::atomic<float>& decay;
    std::atomic<float>& sustain;
    std::atomic<float>& release;
    std::atomic<float>& volume;

    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::SmoothedValue<float> cutoffSmoothed, volumeSmoothed;

    double sampleRate = 44100.0;
    double phase = 0.0;
    float baseFrequency = 440.0f;
    float velocity = 0.0f;
    int currentNote = -1;
    juce::uint32 startOrder = 0;
    bool active = false;
    bool gateOpen = false;
    bool sustainedByPedal = false;
    int fadeRemaining = 0;

    static constexpr int fadeLength = 256;    // ~5 ms at 44.1 kHz
    static constexpr float voiceGain = 0.1f;  // headroom for 16 summed voices
};

//==============================================================================
SynthEngine::~SynthEngine() = default;

SynthEngine::SynthEngine (juce::AudioProcessorValueTreeState& p)
    : parameters (p)
{
    for (auto& v : voices)
        v = std::make_unique<Voice> (parameters);
}

void SynthEngine::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (auto& v : voices)
        v->prepare (sr);
    reset();
}

void SynthEngine::reset()
{
    for (auto& v : voices)
        v->stopNote (false);
    sustainPedalDown = false;
    pitchBendSemitones = 0.0f;
    pitchFactor = 1.0f;
}

int SynthEngine::getActiveVoiceCount() const
{
    int n = 0;
    for (auto& v : voices)
        if (v->isActive())
            ++n;
    return n;
}

void SynthEngine::renderBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const int numSamples = buffer.getNumSamples();
    int pos = 0;

    // Sample-accurate MIDI: render the audio between events, then handle
    // each event at its exact sample position.
    for (const auto metadata : midi)
    {
        const auto m = metadata.getMessage();
        const int offset = juce::jlimit (0, numSamples, metadata.samplePosition);
        if (offset > pos)
        {
            renderRange (buffer, pos, offset - pos);
            pos = offset;
        }
        handleMessage (m);
    }

    if (pos < numSamples)
        renderRange (buffer, pos, numSamples - pos);

    // Master safety clipper (transparent below 0.8, see DSP_NOTES.md).
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            data[i] = softClip (data[i]);
    }
}

void SynthEngine::renderRange (juce::AudioBuffer<float>& buffer, int start, int count)
{
    if (count <= 0)
        return;

    for (auto& v : voices)
        v->render (buffer, start, count, pitchFactor);
}

void SynthEngine::handleMessage (const juce::MidiMessage& m)
{
    if (m.isNoteOn (true))
    {
        const int note = m.getNoteNumber();
        const float vel = m.getFloatVelocity();

        auto* sameNote = findVoicePlaying (note);
        auto* target = findFreeVoice();

        if (target == nullptr)
        {
            target = findVoiceToSteal();
            if (target->isActive())
                target->stopNote (false); // immediate steal (edge case, see DSP_NOTES.md)
        }

        // Retriggering a held note: fade the old voice out instead of
        // resetting its phase mid-note, when a free voice is available.
        if (sameNote != nullptr && sameNote != target)
            sameNote->kill();

        target->startNote (note, vel, noteCounter++);
    }
    else if (m.isNoteOff (true))
    {
        const int note = m.getNoteNumber();
        for (auto& v : voices)
        {
            if (v->isActive() && v->getNote() == note && v->isGateOpen())
            {
                if (sustainPedalDown)
                    v->setSustainedByPedal (true);
                else
                    v->stopNote (true);
            }
        }
    }
    else if (m.isPitchWheel())
    {
        pitchBendSemitones = ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f * 2.0f;
        pitchFactor = std::pow (2.0f, pitchBendSemitones / 12.0f);
    }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        const int value = m.getControllerValue();

        if (cc == 64) // sustain pedal
        {
            const bool down = value >= 64;
            if (sustainPedalDown && ! down)
                releaseSustainedVoices();
            sustainPedalDown = down;
        }
        else if (cc == 1) // mod wheel (routed in Phase 3)
        {
            modWheelValue = (float) value / 127.0f;
        }
        else if (cc == 120 || cc == 123) // all sound off / all notes off
        {
            reset();
        }
    }
}

SynthEngine::Voice* SynthEngine::findFreeVoice()
{
    for (auto& v : voices)
        if (! v->isActive())
            return v.get();
    return nullptr;
}

SynthEngine::Voice* SynthEngine::findVoicePlaying (int midiNote)
{
    for (auto& v : voices)
        if (v->isActive() && v->getNote() == midiNote && v->isGateOpen())
            return v.get();
    return nullptr;
}

SynthEngine::Voice* SynthEngine::findVoiceToSteal()
{
    // Prefer voices that are already in their release phase, then the
    // oldest voice. This makes steals mostly inaudible in practice.
    Voice* best = nullptr;

    for (auto& v : voices)
    {
        if (! v->isActive())
            continue;

        if (best == nullptr)
        {
            best = v.get();
            continue;
        }

        const bool candReleased = ! v->isGateOpen();
        const bool bestReleased = ! best->isGateOpen();

        if (candReleased != bestReleased)
        {
            if (candReleased)
                best = v.get();
        }
        else if (v->getStartOrder() < best->getStartOrder())
        {
            best = v.get();
        }
    }

    return best;
}

void SynthEngine::releaseSustainedVoices()
{
    for (auto& v : voices)
    {
        if (v->isActive() && v->isSustainedByPedal())
        {
            v->setSustainedByPedal (false);
            v->stopNote (true);
        }
    }
}

} // namespace Korv
