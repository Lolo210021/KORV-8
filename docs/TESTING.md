# KORV-8 — Testing

## Automated suite (Phase 1)

`Tests/StateTests.cpp` — console app linking the plugin's shared code.
Run: `./build/KORV-8-Tests_artefacts/Release/KORV-8-Tests` (exit 0 = pass).

Current coverage — **57 checks, all passing**:

| Group | Checks |
|---|---|
| Parameter layout | all 15 IDs exist, defaults in range |
| State round-trip | serialize → restore into a fresh processor; values match |
| State robustness | garbage blob, foreign XML root, newer-version state (best-effort load) |
| State migration | v1→v2 and v2→v3: old values restored, new parameters keep defaults |
| Audio rendering | no NaN/Inf, audible output, below full scale, voice active while held, release decay, voice freed |
| Polyphony | 20 simultaneous notes: finite output, ≤ 16 voices, all 16 allocated |
| Sample rates | clean render at 44.1 / 48 / 96 / 192 kHz |
| DSP: frequency accuracy | sine A4 measured at 440.0 Hz via zero-crossing count |
| DSP: filter stability | max resonance + drive + LP24: finite, bounded over 100 blocks |
| DSP: sources | sub oscillator + pink noise render audible, finite output |
| Master gain / metering | gain 1.0 audible, gain 0.0 silent, meters report real peaks |
| UI render (offscreen) | PixelButton renders; editor renders; nav bar + synth page paint pixels; PNG saved to /tmp/korv_editor_render.png |
| UI interaction | clicking SQR/LP24 pixel buttons changes the actual parameters (end-to-end through the component tree) |

## Plugin validation performed (Phase 1, on the dev machine)

- `auval -v aumu Kor8 Lolo` → **AU VALIDATION SUCCEEDED** (render tests at
  11025–192000 Hz and 64–4096 frames, channel tests, parameter setting and
  ramped scheduling, MIDI test).
- VST3: bundle structure verified (`Contents/MacOS`, `moduleinfo.json`,
  `PkgInfo`), ad-hoc signature present (arm64).
- Standalone: launched, stayed running, clean log, ad-hoc signature present.
- AU installed to `~/Library/Audio/Plug-Ins/Components/` for Logic Pro.

## Not yet covered (roadmap)

- DSP unit tests: oscillator frequency accuracy, filter stability at extreme
  resonance, FM/wavetable correctness (Phases 2–3).
- Sequencer tests: swing, probability, conditional triggers, P-locks,
  pattern switching (Phase 6).
- Logic Pro integration tests: transport sync, looping, tempo changes,
  repeated playback, automation (Phases 6, 10).
- CPU profiling with realistic loads (Phase 10).
- VST3 host validation in a real host (Cubase/Reaper) — only bundle-level
  checks so far.

## Adding tests

Add checks to `Tests/StateTests.cpp` using the `check(condition, message)`
helper; the suite returns a non-zero exit code on any failure, so it can be
wired into CI. DSP-level tests should instantiate `Korv::SynthEngine`
directly (or the processor) and render offline, as the existing audio tests do.
