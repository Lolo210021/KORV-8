# KORV-8 — Architecture

## Module map

```
KORV-8/
├── CMakeLists.txt          # Plugin (AU/VST3/Standalone) + test console app
├── Source/
│   ├── Plugin/
│   │   ├── PluginProcessor # AudioProcessor: buses, processBlock, state I/O,
│   │   │                   #   master gain, output metering, host tempo
│   │   └── PluginEditor    # UI shell: top bar, navigation, page switching
│   ├── Core/
│   │   ├── Parameters      # Stable parameter IDs + APVTS layout + state version
│   │   └── PresetManager   # Factory library + user preset files, load/save/delete
│   ├── Audio/
│   │   └── SynthEngine     # Polyphonic engine: voices, MIDI, rendering
│   └── UI/
│       ├── Theme.h         # Monochrome palette + pixel metrics
│       ├── PixelFont.h     # 3x5 pixel font renderer (BPM/status readouts)
│       └── Components/     # Reusable pixel components:
│           PixelKnob, PixelButton, PixelFader, PixelMeter, PixelWaveform,
│           PixelEnvelope, PixelDisplay, PixelPanel, PixelStepButton,
│           PixelTrackSelector
├── Tests/
│   └── StateTests.cpp      # Automated tests incl. offscreen UI rendering
└── docs/
```

Planned growth (per master spec §18): `Source/Synth/{Oscillators,FM,Wavetable,
Filters,Envelopes,Voices,Modulation}`, `Source/Drums/{Kick,Snare,Hats,Clap,
Percussion,Sampler}`, `Source/Sequencer/{Clock,Patterns,Triggers,ParameterLocks}`,
`Source/Effects`, `Source/Mixer`, `Source/Presets`, `Source/State`,
`Source/UI/{Components,Pages}`.

## Processing flow (Phase 1)

```
DAW / MIDI keyboard
        │  MidiBuffer (sample-accurate positions)
        ▼
Korv8AudioProcessor::processBlock
        │  buffer.clear() + ScopedNoDenormals
        ▼
SynthEngine::renderBlock
        │  split block at MIDI event positions
        ├── handleMessage: note on/off, pitch wheel, CC64 sustain, CC1, CC120/123
        └── renderRange → Voice::render × up to 16
              ├── PolyBLEP saw/square, triangle, sine oscillator
              ├── ADSR (amp envelope)
              ├── StateVariableTPTFilter (low-pass, smoothed cutoff)
              └── per-voice gain (velocity × volume × 0.1 headroom)
        ▼
Master soft-knee clipper (transparent below |x| = 0.8)
        ▼
Stereo output bus
```

## Real-time contract (spec §15)

- All 16 voices are allocated in the `SynthEngine` constructor; nothing is
  allocated in `processBlock`.
- All DSP preparation (filter `prepare`, `SmoothedValue::reset`, ADSR sample
  rate) happens in `prepareToPlay`.
- Parameters are read via `std::atomic<float>` (APVTS raw values) — no locks.
- Cutoff and volume are smoothed per voice (20 ms) to prevent zipper noise
  and clicks.
- No filesystem, GUI, or blocking calls anywhere in the audio path.

## State format

Plain XML written to the host's state blob:

```xml
<KORV8-STATE version="1">
  <PARAMETERS>
    <PARAM id="waveform" value="0"/>
    <PARAM id="cutoff" value="12000"/>
    <!-- ... one PARAM child per parameter (JUCE 9 APVTS layout) ... -->
  </PARAMETERS>
</KORV8-STATE>
```

- `version` drives the migration pipeline in
  `Korv8AudioProcessor::setStateInformation` (currently a no-op placeholder
  for future upgrades).
- States from **newer** versions load best-effort (unknown fields ignored).
- Foreign or corrupt blobs are rejected silently and safely.
- Later phases add sibling subtrees (`<PATTERNS>`, `<SAMPLES>`, `<PRESET>`)
  without changing this envelope.
- Parameter IDs are stable strings (`Source/Core/Parameters.h`); renaming one
  breaks DAW automation compatibility and is forbidden.

## Threading model

- Audio thread: `processBlock` only; reads atomics; no allocations.
- Message thread: UI, attachments, state restore (`setStateInformation`
  is called by the host on the message thread; APVTS handles the
  synchronization internally).
- Voice-count feedback: UI timer (10 Hz) reads `getActiveVoiceCount()`
  (a plain int read of atomics-free counters — acceptable for a metric).
