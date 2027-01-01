# KORV-8

Professional hybrid synthesizer & drum machine — C++20 / JUCE 9 / AU / VST3 / Standalone.

KORV-8 is a unified electronic music instrument for techno, hardgroove, acid,
dub, industrial and experimental electronic music: a hybrid synthesizer
(analog-style + FM + wavetable), an 8-track drum machine (synthesis + sampler),
a hardware-inspired step sequencer with parameter locks, a modulation matrix,
a professional effects architecture, and a complete preset/project system.

**Current status: v0.11.0 — KORV-8 is a complete techno groovebox:
standalone app + AU/VST3 plugin, working step sequencer (drums + synth
bassline), sampler, 3-oscillator synth, FM, 60 factory presets and kits
(808, 909, Groovy Funky, Minimal, Hardgroove, Deep Techno, Industrial).**

## Standalone groovebox

KORV-8 is primarily a **standalone groovebox application** — no DAW
required. Build and run it with:

```bash
cmake --build build --target KORV-8_Standalone -j 10
open build/KORV-8_artefacts/Release/Standalone/KORV-8.app
```

Workflow: press **PLAY** — the factory techno demo pattern (pattern 1)
grooves immediately. Program steps on the bottom 16-step strip (click to
toggle, mouse wheel edits synth-lane notes), switch kits in the PRESETS
browser, and play the synth with the computer keyboard or a MIDI
controller (drums on MIDI channel 10). The AU/VST3 plugin remains
available for Logic Pro and other DAWs.
See [docs/CHANGELOG.md](docs/CHANGELOG.md) for what is implemented and tested,
and [docs/Phase0-AUDIT.md](docs/Phase0-AUDIT.md) for the initial audit.
Website captures: [docs/screenshots/](docs/screenshots/).
Factory samples: [Assets/FactorySamples/](Assets/FactorySamples/).

## Implemented so far

- **Phase 1 — core foundation**: processor, APVTS parameters, versioned
  XML state with migration pipeline, RT-safe 16-voice engine, tests,
  AU/VST3/Standalone builds.
- **Phase 2.1 — analog depth**: band-limited triangle, multimode filter
  (LP12/LP24/HP/BP) with drive, sub oscillator, white/pink noise,
  portamento.
- **Upgrade Phase 1 — pixel UI redesign**: reusable pixel component
  library, redesigned top bar, 8-section navigation, pixel-styled pages.
- **Preset system (v0.4.0)**: PresetManager, user presets as editable XML,
  integrated PRESETS page (categories, list, click-to-load, PREV/NEXT,
  SAVE/DEL), current preset name always visible and persisted.
- **FM engine + filter envelope (v0.5.0)**: 2-operator DX-style FM
  (ratio, index, feedback, index envelope), bipolar filter envelope
  (±4 octaves), oscillator level; new FM panel and filter-env knobs.
- **Drum engine + DRUMS page (v0.6.0)**: 8 procedural drum tracks
  (kick/snare/clap/hats/FM perc/metallic perc/flex) triggered on MIDI
  channel 10 or via an RT-safe UI FIFO; per-track volume/pan/mute/solo;
  real DRUMS page with track selector, trigger button, live meter and
  per-track synthesis knobs. Navigation simplified to 5 sections
  (SYNTH, DRUMS, SEQUENCER, FX, PRESETS); strictly monochrome UI with
  condensed industrial typography + custom pixel font.
- **Preset library (v0.6.0)**: 43 curated presets — synth categories
  (Acid, Bass, Dub Techno, Funky Techno, Hardgroove, Industrial, Leads,
  Pads) plus a **Drums** category with 4 full kits and 4 one-shots.
  Drum parameters are included in preset save/load.
- Automated test suite (**153 checks**): parameters, state round-trip and
  v1→v6 migrations, robustness, audio rendering, polyphony, sample rates,
  DSP behavior (FM sidebands, filter envelope brightness, frequency
  accuracy, filter stability, drum pitch envelope), drum engine (all
  8 tracks audible, mute, channel split, UI FIFO), master gain/metering,
  offscreen UI rendering (SYNTH/DRUMS/PRESETS pages), end-to-end UI
  interaction, full preset workflow.

## Building

See [docs/BUILDING.md](docs/BUILDING.md). Short version:

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 10
./build/KORV-8-Tests_artefacts/Release/KORV-8-Tests   # run tests
```

Requires JUCE (9.0.7 tested) — by default expected at `~/Downloads/JUCE`,
override with `-DKORV_JUCE_DIR=/path/to/JUCE`.

## Documentation

| File | Contents |
|---|---|
| [docs/Phase0-AUDIT.md](docs/Phase0-AUDIT.md) | Repository & prototype audit, environment, risks |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Module map, state format, real-time contract |
| [docs/BUILDING.md](docs/BUILDING.md) | Dependencies, build, installation, Logic Pro setup |
| [docs/DSP_NOTES.md](docs/DSP_NOTES.md) | Oscillators, filter, gain staging, known limitations |
| [docs/TESTING.md](docs/TESTING.md) | Test suite, auval results, how to extend |
| [docs/CHANGELOG.md](docs/CHANGELOG.md) | Version history and implementation status |

## License

Source code © Lolo Audio. Built with JUCE (GPLv3 — keep the JUCE splash
screen or obtain a JUCE commercial license before distributing).
