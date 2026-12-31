# KORV-8 — Changelog

## [0.1.0] — Phase 1: Core Audio Foundation (2026-12-31)

First working milestone. Builds AU + VST3 + Standalone on Apple Silicon
with JUCE 9.0.7; all automated tests pass; AU validated with `auval`.

### Added
- Plugin processor: stereo instrument bus, MIDI input, APVTS parameters.
- Parameter architecture: 8 stable, versioned parameter IDs (waveform,
  cutoff, resonance, ADSR, volume).
- State management: plain-XML format with explicit version attribute and
  migration pipeline; robust against corrupt/foreign/newer states.
- Synthesis engine (`Source/Audio/SynthEngine`): 16 voices, PolyBLEP
  saw/square + triangle + sine, ADSR, resonant TPT low-pass filter,
  pitch bend (±2 st), sustain pedal, sample-accurate MIDI, voice stealing
  with fade-on-retrigger, per-voice parameter smoothing, master soft clipper.
- UI: monochrome design system (palette + pixel-arc rotary LookAndFeel),
  top bar with pixel logo, 7-page navigation, SYNTH page with live
  controls and real-time voice-count display; unimplemented pages show
  explicit roadmap placeholders.
- Automated test suite: 31 checks (parameters, state, audio, polyphony,
  sample rates) — all passing.
- Documentation set: README, BUILDING, ARCHITECTURE, DSP_NOTES, TESTING,
  Phase0-AUDIT.

### Verified
- `auval -v aumu Kor8 Lolo`: AU VALIDATION SUCCEEDED.
- VST3 bundle structure + ad-hoc signature verified.
- Standalone smoke test passed.

### Known limitations
- Triangle oscillator is not yet band-limited (Phase 2).
- Immediate voice steal can click in the all-voices-busy same-note edge
  case (Phase 2).
- Only low-pass filter, no filter envelope/keytracking/drive yet (Phase 2).
- No FM, wavetable, unison, glide, modulation matrix, arpeggiator (Phase 3).
- No drum engine, sampler, sequencer, mixer, effects, presets yet
  (Phases 4–9). Navigation pages for these are labeled placeholders.
- Windows and Intel macOS builds untested.
- No CPU benchmarks measured yet (Phase 10).
- Bundles are ad-hoc signed: local use only, no distribution.

## Roadmap (from master spec §19)

- Phase 2 — Analog synthesis depth (band-limited osc, filter modes, glide, unison)
- Phase 3 — Advanced synthesis (FM, wavetable, modulation matrix, arpeggiator)
- Phase 4 — Drum synthesis (8 tracks)
- Phase 5 — Sampler
- Phase 6 — Sequencer (steps, P-locks, probability, swing, microtiming)
- Phase 7 — Mixer and effects
- Phase 8 — Complete UI (PixelKnob/PixelButton component set)
- Phase 9 — Presets and polish
- Phase 10 — Final validation (AU/VST3/Logic, CPU profiling, stability)
