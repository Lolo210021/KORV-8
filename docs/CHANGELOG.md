# KORV-8 — Changelog

## [0.6.0] — Drum engine, DRUMS page, simplified monochrome UI & drum presets (2027-01-02)

First fully procedural drum machine inside KORV-8, a real DRUMS page,
a simplified 5-section navigation, and drum kits in the preset library.
**153 automated checks passing**; AU re-validated (`auval` succeeded).

### Added
- **Drum engine** (`Source/Drums/`): 8 independent tracks (KICK, SNARE,
  CLAP, HAT-C, HAT-O, PERC-A, PERC-B, FLEX), each with genuine procedural
  DSP — kick with pitch envelope + click + drive + tone filter, snare
  (tone + noise), clap (multi-burst sequencer), hats (6-square metallic
  bank, 808-style inharmonic ratios), FM percussion (PERC-A), tuned
  bell-ratio metallic percussion (PERC-B) and a flexible tonal/noise
  generator (FLEX). 4 voices per track, steal-oldest.
- **Triggering**: MIDI channel 10 only (notes 36/38/39/42/46/45/48/50),
  plus an RT-safe SPSC FIFO for UI triggers. CC120/CC123 on channel 10
  resets all drum voices. Channel-1 notes never touch the drums (tested).
- **Per-track mixer params** (DAW-automatable): volume, pan, mute, solo.
  Muted/soloed-out tracks keep rendering at zero gain so envelopes finish.
- **DRUMS page**: pixel track selector (8 tracks), TRIGGER button, live
  per-track meter, VOLUME/PAN knobs, MUTE/SOLO, and up to 7 synthesis
  knobs rebound per track (real SliderAttachments, not mockups).
- **Simplified navigation**: MIXER, MODULATION and PERFORMANCE sections
  removed — 5 sections remain: SYNTH, DRUMS, SEQUENCER, FX, PRESETS.
