#include "SynthEngine.h"
#include "Core/Parameters.h"
#include "Core/DspUtils.h"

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
}

//==============================================================================
// Wavetable bank: harmonic recipes for the 8 factory tables.
namespace
{
    double wtHarmonic (int table, int n) noexcept
    {
        switch (table)
        {
            case 0: return n == 1 ? 1.0 : 0.0;                    // sine
            case 1: return 1.0 / n;                               // saw
            case 2: return (n & 1) ? 1.0 / n : 0.0;               // square
            case 3: return (n & 1) ? 1.0 / ((double) n * n) : 0.0; // triangle
            case 4: return n == 1 ? 1.0 : n == 2 ? 0.5 : n == 3 ? 0.25 : 0.0; // organ
            case 5: return n == 1 ? 0.4 : n == 3 ? 1.0 : n == 5 ? 0.8 : n == 7 ? 0.3 : 0.0; // formant
            case 6: return 1.0 / std::sqrt ((double) n);          // bright saw
            default: return std::sin (juce::MathConstants<double>::pi * n * 0.25) / n; // pulse 25%
        }
    }
}

void WavetableBank::prepare()
{
    if (prepared)
        return;

    // Mip levels limit the harmonic count: 64 / 16 / 4 / 1 harmonics.
    const int maxHarmonics[numMips] = { 64, 16, 4, 1 };
    for (int t = 0; t < numTables; ++t)
        for (int m = 0; m < numMips; ++m)
        {
            const int H = maxHarmonics[m];
            auto& table = tables[(size_t) t][(size_t) m];
            float peak = 0.0f;
            for (int i = 0; i < tableSize; ++i)
            {
                const double phase = (double) i / (double) tableSize;
                double v = 0.0;
                for (int n = 1; n <= H; ++n)
                {
                    const double a = wtHarmonic (t, n);
                    if (a != 0.0)
                        v += a * std::sin (twoPi * (double) n * phase);
                }
                table[(size_t) i] = (float) v;
                peak = juce::jmax (peak, (float) std::abs (v));
            }
            if (peak > 0.0f)
                for (auto& x : table)
                    x /= peak;
        }
    prepared = true;
}

float WavetableBank::render (double& phase, float dt, float frequency, float position) const noexcept
{
    if (! prepared)
        return 0.0f;

    // Mip selection keeps the top harmonic below ~12 kHz (anti-aliasing).
    const float f = juce::jlimit (1.0f, 20000.0f, frequency);
    const float mipF = juce::jlimit (0.0f, (float) (numMips - 1),
                                     0.5f * std::log2 (f / 187.5f));
    const int m0 = (int) mipF;
    const int m1 = juce::jmin (m0 + 1, numMips - 1);
    const float mFrac = mipF - (float) m0;

    // Wavetable position interpolation across the 8 tables.
    const float posF = juce::jlimit (0.0f, 1.0f, position) * (float) (numTables - 1);
    const int t0 = (int) posF;
    const int t1 = juce::jmin (t0 + 1, numTables - 1);
    const float tFrac = posF - (float) t0;

    const auto sampleTable = [&] (int t, int m)
    {
        const auto& table = tables[(size_t) t][(size_t) m];
        const double fp = phase * (double) tableSize;
        const int i0 = (int) fp & (tableSize - 1);
        const int i1 = (i0 + 1) & (tableSize - 1);
        const float frac = (float) (fp - (double) i0);
        return table[(size_t) i0] + (table[(size_t) i1] - table[(size_t) i0]) * frac;
    };

    const float a0 = sampleTable (t0, m0);
    const float a = a0 + (sampleTable (t0, m1) - a0) * mFrac;
    const float b0 = sampleTable (t1, m0);
    const float b = b0 + (sampleTable (t1, m1) - b0) * mFrac;

    phase += dt;
    if (phase >= 1.0)
        phase -= 1.0;

    return a + (b - a) * tFrac;
}

class SynthEngine::Voice
{
public:
    /** Per-oscillator state (phase + triangle integrator). Declared first:
        used in method parameter lists. */
    struct OscState
    {
        double phase = 0.0;
        float tri = 0.0f;
    };

