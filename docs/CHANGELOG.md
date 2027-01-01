# KORV-8 — Changelog

## [0.16.0] — New track layout, black transport banner, small DMG (2027-01-09)

### Transport & compact UI
- Header console is now a big pure-black banner with large pixel-font
  PLAY/STOP buttons (PixelButton::pixelText).
- Compact default window 1280x860 (min 1180x840), tighter drum panel.
- Simpler sound choice: the SOUND button displays the current track
  sound name; each click cycles that track's one-shots (per-track index).
- Mini preset browser in the console: PRV/NXT buttons next to the
  preset display (step within the current category).

### New track layout (user request)
- Tracks are now: KICK, BASS, CLAP, HAT-C, PAD, LEAD, LEAD 2, BASS 2
  (2 bass, 1 pad/nappe, 2 lead). SNARE, HAT-O, PERC-A/B and FLEX removed.
- New DSP kinds Bass/Pad/Lead with a shared PolyBLEP oscillator
  (saw/tri/square/sine): bass = pitch envelope + sub octave,
  pad = slow attack + detuned 3-osc stack (ATTACK/DETUNE params),
  lead = pitch envelope. New parameter IDs drum.bass/bass2/pad/lead/lead2.*
  (old states keep defaults; unknown IDs are skipped on preset load).
- 23 individual track one-shots (5 kicks, 2 claps, 2 hats, 4+2 bass,
  3 pad, 3+2 lead); factory library now 64 presets, all distinct.
- Demo pattern updated: offbeat rolling BASS 2, pad swell, lead stabs.

### Small DMG with arrow
- New minimal DMG: KORV-8.app + fleche.png arrow + Applications symlink
  in a small window (no empty artwork background). Published as GitHub
  release v0.16.0; the old v0.15.0 DMG asset was removed.
- Note: this Finder still refuses background pictures, so the arrow
  ships as an image file positioned between the icons.

## [0.15.0] — Unified console, individual drum sounds, DMG release (2027-01-09)

### Unified header console
- Everything that was in the separate top bar now lives in ONE hardware
  console together with the engine screen (ANALOG + FM): logo, engine
  display, preset display, BPM -/+ buttons, PLAY/STOP, pattern selection,
  PRESETS button, SYNTH/SEQUENCEUR selector and master section.
- DRUMS page renamed **SEQUENCEUR**.

### Individual drum sounds (kits removed)
- The 7 kit presets are gone. Each track has a **SOUND >** button on the
  SEQUENCEUR page that cycles through that track's factory one-shots and
  loads them directly (verified by UI test).
- 17 drum one-shots: 5 kicks (Deep/Punch/Rolling/Minimal/Distorted),
  2 snares, 2 claps, 3 hats, 3 toms/percs, 2 tribal flex sounds.
- Factory library: 58 presets, all distinct and render-tested.

### Drum DSP (groove techno research applied)
- PERC-A and PERC-B now have a **pitch envelope** (PUNCH + PITCH DEC
  params, new parameter IDs, old states keep defaults) so they play
  tuned, punchy techno toms — verified: attack 689 Hz falling to 198 Hz.
- Clap default decay shortened 0.25 s -> 0.12 s; new Short/Tight Clap
  one-shots. Research: docs/research/groovy-techno.md (Yanamaste,
  ÜBERKIKZ; "future606" not identifiable, general groove principles used).

### Logo, icon & DMG
- New pixel logo assets: Assets/Logo.png, Assets/icon.icns (standalone
  app icon injected post-build), Assets/dmg_artwork.png.
- **KORV-8.dmg** (5.2 MB) published as GitHub release **v0.15.0**:
  contains the signed standalone app, an Applications symlink and the
  custom artwork. Known limitation: this macOS/Finder version refuses
  `set background picture` (-10006), so the artwork ships as a file in
  the DMG window instead of a Finder background.

## [0.14.1] — Dark grey palette restored (2027-01-09)

