# KORV-8 — DSP Notes

## Oscillators (Phase 1)

- **Saw / Square**: PolyBLEP band-limited. The PolyBLEP residual corrects
  the discontinuity at each phase wrap, reducing aliasing to a low level.
- **Sine**: inherently band-limited (`std::sin`).
- **Triangle**: continuous waveform, naive generation. Aliasing is mild
  (triangle harmonics fall off as 1/n²) but present at high notes.
  *Known limitation* — a band-limited triangle (integrated PolyBLEP or
  mipmapped wavetable) is scheduled for Phase 2.

## Filter

- `juce::dsp::StateVariableTPTFilter<float>`, low-pass mode, per voice.
- Topology-preserving-transform design: stable at high resonance and
  when modulated (unlike naive SVF implementations).
- Cutoff is smoothed per sample (20 ms `SmoothedValue`); resonance is
  updated per block. Filter coefficients are **never** re-prepared in the
  audio callback (a bug present in the LOLO prototype, now fixed).
- Phase 2 adds: 12/24/36 dB low-pass, high-pass, band-pass, notch,
  drive/saturation, key tracking, filter envelope amount.

## Envelopes

- `juce::ADSR` per voice; parameters re-read from atomics every block, so
  envelope changes apply to held notes (the prototype only sampled them at
  note-on).

## Gain staging

- Per-voice gain: `velocity × volume × 0.1` — 16 full-scale voices sum to
  at most 1.6 before the master stage.
- Master stage: soft-knee clipper, perfectly transparent below |x| = 0.8,
  `tanh`-compressed above. This guarantees no nasty digital wrap clipping
  in Phase 1. The Mixer phase (7) replaces it with proper bus gain staging
  and meters.

## Voice management

- 16 voices, allocated at construction.
- Steal order: releasing voices first, then oldest note.
- Same-note retrigger: the old voice fades out over 256 samples (~5 ms)
  when a free voice is available, avoiding phase-reset clicks.
- *Known limitation*: when all 16 voices are busy and the steal victim is
  the same note, the steal is immediate and may click. A dedicated
  fade-on-steal overflow mechanism is scheduled for Phase 2.

## MIDI

- Sample-accurate: the block is split at each MIDI event position.
- Handled: note on/off (vel 0 = off), pitch bend (±2 semitones),
  CC64 sustain pedal (with sustained-note release on pedal-up),
  CC1 mod wheel (stored for Phase 3), CC120/123 all-sound-off/all-notes-off.

## Real-time safety

Verified by construction (see ARCHITECTURE.md): no allocation, locks,
filesystem or GUI calls in `processBlock`; denormal protection via
`juce::ScopedNoDenormals`; tested at 44.1/48/96/192 kHz.

## CPU performance

Not yet benchmarked — profiling tools and measured numbers come with
Phase 10 (spec §16). No benchmark figures are claimed at this stage.
