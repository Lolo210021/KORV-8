#include "DrumEngine.h"

namespace Korv::Drums
{

namespace
{
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    // 808-style inharmonic ratios for the metallic hat bank.
    constexpr double hatRatios[6] = { 1.0, 1.4471, 1.6170, 1.9265, 2.5028, 2.6637 };
    // Inharmonic bell ratios for tuned metallic percussion.
    constexpr double bellRatios[4] = { 1.0, 2.76, 5.40, 8.93 };

    float polyBlep (float t, float dt) noexcept
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
}

//==============================================================================
void DrumVoice::configure (Kind newKind, const Params& newParams)
{
    kind = newKind;
    params = newParams;

    // Filter character per instrument (cutoff is modulated per block).
    switch (kind)
    {
        case Kick:      filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);  filter.setResonance (0.7f); break;
        case Snare:     filter.setType (juce::dsp::StateVariableTPTFilterType::bandpass); filter.setResonance (0.9f); break;
        case Clap:      filter.setType (juce::dsp::StateVariableTPTFilterType::bandpass); filter.setResonance (1.2f); break;
        case HatClosed:
        case HatOpen:   filter.setType (juce::dsp::StateVariableTPTFilterType::highpass); filter.setResonance (0.6f); break;
        case PercA:     filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);  filter.setResonance (0.8f); break;
        case PercB:     filter.setType (juce::dsp::StateVariableTPTFilterType::bandpass); filter.setResonance (1.0f); break;
        case Flex:      filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);  filter.setResonance (0.7f); break;
    }
}

void DrumVoice::prepare (double sr)
{
    sampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, 1, 1 };
    filter.prepare (spec);
    filter.reset();

    cacheAttackRate = 1.0f / (float) (0.002 * sr);            // 2 ms attack
    cacheBurstDecayCoeff = std::exp (-1.0 / (0.008 * sr));     // 8 ms burst decay
    cacheClickDecayCoeff = std::exp (-1.0 / (0.003 * sr));     // 3 ms click
}

void DrumVoice::trigger (float newVelocity, juce::uint32 newOrder)
{
    velocity = juce::jlimit (0.0f, 1.0f, newVelocity);
    order = newOrder;
    phase1 = phase2 = 0.0;
    for (auto& p : metalPhases) p = 0.0;
    env = 0.0f;
    pitchEnv = 1.0f;
    noiseEnv = 1.0f; // snare noise starts fully open; clap re-triggers per burst
    clickEnv = 1.0f;
    fmEnv = 1.0f;
    attackDone = false;
    burstIndex = 0;
    burstSamplesRemaining = 0;
    done = false;
    active = true;
    samplePos = -1.0;
    filter.reset();
}

void DrumVoice::updateCache() noexcept
{
    cachePitch = readParam (params.pitch, 100.0f);
    cacheTone = readParam (params.tone, 2000.0f);
    cacheDrive = readParam (params.drive, 0.0f);
    cacheNoise = readParam (params.noise, 0.0f);
    cacheMetallic = readParam (params.metallic, 0.5f);
    cacheClick = readParam (params.click, 0.0f);
    cachePunch = readParam (params.punch, 1.0f);
    cacheVolume = readParam (params.volume, 0.8f);
    cacheFmAmount = readParam (params.fmAmount, 0.0f);
    cacheFmRatio = readParam (params.fmRatio, 1.0f);
    cacheWaveform = (int) readParam (params.waveform, 0.0f);
    cacheBursts = juce::jlimit (1, 4, (int) std::lround (readParam (params.bursts, 3.0f)));
    cacheSpreadSamples = (int) (readParam (params.spread, 12.0f) * 0.001 * sampleRate);

    const float decay = juce::jmax (0.005f, decayOverrideSeconds >= 0.0f
                                                ? decayOverrideSeconds
                                                : readParam (params.decay, 0.3f));
    cacheDecayCoeff = std::exp (-1.0 / ((double) decay * sampleRate));
    cacheNoiseDecayCoeff = std::exp (-1.0 / ((double) decay * 0.5 * sampleRate));
    cacheFmEnvCoeff = std::exp (-1.0 / ((double) juce::jmax (0.01f, decay * 0.3f) * sampleRate));

    const float pitchDecay = juce::jmax (0.005f, readParam (params.pitchDecay, 0.05f));
    cachePitchDecayCoeff = std::exp (-1.0 / ((double) pitchDecay * sampleRate));

    cacheDriveGain = 1.0f + 4.0f * cacheDrive;
    cacheDriveNorm = 1.0f / std::tanh (cacheDriveGain);

    const float pan = juce::jlimit (-1.0f, 1.0f, readParam (params.pan, 0.0f));
    const float angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    panL = std::cos (angle);
    panR = std::sin (angle);

    filter.setCutoffFrequency (juce::jlimit (40.0f, (float) sampleRate * 0.45f, cacheTone));

    // Sampler: playback step ratio (file rate -> engine rate, plus pitch),
    // loop mode and direction.
    if (sample != nullptr)
    {
        const float pitch = readParam (params.sampPitch, 0.0f);
        cacheSampStep = (float) (sample->sampleRate / sampleRate)
                        * std::exp2 ((double) pitch / 12.0);
        cacheSampLoop = readParam (params.sampLoop, 0.0f) > 0.5f ? 1 : 0;
        cacheSampReverse = readParam (params.sampReverse, 0.0f) > 0.5f ? 1 : 0;
    }
}