- **Strictly monochrome UI verified** (palette #080808/#111111/#191919/
  #444444/#FFFFFF/#AAAAAA only) and condensed industrial typography
  (Avenir Next Condensed on macOS, Arial Narrow on Windows, default sans
  fallback). Elektron's actual typefaces are proprietary and are NOT
  copied; the custom 3×5 PixelFont handles numeric/status displays.
- **Preset library → 43 presets**: drum parameters (volume/pan + all
  synthesis params, mute/solo excluded) are now part of presets; new
  "Drums" category with 4 full kits (Hardgroove, Deep Techno, Industrial,
  Minimal) and 4 one-shots (Deep Kick, Distorted Kick, Tight Snare,
  Metallic Hat), plus 3 new synth presets (Liquid Acid, Hypnotic Stab,
  Echo Texture).
- State v6 (all `drum.*` parameters as optional children; v1–v5 states
  load unchanged with drum defaults).

### Fixed
- **UTF-8 mojibake in UI texts**: JUCE's `String (const char*)`
  constructor is ASCII-only; middle-dot separators now go through
  `String::fromUTF8` (helper `Korv::Theme::middot()`).

### Verified (behavior tests)
- All 8 drum tracks render audible, finite audio from their MIDI note.
- UI trigger FIFO produces sound; mute silences the track (peak < 1e-6).
- Kick pitch envelope measured: crossing rate 172 Hz → 52 Hz (falls as
  designed); kick pitch parameter changes tone (crossings 7 → 24).
- DRUMS page renders offscreen (10k+ lit pixels) and is visually
  inspected; SYNTH page re-verified after the typography change.

## [0.5.0] — FM engine, filter envelope & refined preset library (2027-01-01)

Real FM synthesis and filter modulation, plus a refined/expanded preset
library. All formats rebuilt; **127 automated checks passing**; AU
re-validated (`auval` succeeded); new SYNTH layout verified by render.

### Added
- **FM engine** (2 operators, DX-style phase modulation): carrier +
  modulator with ratio (0.25–16), modulation index (0–12), modulator
  feedback (0–0.95) and an exponential index envelope (amount + decay).
  Capable of bells, metallic tones, FM basses and stabs. New FM panel
  on the SYNTH page (6 pixel knobs).
- **Filter envelope**: bipolar amount (±4 octaves) with exponential
  decay — the classic acid "squelch" and pluck behaviors. Cutoff is
  clamped below Nyquist per sample for stability at extreme settings.
- **Oscillator level** parameter: balances the analog oscillator against
  the FM source (pure-FM patches set it low).
- **Preset library refined and expanded to 32 presets**: all existing
  presets re-tuned with the filter envelope (acid squelch, plucks, dub
  chords), plus 8 new FM presets — FM Bell, Metallic FM Lead, FM Bass,
  Glass Pad, FM Stab, Acid FM, Dub FM Chord, FM Pluck. Every preset is
  test-verified: loads, renders audible finite audio, distinct.
- State v5 (9 new optional parameters; old patches sound identical:
  fmLevel = 0, filterEnvAmount = 0, oscLevel = 1 — migration tested).
- New SYNTH layout (1280×760): OSCILLATOR | FM ENGINE | OUTPUT on top,
  FILTER (with env knobs) | AMP ENVELOPE below.

### Verified (DSP behavior tests, not just "it compiles")
- FM index 0 → pure sine carrier measured at 439.3 Hz (A4 = 440).
- FM index 8 / ratio 2 → zero crossings 659 → 5928 (real sideband
  enrichment).
- Filter envelope → brightness ratio 7.08 early-vs-late (opens then
  closes); 1.14 without envelope (steady).
- All 32 factory presets load + render audible + are distinct.

## [0.4.0] — Preset system & integrated preset browser (2026-12-31 / 2027-01-01)

Complete preset workflow inside the plugin — no AU folder or host browser
needed. All formats rebuilt; **104 automated checks passing**; AU
re-validated (`auval` succeeded); PRESETS page verified by offscreen render.

### Added
- **PresetManager** (`Source/Core/PresetManager`): factory library compiled
  in + user presets as human-editable XML files in
  `~/Library/Application Support/KORV-8/Presets/*.korvpreset`.
  Patch values stored denormalised (`cutoff=800,resonance=6,...`),
  loaded through each parameter's NormalisableRange (choice params stored
  as option index). masterGain intentionally excluded from patches.
- **Factory library: 24 curated presets** across 8 categories — Acid (4),
  Bass (3), Dub Techno (3), Funky Techno (3), Hardgroove (3), Industrial (3),
  Leads (3), Pads (3). Every preset is verified by automated tests to
  load, render audible finite audio, and be distinct from all others.
  ("Drums" category arrives with the drum engine — no empty categories.)
- **PRESETS page**: category selector (8 pixel buttons), preset list with
  pixel-styled rows (white square marker = user preset), click-to-load for
  fast audition, PREV/NEXT with wrap-around, SAVE (name field + current
  category), DEL (user presets only; factory presets protected).
- **Current preset name always visible**: dedicated display in the top bar
  + large display on the PRESETS page; persisted in the plugin state
  (state v4, additive "preset"/"presetCategory" attributes, v3→v4
  migration tested).
- **MonoLookAndFeel**: editor-level monochrome look for standard JUCE
  widgets (ListBox, TextEditor, PopupMenu, AlertWindow) so no default
  grey widget ever shows through.

### Notes
- JUCE 9 API adaptation: ListBox selection notifications are delivered to
  the ListBoxModel (`selectedRowsChanged`), not the ListBox.

## [0.3.0] — UI redesign Phase 1: pixel component library & visual redesign (2026-12-31)

Complete visual redesign per the groovebox upgrade spec. All formats
rebuilt; **57 automated checks passing**; AU re-validated (`auval`
succeeded); live UI verified by screenshot.

