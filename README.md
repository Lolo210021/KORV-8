# KORV-8

Professional hybrid synthesizer & drum machine — C++20 / JUCE 9 / AU / VST3 / Standalone.

KORV-8 is a unified electronic music instrument for techno, hardgroove, acid,
dub, industrial and experimental electronic music: a hybrid synthesizer
(analog-style + FM + wavetable), an 8-track drum machine (synthesis + sampler),
a hardware-inspired step sequencer with parameter locks, a modulation matrix,
a professional effects architecture, and a complete preset/project system.

**Current status: v0.4.0 — integrated preset system & browser complete.**
See [docs/CHANGELOG.md](docs/CHANGELOG.md) for what is implemented and tested,
and [docs/Phase0-AUDIT.md](docs/Phase0-AUDIT.md) for the initial audit.

## Implemented so far

- **Phase 1 — core foundation**: processor, APVTS parameters, versioned
  XML state with migration pipeline, RT-safe 16-voice engine, tests,
  AU/VST3/Standalone builds.
- **Phase 2.1 — analog depth**: band-limited triangle, multimode filter
  (LP12/LP24/HP/BP) with drive, sub oscillator, white/pink noise,
  portamento.
- **Upgrade Phase 1 — pixel UI redesign**: reusable pixel component
  library, redesigned top bar, 8-section navigation, pixel-styled
  SYNTH page, master gain, output metering, host tempo status.
- **Preset system (v0.4.0)**: PresetManager with 24 curated factory
  presets in 8 categories (Acid, Bass, Dub Techno, Funky Techno,
  Hardgroove, Industrial, Leads, Pads), user presets saved as editable
  XML files, integrated PRESETS page (categories, list, click-to-load,
  PREV/NEXT, SAVE/DEL), current preset name always visible in the top
  bar and persisted in the project state (state v4).
- Automated test suite (**104 checks**): parameters, state round-trip and
  v1→v4 migrations, robustness, audio rendering, polyphony, sample rates,
  DSP accuracy/stability, master gain/metering, offscreen UI rendering,
  end-to-end UI interaction, and the full preset workflow (every factory
  preset loads + renders audible + is distinct; user save/load/delete;
  navigation wrap; state persistence).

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
