# KORV-8 — Phase 0 Audit

Date: 2026-12-31. Auditor: Mistral Vibe (autonomous engineering session).

## 1. Existing material

No KORV-8 repository existed. The only prior art is the **LOLO SYNTH
prototype 0.1** (`~/Downloads/ElektronishSynth/`, identical to
`~/Downloads/LOLO_SYNTH_prototype_0.1.zip`): 4 source files (~13 KB),
a minimal JUCE synth with 16-voice polyphony, PolyBLEP saw/square,
one filter, one ADSR, APVTS parameters and a dark UI.

### Prototype — worth preserving

- PolyBLEP anti-aliasing approach for saw/square.
- APVTS-based parameter + state architecture.
- CMake structure for AU/VST3/Standalone, C++20.
- Hardware-inspired dark UI direction.

### Prototype — problems found (static analysis)

| # | Problem | Spec section violated |
|---|---|---|
| 1 | `filter.prepare()` called inside `renderNextBlock` (DSP re-preparation in the audio callback) | §15 real-time |
| 2 | Filter cutoff/resonance unsmoothed → zipper noise | §15 smooth transitions |
| 3 | Triangle oscillator naive (aliasing); only saw/square are PolyBLEP | §4.1 anti-aliasing |
| 4 | `pitchWheelMoved` / `controllerMoved` empty stubs | §14 MIDI |
| 5 | ADSR parameters only sampled at note-on | §4.7 |
| 6 | Fixed per-voice gain 0.22, no gain staging → clipping with 16 voices | §10/§15 |
| 7 | `find_package(JUCE CONFIG REQUIRED)` cannot work: JUCE is not CMake-installed on this machine | §1 environment |
| 8 | README claims JUCE 8; installed version is JUCE 9.0.7 | §1 |

None of the prototype code was copied verbatim into KORV-8; the PolyBLEP
approach was re-implemented with the real-time violations fixed.

## 2. Environment

| Item | Value |
|---|---|
| Machine | MacBook Pro 14" (Mac17,2), **Apple M5**, 10 CPU cores |
| OS | macOS 27.3.1 (Build 26C91) |
| JUCE | **9.0.7** source at `~/Downloads/JUCE` (not CMake-installed) |
| CMake | 4.4.3 (Homebrew) — JUCE 9 requires ≥ 3.22 ✓ |
| Compiler | Apple Clang 21 (Command Line Tools) |
| Xcode.app | **Not installed** → Unix Makefiles generator + manual ad-hoc `codesign` |
| auval | Available at `/usr/bin/auval` ✓ |
| Git | Configured (Loic R) |

## 3. Dependency report

- **JUCE 9.0.7** — referenced via `add_subdirectory` with the cache variable
  `KORV_JUCE_DIR` (default `~/Downloads/JUCE`). No other third-party
  dependencies. The VST3 SDK is bundled with JUCE.
- JUCE 9 API adaptations required vs the JUCE 8-era prototype:
  `SmoothedValue::getNextValue()` (was `getNextSample`), range-based
  `MidiBuffer` iteration (was `MidiBuffer::Iterator`),
  `XmlElement::writeTo` (was `writeToStream`), `XmlDocument::parse(String)`
  (no stream overload), `AudioParameterFloatAttributes` (deprecated label
  constructor), out-of-line destructor for pImpl-style incomplete types.

## 4. Risk assessment

| Risk | Severity | Mitigation |
|---|---|---|
| No Xcode.app: bundles need manual ad-hoc signing on Apple Silicon | Medium | Post-build `codesign --force --deep --sign -` in CMake; verified working |
| Scope: full spec is 10 phases | High | Vertical slices; every phase ends with a working, tested build |
| JUCE 9 API drift | Medium (resolved in Phase 1) | Compile early; adaptations listed above |
| Real-time safety retrofitted late | High | RT contract designed in from Phase 1 (see ARCHITECTURE.md) |
| AU hosting requires signing + correct `auval` fourCCs | Medium | Verified: `auval -v aumu Kor8 Lolo` succeeds |
| Voice-steal clicks in edge cases | Low | Fade-on-retrigger implemented; immediate-steal edge case documented in DSP_NOTES.md |

## 5. Decisions

1. **New repository** at `~/Documents/GitHub/KORV-8` (git initialized),
   rather than forking the prototype zip.
2. **Custom voice engine** (`Source/Audio/SynthEngine`) instead of
   `juce::Synthesiser`, so the Phase 2+ hybrid engines (FM, wavetable,
   unison, modulation matrix) plug into a controlled architecture.
3. **Plain-XML state format** with an explicit `version` attribute and a
   migration pipeline, instead of opaque binary plists — debuggable and
   documentable (spec §12).
4. **Strictly monochrome UI** per the visual identity spec (this overrides
   the amber accent mentioned in the earlier product spec).