    explicit Voice (juce::AudioProcessorValueTreeState& p)
        : waveform   (*p.getRawParameterValue (ParamIDs::waveform)),
          cutoff     (*p.getRawParameterValue (ParamIDs::cutoff)),
          resonance  (*p.getRawParameterValue (ParamIDs::resonance)),
          attack     (*p.getRawParameterValue (ParamIDs::attack)),
          decay      (*p.getRawParameterValue (ParamIDs::decay)),
          sustain    (*p.getRawParameterValue (ParamIDs::sustain)),
          release    (*p.getRawParameterValue (ParamIDs::release)),
          volume     (*p.getRawParameterValue (ParamIDs::volume)),
          filterType (*p.getRawParameterValue (ParamIDs::filterType)),
          filterDrive(*p.getRawParameterValue (ParamIDs::filterDrive)),
          subLevel   (*p.getRawParameterValue (ParamIDs::subLevel)),
          noiseLevel (*p.getRawParameterValue (ParamIDs::noiseLevel)),
          noiseColor (*p.getRawParameterValue (ParamIDs::noiseColor)),
          glideTime  (*p.getRawParameterValue (ParamIDs::glideTime)),
          oscLevel   (*p.getRawParameterValue (ParamIDs::oscLevel)),
          fmLevel    (*p.getRawParameterValue (ParamIDs::fmLevel)),
          fmRatio    (*p.getRawParameterValue (ParamIDs::fmRatio)),
          fmIndex    (*p.getRawParameterValue (ParamIDs::fmIndex)),
          fmFeedback (*p.getRawParameterValue (ParamIDs::fmFeedback)),
          fmEnvAmount(*p.getRawParameterValue (ParamIDs::fmEnvAmount)),
          fmEnvDecay (*p.getRawParameterValue (ParamIDs::fmEnvDecay)),
          filterEnvAmount (*p.getRawParameterValue (ParamIDs::filterEnvAmount)),
          filterEnvDecay  (*p.getRawParameterValue (ParamIDs::filterEnvDecay)),
          osc1Tune  (*p.getRawParameterValue (ParamIDs::osc1Tune)),
          osc1Fine  (*p.getRawParameterValue (ParamIDs::osc1Fine)),
          osc2Wave  (*p.getRawParameterValue (ParamIDs::osc2Wave)),
          osc2Tune  (*p.getRawParameterValue (ParamIDs::osc2Tune)),
          osc2Fine  (*p.getRawParameterValue (ParamIDs::osc2Fine)),
          osc2Level (*p.getRawParameterValue (ParamIDs::osc2Level)),
          osc3Wave  (*p.getRawParameterValue (ParamIDs::osc3Wave)),
          osc3Tune  (*p.getRawParameterValue (ParamIDs::osc3Tune)),
          osc3Fine  (*p.getRawParameterValue (ParamIDs::osc3Fine)),
          osc3Level (*p.getRawParameterValue (ParamIDs::osc3Level)),
          wtLevel   (*p.getRawParameterValue (ParamIDs::wtLevel)),
          wtPosition(*p.getRawParameterValue (ParamIDs::wtPosition)),
          wtScan    (*p.getRawParameterValue (ParamIDs::wtScan))
    {
    }

    void setWavetableBank (const WavetableBank* bank) noexcept { wtBank = bank; }

    void prepare (double sr) noexcept
    {
        sampleRate = sr;

        // All DSP preparation happens here, never in the audio callback.
        juce::dsp::ProcessSpec spec { sr, 1, 1 };
        filter.prepare (spec);
        filter2.prepare (spec);
        filter.reset();
        filter2.reset();

        adsr.setSampleRate (sr);
        cutoffSmoothed.reset (sr, 0.02);  // 20 ms parameter smoothing
        volumeSmoothed.reset (sr, 0.02);

        // Leaky integrator DC blocker for the band-limited triangle
        // (~20 Hz high-pass on the integrator).
        triangleDcCoeff = std::exp (-twoPi * 20.0 / sr);

        resetNoiseState();
    }