float DrumVoice::renderSample() noexcept
{
    if (sample != nullptr)
        return renderSamplePlay();

    switch (kind)
    {
        case Kick:
        {
            pitchEnv *= cachePitchDecayCoeff;
            const float freq = cachePitch * (1.0f + cachePunch * pitchEnv);
            phase1 += freq / sampleRate;
            if (phase1 >= 1.0) phase1 -= 1.0;
            const float body = std::sin (twoPi * phase1);

            if (! attackDone) { env += cacheAttackRate; if (env >= 1.0f) { env = 1.0f; attackDone = true; } }
            else env *= cacheDecayCoeff;

            float clickS = 0.0f;
            if (clickEnv > 0.0001f)
            {
                clickS = (random.nextFloat() * 2.0f - 1.0f) * clickEnv * cacheClick;
                clickEnv *= cacheClickDecayCoeff;
            }

            if (attackDone && env < 0.0001f) done = true;
            return (body + clickS) * env;
        }

        case Snare:
        {
            pitchEnv *= cachePitchDecayCoeff;
            const float freq = cachePitch * (1.0f + 0.5f * pitchEnv);
            phase1 += freq / sampleRate;
            if (phase1 >= 1.0) phase1 -= 1.0;
            const float p = (float) phase1;
            const float tone = 1.0f - 4.0f * std::abs (p - 0.5f); // triangle

            if (! attackDone) { env += cacheAttackRate; if (env >= 1.0f) { env = 1.0f; attackDone = true; } }
            else env *= cacheDecayCoeff;
            noiseEnv *= cacheNoiseDecayCoeff;
            if (noiseEnv < 0.0001f) noiseEnv = 0.0f;
            if (noiseEnv == 0.0f && attackDone && env < 0.0001f) done = true;

            const float noise = random.nextFloat() * 2.0f - 1.0f;
            return tone * env * (1.0f - cacheNoise) * 0.8f + noise * noiseEnv * cacheNoise;
        }

        case Clap:
        {
            if (burstSamplesRemaining > 0)
                --burstSamplesRemaining;
            else if (burstIndex < cacheBursts)
            {
                noiseEnv = 1.0f;
                ++burstIndex;
                burstSamplesRemaining = cacheSpreadSamples;
            }

            noiseEnv *= (burstIndex >= cacheBursts) ? cacheDecayCoeff : cacheBurstDecayCoeff;
            if (burstIndex >= cacheBursts && noiseEnv < 0.0001f) done = true;

            const float noise = random.nextFloat() * 2.0f - 1.0f;
            return noise * noiseEnv;
        }

        case HatClosed:
        case HatOpen:
        {
            if (! attackDone) { env += cacheAttackRate; if (env >= 1.0f) { env = 1.0f; attackDone = true; } }
            else env *= cacheDecayCoeff;
            if (attackDone && env < 0.0001f) done = true;

            float metal = 0.0f;
            for (int k = 0; k < 6; ++k)
            {
                metalPhases[k] += cachePitch * hatRatios[k] / sampleRate;
                if (metalPhases[k] >= 1.0) metalPhases[k] -= 1.0;
                metal += metalPhases[k] < 0.5 ? 1.0f : -1.0f;
            }
            metal *= cacheMetallic / 6.0f;

            const float noise = (random.nextFloat() * 2.0f - 1.0f) * cacheNoise;
            return (metal + noise) * env * 0.5f;
        }

        case PercA: // FM percussion / tuned tom (pitch envelope like a kick)
        {
            if (! attackDone) { env += cacheAttackRate; if (env >= 1.0f) { env = 1.0f; attackDone = true; } }
            else env *= cacheDecayCoeff;
            fmEnv *= cacheFmEnvCoeff;
            if (attackDone && env < 0.0001f) done = true;

            pitchEnv *= cachePitchDecayCoeff;
            const float freq = cachePitch * (1.0f + cachePunch * pitchEnv);

            const float modOut = std::sin (twoPi * phase2);
            phase2 += freq * cacheFmRatio / sampleRate;
            if (phase2 >= 1.0) phase2 -= std::floor (phase2);

            const float carrier = std::sin (twoPi * phase1 + cacheFmAmount * fmEnv * modOut);
            phase1 += freq / sampleRate;
            if (phase1 >= 1.0) phase1 -= 1.0;

            return carrier * env;
        }

        case PercB: // tuned metallic / tom (pitch envelope like a kick)
        {
            if (! attackDone) { env += cacheAttackRate; if (env >= 1.0f) { env = 1.0f; attackDone = true; } }
            else env *= cacheDecayCoeff;
            if (attackDone && env < 0.0001f) done = true;

            pitchEnv *= cachePitchDecayCoeff;
            const float freq = cachePitch * (1.0f + cachePunch * pitchEnv);

            float metal = 0.0f;
            for (int k = 0; k < 4; ++k)
            {
                metalPhases[k] += freq * bellRatios[k] / sampleRate;
                if (metalPhases[k] >= 1.0) metalPhases[k] -= 1.0;
                metal += std::sin (twoPi * metalPhases[k]) < 0.0 ? -1.0f : 1.0f;
            }
            metal *= cacheMetallic / 4.0f;

            const float tone = std::sin (twoPi * phase1) * (1.0f - cacheMetallic);
            phase1 += freq / sampleRate;
            if (phase1 >= 1.0) phase1 -= 1.0;

            return (metal + tone) * env * 0.6f;
        }

        case Flex:
        default:
        {
            if (! attackDone) { env += cacheAttackRate; if (env >= 1.0f) { env = 1.0f; attackDone = true; } }
            else env *= cacheDecayCoeff;
            if (attackDone && env < 0.0001f) done = true;

            phase1 += cachePitch / sampleRate;
            if (phase1 >= 1.0) phase1 -= 1.0;
            const float p = (float) phase1;
            const float fdt = cachePitch / (float) sampleRate;

            float osc = 0.0f;
            switch (cacheWaveform)
            {
                case 1:  osc = 1.0f - 4.0f * std::abs (p - 0.5f); break; // triangle
                case 2:  osc = 2.0f * p - 1.0f - polyBlep (p, fdt); break; // saw
                case 3:  osc = p < 0.5f ? 1.0f : -1.0f;                    // square
                         osc += polyBlep (p, fdt);
                         osc -= polyBlep (std::fmod (p + 0.5f, 1.0f), fdt);
                         break;
                default: osc = std::sin (twoPi * p); break;               // sine
            }

            const float noise = (random.nextFloat() * 2.0f - 1.0f) * cacheNoise;
            return (osc * (1.0f - 0.5f * cacheNoise) + noise) * env;
        }
    }
}

