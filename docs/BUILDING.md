# KORV-8 — Building & Installation

## Prerequisites

- macOS (developed on Apple Silicon; Intel builds use the same code path).
- Xcode Command Line Tools (`xcode-select --install`).
- CMake ≥ 3.22 (`brew install cmake`).
- JUCE — 9.0.7 tested. Expected at `~/Downloads/JUCE` by default;
  override with `-DKORV_JUCE_DIR=/path/to/JUCE`.
- A full Xcode install is **not** required; bundles are ad-hoc signed
  automatically by a post-build step on arm64.

## Build

```bash
cd KORV-8
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 10
```

Artifacts (under `build/KORV-8_artefacts/Release/`):

| Format | Path |
|---|---|
| AU | `AU/KORV-8.component` |
| VST3 | `VST3/KORV-8.vst3` |
| Standalone | `Standalone/KORV-8.app` |
| Tests | `../../KORV-8-Tests_artefacts/Release/KORV-8-Tests` |

## Run the tests

```bash
./build/KORV-8-Tests_artefacts/Release/KORV-8-Tests
# exit code 0 = all passed
```

## Install (macOS)

```bash
# AU (Logic Pro, GarageBand, ...)
# Always remove the previous version first: copying over an existing
# signed bundle can leave a mix of old/new signed files, which macOS
# rejects at load time (SIGKILL "Code Signature Invalid").
rm -rf ~/Library/Audio/Plug-Ins/Components/KORV-8.component
cp -R build/KORV-8_artefacts/Release/AU/KORV-8.component \
      ~/Library/Audio/Plug-Ins/Components/
killall -9 AudioComponentRegistrar 2>/dev/null || true

# VST3 (Cubase, Reaper, ...)
rm -rf ~/Library/Audio/Plug-Ins/VST3/KORV-8.vst3
cp -R build/KORV-8_artefacts/Release/VST3/KORV-8.vst3 \
      ~/Library/Audio/Plug-Ins/VST3/
```

Validate the AU:

```bash
auval -v aumu Kor8 Lolo     # must print "AU VALIDATION SUCCEEDED"
```

## Logic Pro setup

1. Install the AU as above and restart Logic Pro.
2. Create a **Software Instrument** track → insert `Lolo Audio : KORV-8`
   (Audio Units → Lolo Audio).
3. Play MIDI from a keyboard or draw notes in the piano roll.
4. All 8 Phase-1 parameters are exposed for DAW automation.

Note: the bundles are **ad-hoc signed** (no Apple Developer certificate).
This is sufficient for local use on your own Mac. Distributing to other
Macs requires a Developer ID signature and notarization.

## Windows / Intel macOS

The architecture is portable (no Apple-specific DSP code). Windows builds
need Visual Studio 2022 + the same CMake commands; the ad-hoc signing step
is macOS-only and skipped elsewhere. Intel macOS: pass
`-DCMAKE_OSX_ARCHITECTURES=x86_64`. These targets are untested so far
(see CHANGELOG known limitations).