    void startNote (int midiNote, float vel, juce::uint32 startOrder_,
                    float portamentoStartHz) noexcept
    {
        currentNote   = midiNote;
        baseFrequency = midiNoteToHz (midiNote);
        velocity      = vel;
        startOrder    = startOrder_;
        for (auto& st : oscs)
        {
            st.phase = 0.0;
            st.tri = 0.0f;
        }
        subPhase      = 0.0;
        wtPhase       = 0.0;
        wtLfoPhase    = 0.0;
        fadeRemaining = 0;
        sustainedByPedal = false;
        gateOpen      = true;

        // FM + filter envelope state: both envelopes start fully open at
        // note-on and decay exponentially (per-block coefficients).
        fmPhase       = 0.0;
        fmModPhase    = 0.0;
        fmPrevModOut  = 0.0f;
        fmEnvValue    = 1.0f;
        filterEnvValue = 1.0f;

        // Portamento: glide from the previous note's pitch when glide is
        // active, otherwise start directly at the target pitch.
        currentFrequency = portamentoStartHz > 0.0f ? portamentoStartHz
                                                    : baseFrequency;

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

    /** Sequenced notes auto-release after gateSamples (block-quantized);
        -1 keeps the note under MIDI note-on/note-off control. */
    void setSequenceGate (int samples) noexcept
    {
        gateSamplesRemaining = samples;
    }

    /** One band-limited oscillator sample + phase advance (PolyBLEP
        saw/square, integrator triangle, sine). Shared by the whole
        oscillator bank; dt carries the oscillator's pitch ratio. */
    float renderOsc (int wave, OscState& st, float dt) noexcept
    {
        const float p = (float) st.phase;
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

            case 2: // triangle: band-limited, generated by integrating
                    // a PolyBLEP square through a leaky integrator
            {
                float sq = p < 0.5f ? 1.0f : -1.0f;
                sq += polyBlep (p, dt);
                sq -= polyBlep (std::fmod (p + 0.5f, 1.0f), dt);
                st.tri += sq * dt * 4.0f;
                st.tri *= (float) triangleDcCoeff;
                s = st.tri;
                break;
            }

            default: // sine (inherently band-limited)
                s = std::sin (twoPi * p);
                break;
        }

        st.phase += dt;
        if (st.phase >= 1.0)
            st.phase -= 1.0;
        return s;
    }