/** Sample playback: linear-interpolated reading with pitch, loop and
    reverse. Stereo files are downmixed to mono (panning is applied by
    render()). One-shot mode ends at the sample boundary with the amp
    envelope; loop mode sustains after the attack until stolen/stopped. */
float DrumVoice::renderSamplePlay() noexcept
{
    const int frames = sample->numFrames;
    if (frames <= 0)
    {
        done = true;
        return 0.0f;
    }

    if (! attackDone) { env += cacheAttackRate; if (env >= 1.0f) { env = 1.0f; attackDone = true; } }
    else if (! cacheSampLoop) env *= cacheDecayCoeff;

    if (samplePos < 0.0) // first rendered sample of this trigger
        samplePos = cacheSampReverse ? (double) (frames - 1) : 0.0;

    const int dir = cacheSampReverse ? -1 : 1;
    const int i0 = juce::jlimit (0, frames - 1, (int) samplePos);
    const int i1 = juce::jlimit (0, frames - 1, i0 + dir);
    const float frac = (float) (samplePos - (double) i0);

    const int ch = sample->buffer.getNumChannels();
    const float* d0 = sample->buffer.getReadPointer (0);
    const float* d1 = ch > 1 ? sample->buffer.getReadPointer (1) : d0;

    float s = d0[i0] + (d0[i1] - d0[i0]) * frac;
    if (ch > 1)
    {
        const float sR = d1[i0] + (d1[i1] - d1[i0]) * frac;
        s = 0.5f * (s + sR); // stereo downmix
    }

    samplePos += (double) cacheSampStep * (double) dir;

    if (cacheSampLoop)
    {
        if (samplePos >= (double) frames) samplePos -= (double) frames;
        if (samplePos < 0.0) samplePos += (double) frames;
    }
    else
    {
        if (attackDone && env < 0.0001f) done = true;
        if (samplePos >= (double) frames || samplePos < 0.0) done = true;
    }

    return s * env;
}