### Added
- **Pixel component library** (`Source/UI/Components/`), all reusable:
  PixelKnob (pixel ring + segmented arc + square pointer, SHIFT fine-drag,
  double-click reset, full automation via juce::Slider base), PixelButton,
  PixelFader, PixelMeter (peak-hold), PixelWaveform, PixelEnvelope,
  PixelDisplay (LCD-style), PixelPanel, PixelStepButton (sequencer-ready:
  active/accent/playing/selected/P-lock/probability states),
  PixelTrackSelector.
- **PixelFont**: built-in 3x5 pixel font renderer for BPM/status/track
  readouts; modern sans-serif kept for parameter names and values
  (readability rule).
- **Redesigned shell**: pixel-logo top bar with host BPM/sync status
  display, master fader + L/R output meters (real measured peaks),
  8-section navigation (SYNTH, DRUMS, SEQUENCER, MIXER, FX, MODULATION,
  PERFORMANCE, PRESETS).
- **Redesigned SYNTH page**: pixel button groups for waveform / filter
  type / noise color (two-way bound to choice parameters, DAW automation
  included), pixel knobs, live waveform + ADSR envelope displays, voice
  readout.
- **New real functionality**: masterGain parameter (state v3, v2→v3
  migration tested), per-block output peak metering, host BPM/playing
  status exposed lock-free to the UI.
- **UI test infrastructure**: offscreen editor rendering to PNG +
  pixel-level assertions, end-to-end button-click → parameter tests.

### Fixed
- Editor layout bug: components created in the constructor after
  `setSize()` never received bounds (resized() only re-runs on size
  changes). `setSize()` now runs last; regression covered by the nav-bar
  render test.

### Deliberately deferred (no mock controls shown)
- Transport (play/stop), swing, pattern/bank selection, project name:
  require the sequencer/song engine (upgrade phases 4/7). Top bar shows
  only controls with real backing: master volume, host BPM/sync, meters.
- DRUMS/SEQUENCER/MIXER/FX/MODULATION/PERFORMANCE/PRESETS pages remain
  explicitly labeled placeholders until their engine phases land.

## [0.2.0] — Phase 2, part 1: Analog synthesis depth (2026-12-31)

Builds on 0.1.0; all formats rebuilt, 43 automated checks passing,
AU re-validated with `auval` (validation succeeded).

### Added
- **Band-limited triangle oscillator**: generated by integrating a
  PolyBLEP square through a leaky integrator (~20 Hz DC blocker).
  All four waveforms are now anti-aliased.
- **Multimode filter**: LP 12 dB, LP 24 dB (cascaded TPT), HP 12 dB,
  BP 12 dB, selectable per patch.
- **Filter drive**: pre-filter `tanh` saturation with level compensation.
- **Sub oscillator**: sine one octave below, follows portamento.
- **Noise source**: white or pink (Paul Kellet filter), own level control.
- **Portamento (glide)**: new notes glide from the previous note's pitch;
  one-pole smoother, 0–1 s.
- 6 new stable parameter IDs; **state version bumped to 2** with a
  working v1→v2 migration path (legacy states load, new parameters keep
  defaults) — covered by tests.
- SYNTH page extended: filter type + noise color selectors, DRIVE, SUB,
  NOISE, GLIDE knobs.

### Verified
- 43/43 automated checks pass, including new DSP tests: oscillator
  frequency accuracy (measured 440.0 Hz for A4), filter stability at max
  resonance + drive + LP24 over 100 blocks, sub+noise rendering,
  v1→v2 state migration.
- `auval -v aumu Kor8 Lolo`: AU VALIDATION SUCCEEDED.

### Fixed
- Documented install pitfall: copying a new build over an existing
  installed bundle can produce an invalid code signature at load time
  (SIGKILL "Code Signature Invalid"); always `rm -rf` the old bundle
  first (see BUILDING.md).

### Still missing from Phase 2 (part 2)
- Unison, mono/legato modes, filter envelope + key tracking, configurable
  voice count, 36 dB filter mode.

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