    void render (juce::AudioBuffer<float>& output, int start, int count,
                 float pitchFactorPerBlock) noexcept
    {
        if (! active)
            return;

        // Sequenced note gate: release when the gate elapsed.
        if (gateSamplesRemaining >= 0)
        {
            gateSamplesRemaining -= count;
            if (gateSamplesRemaining <= 0 && gateOpen)
            {
                gateOpen = false;
                adsr.noteOff();
            }
            if (gateSamplesRemaining <= 0)
                gateSamplesRemaining = -1;
        }

        // Per-block parameter updates: lock-free atomic reads, no allocation.
        adsr.setParameters (makeAdsrParams());
        cutoffSmoothed.setTargetValue (juce::jlimit (30.0f, 18000.0f, cutoff.load()));
        volumeSmoothed.setTargetValue (volume.load());
        filter.setResonance (juce::jlimit (0.1f, 8.0f, resonance.load()));
        filter2.setResonance (juce::jlimit (0.1f, 8.0f, resonance.load()));

        const int wave = (int) waveform.load();
        const int fType = (int) filterType.load();
        const float drive = juce::jlimit (0.0f, 1.0f, filterDrive.load());
        const float driveGain = 1.0f + 4.0f * drive;
        const float driveNorm = 1.0f / std::tanh (driveGain);
        const float subGain = juce::jlimit (0.0f, 1.0f, subLevel.load());
        const float noiseGain = juce::jlimit (0.0f, 1.0f, noiseLevel.load());
        const bool pinkNoise = ((int) noiseColor.load()) == 1;
        const float oscGain = juce::jlimit (0.0f, 1.0f, oscLevel.load());

        // Oscillator bank: each oscillator has its own wave, tune
        // (semitones) + fine (cents) and level. Frequency ratios are
        // computed once per block; default tune/fine = 0 keeps oscillator
        // 1 bit-identical to the single-oscillator engine.
        const auto oscRatio = [] (float tune, float fine)
        {
            return (float) std::exp2 ((double) (tune + fine * 0.01f) / 12.0);
        };
        const float ratio1 = oscRatio (osc1Tune.load(), osc1Fine.load());
        const float ratio2 = oscRatio (osc2Tune.load(), osc2Fine.load());
        const float ratio3 = oscRatio (osc3Tune.load(), osc3Fine.load());
        const int wave2 = (int) osc2Wave.load();
        const int wave3 = (int) osc3Wave.load();
        const float level1 = oscGain;
        const float level2 = juce::jlimit (0.0f, 1.0f, osc2Level.load());
        const float level3 = juce::jlimit (0.0f, 1.0f, osc3Level.load());

        // Wavetable engine parameters.
        const float wtGain = juce::jlimit (0.0f, 1.0f, wtLevel.load());
        const float wtPos = juce::jlimit (0.0f, 1.0f, wtPosition.load());
        const float scanHz = juce::jlimit (0.0f, 1.0f, wtScan.load()) * 5.0f;

        // FM engine parameters (2 operators: carrier + modulator with
        // feedback and an exponential index envelope).
        const float fmGain = juce::jlimit (0.0f, 1.0f, fmLevel.load());
        const float fmRatioGain = juce::jlimit (0.25f, 16.0f, fmRatio.load());
        const float fmIndexGain = juce::jlimit (0.0f, 12.0f, fmIndex.load());
        const float fmFeedbackGain = juce::jlimit (0.0f, 0.95f, fmFeedback.load());
        const float fmEnvAmountGain = juce::jlimit (0.0f, 1.0f, fmEnvAmount.load());
        const float fmEnvCoeff = std::exp (-1.0 / (juce::jmax (0.005, (double) fmEnvDecay.load()) * sampleRate));

        // Filter envelope: bipolar amount, exponential decay, up to ±4 octaves.
        const float filterEnvAmountGain = juce::jlimit (-1.0f, 1.0f, filterEnvAmount.load());
        const float filterEnvCoeff = std::exp (-1.0 / (juce::jmax (0.005, (double) filterEnvDecay.load()) * sampleRate));
        const float nyquistLimit = (float) sampleRate * 0.45f;

        // Filter mode (setType is allocation-free).
        const bool cascadeLP = (fType == 1);
        filter.setType (fType == 2 ? juce::dsp::StateVariableTPTFilterType::highpass
                                   : fType == 3 ? juce::dsp::StateVariableTPTFilterType::bandpass
                                                : juce::dsp::StateVariableTPTFilterType::lowpass);
        if (cascadeLP)
            filter2.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

        // Portamento coefficient for this block (one-pole smoother).
        const float glide = juce::jlimit (0.0f, 1.0f, glideTime.load());
        const float glideCoeff = glide > 0.001f
            ? 1.0f - std::exp (-1.0f / (glide * (float) sampleRate))
            : 1.0f;
        const float targetFrequency = baseFrequency * pitchFactorPerBlock;

        float* ch0 = output.getWritePointer (0, start);
        float* ch1 = output.getNumChannels() > 1 ? output.getWritePointer (1, start) : nullptr;

        for (int i = 0; i < count; ++i)
        {
            const float env = adsr.getNextSample();

            // Portamento: glide the actual oscillator frequency.
            currentFrequency += (targetFrequency - currentFrequency) * glideCoeff;
            const float dt = currentFrequency / (float) sampleRate;

            // ---- Oscillator bank: 3 independent oscillators summed ----
            float s = renderOsc (wave, oscs[0], dt * ratio1) * level1;
            if (level2 > 0.0f)
                s += renderOsc (wave2, oscs[1], dt * ratio2) * level2;
            if (level3 > 0.0f)
                s += renderOsc (wave3, oscs[2], dt * ratio3) * level3;

            // ---- Wavetable oscillator: band-limited mipmapped tables,
            // position morphing + optional LFO scan ----
            if (wtGain > 0.0f && wtBank != nullptr)
            {
                float pos = wtPos;
                if (scanHz > 0.0f)
                {
                    wtLfoPhase += scanHz / (float) sampleRate;
                    if (wtLfoPhase >= 1.0)
                        wtLfoPhase -= 1.0;
                    pos += 0.5f * std::sin (twoPi * (float) wtLfoPhase);
                }
                s += wtBank->render (wtPhase, dt, currentFrequency,
                                     juce::jlimit (0.0f, 1.0f, pos)) * wtGain;
            }

            // ---- FM engine: modulator -> carrier (phase modulation, the
            // classic DX-style formulation) ----------------------------------
            if (fmGain > 0.0f)
            {
                const float modOut = std::sin (twoPi * (float) fmModPhase
                                               + fmFeedbackGain * fmPrevModOut);
                fmPrevModOut = modOut;

                fmModPhase += dt * (double) fmRatioGain;
                fmModPhase -= std::floor (fmModPhase); // wrap for any ratio

                const float index = fmIndexGain * (1.0f - fmEnvAmountGain
                                                   + fmEnvAmountGain * fmEnvValue);
                s += std::sin (twoPi * (float) fmPhase + index * modOut) * fmGain;

                fmPhase += dt;
                if (fmPhase >= 1.0)
                    fmPhase -= 1.0;
            }
            fmEnvValue *= fmEnvCoeff;

            // Sub oscillator: sine one octave below, follows portamento.
            if (subGain > 0.0f)
            {
                subPhase += dt * 0.5f;
                if (subPhase >= 1.0)
                    subPhase -= 1.0;
                s += std::sin (twoPi * (float) subPhase) * subGain;
            }

            // Noise source (white or pink).
            if (noiseGain > 0.0f)
            {
                const float white = random.nextFloat() * 2.0f - 1.0f;
                s += (pinkNoise ? nextPinkSample (white) : white) * noiseGain;
            }

            // Pre-filter drive.
            if (drive > 0.0f)
                s = std::tanh (s * driveGain) * driveNorm;

            // Filter cutoff with envelope modulation (±4 octaves at full
            // amount), clamped below Nyquist for stability at extreme settings.
            float cutoffHz = cutoffSmoothed.getNextValue();
            if (filterEnvAmountGain != 0.0f)
                cutoffHz *= std::exp2 (filterEnvAmountGain * filterEnvValue * 4.0f);
            filterEnvValue *= filterEnvCoeff;
            cutoffHz = juce::jlimit (20.0f, nyquistLimit, cutoffHz);

            // Filter (12 dB modes use filter1; LP 24 dB cascades filter2).
            filter.setCutoffFrequency (cutoffHz);
            s = filter.processSample (0, s);
            if (cascadeLP)
            {
                filter2.setCutoffFrequency (cutoffHz);
                s = filter2.processSample (0, s);
            }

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

    void resetNoiseState() noexcept
    {
        for (float& b : pinkState)
            b = 0.0f;
    }

    /** Paul Kellet's refined pink noise filter (~-3 dB/oct). */
    float nextPinkSample (float white) noexcept
    {
        pinkState[0] = 0.99886f * pinkState[0] + white * 0.0555179f;
        pinkState[1] = 0.99332f * pinkState[1] + white * 0.0750759f;
        pinkState[2] = 0.96900f * pinkState[2] + white * 0.1538520f;
        pinkState[3] = 0.86650f * pinkState[3] + white * 0.3104856f;
        pinkState[4] = 0.55000f * pinkState[4] + white * 0.5329522f;
        pinkState[5] = -0.7616f * pinkState[5] - white * 0.0168980f;
        const float pink = pinkState[0] + pinkState[1] + pinkState[2]
                         + pinkState[3] + pinkState[4] + pinkState[5]
                         + pinkState[6] + white * 0.5362f;
        pinkState[6] = white * 0.115926f;
        return pink * 0.11f;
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
    std::atomic<float>& filterType;
    std::atomic<float>& filterDrive;
    std::atomic<float>& subLevel;
    std::atomic<float>& noiseLevel;
    std::atomic<float>& noiseColor;
    std::atomic<float>& glideTime;
    std::atomic<float>& oscLevel;
    std::atomic<float>& fmLevel;
    std::atomic<float>& fmRatio;
    std::atomic<float>& fmIndex;
    std::atomic<float>& fmFeedback;
    std::atomic<float>& fmEnvAmount;
    std::atomic<float>& fmEnvDecay;
    std::atomic<float>& filterEnvAmount;
    std::atomic<float>& filterEnvDecay;
    std::atomic<float>& osc1Tune;
    std::atomic<float>& osc1Fine;
    std::atomic<float>& osc2Wave;
    std::atomic<float>& osc2Tune;
    std::atomic<float>& osc2Fine;
    std::atomic<float>& osc2Level;
    std::atomic<float>& osc3Wave;
    std::atomic<float>& osc3Tune;
    std::atomic<float>& osc3Fine;
    std::atomic<float>& osc3Level;
    std::atomic<float>& wtLevel;
    std::atomic<float>& wtPosition;
    std::atomic<float>& wtScan;

    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter, filter2;
    juce::SmoothedValue<float> cutoffSmoothed, volumeSmoothed;
    juce::Random random;

    double sampleRate = 44100.0;
    std::array<OscState, 3> oscs; // oscillator bank: 3 independent oscillators
    double subPhase = 0.0;
    const WavetableBank* wtBank = nullptr;
    double wtPhase = 0.0;     // wavetable oscillator phase
    double wtLfoPhase = 0.0;  // scan LFO phase
    double fmPhase = 0.0;      // FM carrier phase
    double fmModPhase = 0.0;   // FM modulator phase
    float fmPrevModOut = 0.0f; // modulator feedback state
    float fmEnvValue = 1.0f;   // FM index envelope (1 at note-on, decays)
    float filterEnvValue = 1.0f; // filter envelope (1 at note-on, decays)
    float baseFrequency = 440.0f;
    float currentFrequency = 440.0f;
    double triangleDcCoeff = 0.999;
    float pinkState[7] = {};
    float velocity = 0.0f;
    int currentNote = -1;
    juce::uint32 startOrder = 0;
    bool active = false;
    bool gateOpen = false;
    bool sustainedByPedal = false;
    int fadeRemaining = 0;
    int gateSamplesRemaining = -1; // -1 = MIDI-controlled gate

    static constexpr int fadeLength = 256;    // ~5 ms at 44.1 kHz
    static constexpr float voiceGain = 0.1f;  // headroom for 16 summed voices
};

//==============================================================================
SynthEngine::~SynthEngine() = default;

SynthEngine::SynthEngine (juce::AudioProcessorValueTreeState& p)
    : parameters (p)
{
    for (auto& v : voices)
    {
        v = std::make_unique<Voice> (parameters);
        v->setWavetableBank (&wavetableBank);
    }
}

void SynthEngine::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    wavetableBank.prepare(); // additive table generation, never in processBlock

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
    lastNoteFrequency = 0.0f;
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
}

void SynthEngine::renderRange (juce::AudioBuffer<float>& buffer, int start, int count)
{
    if (count <= 0)
        return;

    for (auto& v : voices)
        v->render (buffer, start, count, pitchFactor);
}

void SynthEngine::triggerNote (int midiNote, float velocity, int gateSamples)
{
    auto* sameNote = findVoicePlaying (midiNote);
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

    // Portamento source: the previous note's pitch (0 when glide is
    // inactive or no previous note exists).
    const float glide = parameters.getRawParameterValue (ParamIDs::glideTime)->load();
    const float portamentoHz = (glide > 0.001f && lastNoteFrequency > 0.0f)
                                 ? lastNoteFrequency : 0.0f;

    target->startNote (midiNote, velocity, noteCounter++, portamentoHz);
    target->setSequenceGate (gateSamples);
    lastNoteFrequency = midiNoteToHz (midiNote);
}

void SynthEngine::handleMessage (const juce::MidiMessage& m)
{
    // Drum notes live on MIDI channel 10 and are handled by the DrumEngine.
    if (m.getChannel() == 10)
        return;

    if (m.isNoteOn (true))
    {
        triggerNote (m.getNoteNumber(), m.getFloatVelocity());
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