void DrumVoice::render (float* outL, float* outR, int numSamples, float trackGain)
{
    if (! active)
        return;

    updateCache();

    const float gain = velocity * cacheVolume * trackGain;

    for (int i = 0; i < numSamples; ++i)
    {
        float s = renderSample();
        s = filter.processSample (0, s);

        if (cacheDrive > 0.001f)
            s = std::tanh (s * cacheDriveGain) * cacheDriveNorm;

        s *= gain;
        outL[i] += s * panL;
        outR[i] += s * panR;
        peak = juce::jmax (peak, std::abs (s));

        if (done)
        {
            active = false;
            break;
        }
    }
}

//==============================================================================
DrumEngine::DrumEngine (juce::AudioProcessorValueTreeState& p)
    : parameters (p)
{
    for (int t = 0; t < numTracks; ++t)
    {
        auto& track = tracks[(size_t) t];
        const auto& def = getTrackDef (t);
        track.kind = (DrumVoice::Kind) def.kind;

        track.volume = parameters.getRawParameterValue (parameterId (t, "volume"));
        track.pan = parameters.getRawParameterValue (parameterId (t, "pan"));
        track.mute = parameters.getRawParameterValue (parameterId (t, "mute"));
        track.solo = parameters.getRawParameterValue (parameterId (t, "solo"));
        track.source = parameters.getRawParameterValue (parameterId (t, "source"));

        DrumVoice::Params vp;
        vp.volume = track.volume;
        vp.pan = track.pan;
        vp.sampPitch = parameters.getRawParameterValue (parameterId (t, "sampPitch"));
        vp.sampLoop = parameters.getRawParameterValue (parameterId (t, "sampLoop"));
        vp.sampReverse = parameters.getRawParameterValue (parameterId (t, "sampReverse"));

        // Bind each synth param ref by key.
        for (int i = 0; i < def.numSynthParams; ++i)
        {
            const auto& pd = def.synthParams[i];
            const auto* raw = parameters.getRawParameterValue (parameterId (t, pd.key));
            const juce::String key = pd.key;

            if (key == "pitch") vp.pitch = raw;
            else if (key == "decay") vp.decay = raw;
            else if (key == "tone") vp.tone = raw;
            else if (key == "drive") vp.drive = raw;
            else if (key == "noise") vp.noise = raw;
            else if (key == "metallic") vp.metallic = raw;
            else if (key == "click") vp.click = raw;
            else if (key == "punch") vp.punch = raw;
            else if (key == "pitchDecay") vp.pitchDecay = raw;
            else if (key == "spread") vp.spread = raw;
            else if (key == "bursts") vp.bursts = raw;
            else if (key == "fmAmount") vp.fmAmount = raw;
            else if (key == "fmRatio") vp.fmRatio = raw;
            else if (key == "waveform") vp.waveform = raw;
        }

        track.params = vp;
        for (auto& voice : track.voices)
            voice.configure (track.kind, vp);
    }

    for (auto& p : trackPeaks)
        p.store (0.0f);
}

void DrumEngine::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (auto& track : tracks)
        for (auto& voice : track.voices)
            voice.prepare (sr);
    reset();
}

void DrumEngine::reset()
{
    for (auto& track : tracks)
        for (auto& voice : track.voices)
            voice.stop();
    triggerFifo.reset();
    for (auto& p : trackPeaks)
        p.store (0.0f);
}

