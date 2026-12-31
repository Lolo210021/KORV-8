# KORV-8

Professional hybrid synthesizer & drum machine — C++20 / JUCE 9 / AU / VST3 / Standalone.

KORV-8 is a unified electronic music instrument for techno, hardgroove, acid,
dub, industrial and experimental electronic music: a hybrid synthesizer
(analog-style + FM + wavetable), an 8-track drum machine (synthesis + sampler),
a hardware-inspired step sequencer with parameter locks, a modulation matrix,
a professional effects architecture, and a complete preset/project system.

**Current status: Phase 2 part 1 (Analog synthesis depth) complete.**
See [docs/CHANGELOG.md](docs/CHANGELOG.md) for what is implemented and tested,
and [docs/Phase0-AUDIT.md](docs/Phase0-AUDIT.md) for the initial audit.

## Implemented so far

- **Phase 1 — core foundation**: plugin processor, APVTS parameter
  architecture (stable versioned IDs), versioned XML state with migration
  pipeline, RT-safe 16-voice engine, monochrome UI shell with page
  navigation, automated tests, AU/VST3/Standalone builds.
- **Phase 2.1 — analog depth**: band-limited triangle, multimode filter
  (LP12/LP24/HP/BP) with drive, sub oscillator, white/pink noise,
  portamento. State format v2 with v1→v2 migration.
- Automated test suite (43 checks): parameters, state round-trip and
  migration, state robustness, audio rendering, polyphony, sample rates,
  oscillator frequency accuracy, filter stability.
- AU validated with `auval` (validation succeeded), VST3 bundle verified,
  Standalone smoke-tested. All bundles ad-hoc signed for Apple Silicon.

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