User feedback: strict pure black & white was too harsh. Restored the
subtle dark-grey monochrome palette — background #080808, panels
#111111 / #1C1C1C, borders #454545, secondary text #B0B0B0, labels
#D0D0D0, disabled #666666 — while keeping white active accents and
readable text. All v0.14.0 features (tempo buttons, factory samples,
shorter kicks, no Acid category) are unchanged. 204/204 tests pass,
auval AU VALIDATION SUCCEEDED.

## [0.14.0] — Tempo buttons, pure black & white UI, factory samples (2027-01-09)

### Tempo control (bug fix)
- The top bar had a BPM display but no way to change the internal
  tempo. Added **− / + buttons** next to the BPM readout, wired to
  `Groovebox::setInternalBpm()` (clamped 20–300 BPM) — covered by tests
  (120 → 121 → 120).

### Pure black & white interface
- Theme palette reduced to strict black (#000000) and white (#FFFFFF):
  no intermediate greys. Panels, borders, text, knobs and step buttons
  all render in pure B/W.

### Acid category removed
- "Acid" category and its 8 presets deleted from the factory library
  (60 → 52 presets). Tests updated accordingly.

### Shorter kit kicks
- Kit kick decays shortened (Hardgroove 0.18 s, Deep Techno 0.25 s,
  Industrial 0.2 s, Minimal 0.14 s, 808 0.3 s, 909 0.2 s, Groovy Funky
  0.16 s) and default kick decay 0.4 s → 0.25 s for punchier low ends.

### Royalty-free factory samples
- New `Source/Drums/FactorySamples.h`: eight one-shot samples
  (kick/snare/clap/hats/percs/flex) **synthesized in memory at
  startup** — 100% created for KORV-8, no third-party rights, no audio
  files. Every track's SAMPLE source works out of the box; user WAV
  imports still replace them.

## [0.13.0] — Audible P-Locks & app installed in /Applications (2027-01-09)

Parameter locks now actually change the sound, and the standalone app
is installed in the Applications folder.

### Audible P-Locks (drum tracks)
- In P-LOCK mode, clicking a step captures the track's current **decay**
  value as that step's override; clicking again clears it.
- Locked steps queue their decay override through the lock-free trigger
  path and each voice applies it for its own envelope — verified
  audibly: short locked decay leaves the tail silent (~0.0003 peak),
  long locked decay keeps it audible (~0.42 peak) ~450 ms after the hit.
- Status readout shows "P-LOCK DECAY" mode. Synth-lane and other
  parameters can join the lock system in later phases.

### Standalone app
- `KORV-8.app` installed in `/Applications` (ad-hoc signed, ready to
  launch as a groovebox).

## [0.12.0] — Readability-focused interface redesign (2027-01-08)

Interface redesign pass focused on readability while keeping the
monochrome pixel-art hardware identity. Design research applied
(Elektron-style consistent knob/value alignment, strong visual
feedback, flat hierarchy).

### Readability
- Parameter labels: 12 px bold with a brighter label colour (#D0D0D0);
  secondary text brightened (#B0B0B0); borders strengthened (#454545).
- Panel captions 12 px, button text 13 px, display subtexts 12 px,
  preset list 14 px.
- More breathing room: larger gaps and panel padding throughout.
- Top bar: group separators for a clean visual hierarchy.

### Sequencer
- Larger step cells (56 px) with beat-marker ticks on every 4th step
  (1, 5, 9, 13) for hardware-style orientation.

### Assets
- All visual assets are created in-house: custom 3x5 PixelFont, pixel
  components, logo and palette — no third-party assets.

## [0.11.0] — Standalone groovebox focus, retuned kits & new presets (2027-01-07)

KORV-8 is now positioned primarily as a **standalone techno groovebox
application** (AU/VST3 remain available for DAWs). **60 factory presets**,
all test-verified distinct and audible.

### Kits retuned (kicks were too heavy/boomy)
- All kit kicks retuned following punchy-kick design rules: fundamental
  raised above 60 Hz, shorter pitch/amp tails, click + punch forward,
  less drive and brighter tone (Hardgroove, Deep Techno, Industrial,
  Minimal kits + Deep/Distorted Kick one-shots).
- **New kits**: 808 Kit (controlled 808 character), 909 Kit (punchy
  electronic), Groovy Funky Kit (syncopated, panned percussion).
  Minimal Kit kick tightened.

### New presets
- Punchy Acid, Groovy Sub Bass, Funky Claw Stab, Deep Dub Keys,
  Industrial FM Bass, Warehouse Lead — all verified audible and distinct.

### Standalone
- README now documents the standalone groovebox workflow: build
  `KORV-8_Standalone`, press PLAY for the factory techno demo groove,
  program steps, switch kits, play synth via computer keyboard/MIDI.

## [0.10.0] — Sampler engine: WAV import & sample playback (2027-01-06)

Each of the 8 drum tracks can now play samples instead of (or as an
alternative to) its procedural synthesis. **198 automated checks
passing**; AU re-validated.

### Added
- **Sampler engine** (`Source/Drums/SampleData.h` + DrumVoice sample
  mode): WAV decoding on the message thread only (never in the audio
  callback), linear-interpolated playback with resampling from any
  common file sample rate, pitch (±24 st), one-shot/loop modes and
  reverse playback. Stereo files are downmixed; track pan applies.
- **Per-track source selection**: SYNTH / SAMPLE buttons on the DRUMS
  page, plus LOAD (WAV file chooser), sample name/frame readout and a
  sample pitch knob. 32 new parameters (state v8): per-track `source`,
  `sampPitch`, `sampLoop`, `sampReverse`.
- **RT-safe sample sharing**: loaded samples are kept alive by the
  engine; the audio thread uses raw pointers with atomic loads — no
  locking, no allocation, no file I/O in the callback.
- **State v8**: sample file paths serialize in a SAMPLES subtree and
  reload on project open; missing files are skipped with a debug note.
- **Factory sample assets** (`Assets/FactorySamples/`): kick, snare and
  hat WAVs synthesized for KORV-8 (no third-party copyrighted material).
  Users can import their own freely-licensed (e.g. CC0) WAVs via LOAD.

### Verified
- WAV load, missing-file error reporting, audible sample playback
  (peak 0.464), synth source still works after loading a sample, and
  full state round-trip restoring the sample and its path.

## [0.9.0] — Working step sequencer: drums + synth bassline (2027-01-05)

The sequencer now actually makes sound. **190 automated checks passing**;
AU re-validated.

### Added
- **Sequencer audio engine**: when the transport runs, active steps fire
  before each rendered block — drum tracks trigger their procedural
  voices, the synth lane starts synth notes with a half-step auto-release
  gate. Block-quantized timing (constant offset, no jitter);
  sample-accurate scheduling is a later phase.
- **Synth sequencer lane**: a 9th "SYNTH" entry in the bottom track
  selector. Steps hold per-step MIDI notes, shown on the step cells in
  pixel font and editable with the mouse wheel.
- **Groovebox v2**: 9 lanes × 8 patterns × 64 steps of atomic step data,
  per-step synth notes, lock-free trigger queues (drum bitmask + synth
  note) consumed by the processor.
- **Factory demo pattern** (pattern 1): a real techno groove —
  four-on-the-floor kick, clap on 2 & 4, offbeat closed/open hats,
  percussion accents and an A1 acid bassline on the synth lane. Press
  PLAY and it grooves immediately.
- New `SynthEngine::triggerNote()` (shared by MIDI and the sequencer)
  with sequenced gate support in the voice.

## [0.8.0] — Multi-oscillator bank & expanded preset library (2027-01-04)

Three independent band-limited oscillators per voice, each with waveform,
tune (±24 st), fine (±50 cents) and level. Oscillators 2/3 default to
level 0, so every v1–v6 patch and preset sounds bit-identical after the
upgrade. **184 automated checks passing**; AU re-validated; 51 factory
presets (8 new multi-oscillator patches).

### Added
- **Oscillator bank DSP** (`SynthEngine::Voice`): shared `renderOsc()`
  (PolyBLEP saw/square, integrator triangle, sine) drives 3 independent
  oscillator states; per-block frequency ratios from tune + fine.
  Oscillator 1 keeps its original parameter IDs (`waveform`, `oscLevel`)
  and gains `osc1Tune`/`osc1Fine`.
- **10 new parameters** (state v7, optional children — old states load
  unchanged): osc1Tune, osc1Fine, and osc2/osc3 wave/tune/fine/level.
- **SYNTH page oscillator selector**: OSC 1 / OSC 2 / OSC 3 hardware
  buttons; the WAVEFORM buttons and the LEVEL/TUNE/FINE knobs re-bind to
  the selected oscillator (same binding pattern as the drum tracks).
  SUB / NOISE / GLIDE remain global.
- **8 new factory presets** using the bank: Triple Saw Stack, Supersaw
  Lead, Octave Square Bass, Dual Sine Pad, Acid Dual Drive, FM Analog
  Stack, Glass Arp, Warehouse Sub Stack — all test-verified audible and
  distinct (51/51).

### Verified (behavior tests)
- Osc 1 tune +12 st: zero crossings 659 → 1318 (exactly ×2).
- Osc 2 alone at +12 st: 1318 crossings (audible, in tune).
- Osc 3 alone at 0 st: 659 crossings (note pitch).
- All oscillator levels 0: silence; new params default to 0 (epsilon-
  tolerant APVTS comparison).

## [0.7.0] — Pixel-art design system & hardware groovebox layout (2027-01-03)

Complete UI design system overhaul: strict monochrome pixel-art identity,
a hardware-style single-screen layout with the 16-step sequencer permanently
at the bottom. **No DSP sound changes.** 171 automated checks passing;
AU re-validated; website screenshots regenerated.

### Design system
- New strict palette: #080808 / #111111 / #1C1C1C / #393939 / #F2F2F2 /
  #999999 / #FFFFFF (Theme.h).
- Two typographies: custom 3×5 PixelFont for BPM, engine names, step
  numbers, knob values and status readouts; condensed industrial system
  sans (Avenir Next Condensed / Arial Narrow) for labels and menus.
- PixelKnob now draws its value readout in the pixel font (no JUCE text
  box); PixelStepButton step numbers in the pixel font; new PixelIndicator
  LED component; repaint-only-on-change setters for light animations.

### Hardware layout (no more tabs)
- Top bar: KORV-8 logo, current preset name, BPM (host or internal),
  PLAY/STOP transport, pattern </> selector (8 patterns), PRESETS button,
  master fader + meters.
- Center: one engine mini-screen ("ANALOG + FM" / "DRUM ENGINE" /
  "PRESET BROWSER") with hardware SYNTH/DRUMS selector buttons beside it;
  the selected engine's controls below. PRESETS opens the browser view.
- Bottom: the 16-step sequencer strip is always visible — track selector
  (8 tracks), 16 pixel step cells (click to toggle, P-LOCK mode to toggle
  lock dots), animated playhead, pattern/step readout, voice counter,
  per-track activity LEDs, P-LOCK/CLEAR buttons and a status line
  (sample rate · block size · host state).

### Functional additions (no sound generated yet)
- New `Korv::Groovebox` state (Source/Sequencer/Groovebox.h): transport
  clock (16th notes, follows host BPM or internal 120), 8 patterns ×
  8 tracks × 64 steps of step/lock data. Advanced from processBlock with
  atomics only — zero allocation, zero audio impact. Audio triggering of
  steps is the future sequencer engine phase.
- Preset favorites: FAV button, favorites markers in the list, virtual
  "Favorites" category, persisted in Favorites.xml.
- Preset change feedback: short inverted flash on the preset display.

### Fixed
- XML preset/favorites files are now written with JUCE 9's atomic
  `XmlElement::writeTo (File)` — manual FileOutputStream writes could
  concatenate documents on re-save (latent user-preset corruption).
- Editor child-coordinate bug: sequencer strip indicators now parented
  to the strip so they lay out in the right place.
- Sample rate stored explicitly in the processor (getSampleRate() is 0
  when prepareToPlay is called directly, e.g. in tests).

### Website captures
- `docs/screenshots/korv-8-synth.png`, `korv-8-drums.png`,
  `korv-8-presets.png` (1400×940) regenerated by the test suite.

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