void DrumEngine::pushTrigger (int track, float velocity, float decaySeconds)
{
    if (track < 0 || track >= numTracks)
        return;

    int start1, size1, start2, size2;
    triggerFifo.prepareToWrite (1, start1, size1, start2, size2);
    if (size1 > 0)
        triggerEvents[(size_t) start1] = { track, velocity, decaySeconds };
    triggerFifo.finishedWrite (size1 > 0 ? 1 : 0);
}

float DrumEngine::trackGain (int track, bool anySolo) const noexcept
{
    const auto& t = tracks[(size_t) track];
    const bool muted = t.mute != nullptr && t.mute->load() > 0.5f;
    const bool soloed = t.solo != nullptr && t.solo->load() > 0.5f;
    if (muted)
        return 0.0f;
    if (anySolo && ! soloed)
        return 0.0f;
    return 1.0f;
}

void DrumEngine::triggerTrackInternal (int track, float velocity, float decaySeconds)
{
    if (track < 0 || track >= numTracks)
        return;

    auto& t = tracks[(size_t) track];

    DrumVoice* target = nullptr;
    for (auto& v : t.voices)
        if (! v.isActive()) { target = &v; break; }

    if (target == nullptr) // steal the oldest voice
    {
        target = &t.voices[0];
        for (auto& v : t.voices)
            if (v.getOrder() < target->getOrder())
                target = &v;
    }

    // Sampler mode: attach the track's sample (if loaded) to the voice;
    // otherwise detach so the procedural synthesis renders.
    const bool sampleMode = t.source != nullptr && t.source->load() > 0.5f;
    const SampleData* smp = t.samplePtr.load();
    target->setSample (sampleMode && smp != nullptr ? smp : nullptr);
    target->setDecayOverride (decaySeconds);

    target->trigger (velocity, triggerCounter++);
}

void DrumEngine::renderRange (juce::AudioBuffer<float>& buffer, int start, int count, bool anySolo)
{
    if (count <= 0)
        return;

    float* outL = buffer.getWritePointer (0, start);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, start) : outL;

    for (int t = 0; t < numTracks; ++t)
    {
        const float gain = trackGain (t, anySolo);

        // Muted/soloed-out tracks still render with zero gain so their
        // envelopes finish and voices free up (silent output, meter reads 0).
        auto& track = tracks[(size_t) t];
        for (auto& voice : track.voices)
            voice.render (outL, outR, count, gain);
    }
}

void DrumEngine::renderBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const int numSamples = buffer.getNumSamples();

    // Pop UI audition triggers (lock-free SPSC queue).
    while (triggerFifo.getNumReady() > 0)
    {
        int start1, size1, start2, size2;
        triggerFifo.prepareToRead (1, start1, size1, start2, size2);
        if (size1 > 0)
        {
            const auto e = triggerEvents[(size_t) start1];
            triggerTrackInternal (e.track, e.velocity, e.decaySeconds);
        }
        triggerFifo.finishedRead (size1 > 0 ? 1 : 0);
    }

    // Solo state for this block.
    bool anySolo = false;
    for (const auto& t : tracks)
        if (t.solo != nullptr && t.solo->load() > 0.5f)
            anySolo = true;

    // Sample-accurate MIDI on the drum channel.
    int pos = 0;
    for (const auto metadata : midi)
    {
        const auto m = metadata.getMessage();
        if (m.getChannel() != drumChannel)
            continue;

        const int offset = juce::jlimit (0, numSamples, metadata.samplePosition);
        if (offset > pos)
        {
            renderRange (buffer, pos, offset - pos, anySolo);
            pos = offset;
        }

        if (m.isNoteOn (true))
        {
            const int track = noteToTrack (m.getNoteNumber());
            if (track >= 0)
                triggerTrackInternal (track, m.getFloatVelocity());
        }
        else if (m.isController() && (m.getControllerNumber() == 120
                                      || m.getControllerNumber() == 123))
        {
            reset(); // all sound off / all notes off on the drum channel
        }
    }

    if (pos < numSamples)
        renderRange (buffer, pos, numSamples - pos, anySolo);

    // Publish per-track peaks for the UI meters.
    for (int t = 0; t < numTracks; ++t)
    {
        float peak = 0.0f;
        for (auto& voice : tracks[(size_t) t].voices)
            peak = juce::jmax (peak, voice.takePeak());
        trackPeaks[(size_t) t].store (peak);
    }
}

} // namespace Korv::Drums
