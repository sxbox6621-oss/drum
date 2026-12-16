# Engineering and validation

## Synthesis

The fixed 48-voice engine excites up to 24 damped, inharmonic modal oscillators per hit. Drumhead frequency ratios approximate membrane modes; kick and tom pitch decay has a short downward glide. Filtered noise layers and fast transients approximate beater, wire, rim, stick and cymbal excitation. The cymbal models use separate irregular high-frequency modal ratios, decay and noise envelopes; snare rim/side-stick and hi-hat closed/open/pedal alter excitation, pitch, decay and choke. Each kit changes tuning, brightness, sustain and room coefficient. Velocity affects excitation amplitude; variation offsets phase, pitch and velocity.

## Signal path

```mermaid
flowchart LR
  MIDI[MIDI / kit hits / groove grid] --> Synth[Modeled voice]
  MIDI --> User[WAV one-shot voice]
  Synth --> Blend[Model/sample blend]
  User --> Blend
  Blend --> Mixer[Per-piece gain/pan, mute/solo]
  Mixer --> Room[Overhead and room simulation]
  Room --> Bus[Envelope compressor and output]
  Bus --> Stereo[Stereo float output]
```

WAV parsing handles little-endian RIFF PCM and float data, validates chunk boundaries, sample rates, channel counts and duration. Immutable sample buffers are published atomically, retained until instance destruction to avoid audio-thread deallocation, and bounded at 128 MB. Sample playback uses linear interpolation and semitone tuning; mono/stereo data are preserved. State chunks contain parameters, the 9×16 custom-grid masks, current program name, and sample metadata/PCM. Restores validate dimensions and data size before publishing the sample set. The engine uses fixed voice and delay arrays and no per-block heap allocations.

Legacy `VSTPluginMain` bridge: unique ID `AjDr` (0x416a4472), 0 inputs, 2 float outputs, 82 normalized parameters, one program, 1024 pending MIDI events sorted by offset, state chunks and Windows-only native GUI. The implementation does not include the discontinued legacy SDK. The open-format ecosystem and DAW support should be verified before deployment.

## Source layout

- `src/DrumEngine.h`: synthesis, WAV reader, sample bank, MIDI, groove patterns, controls.
- `src/Plugin.cpp`: host ABI, MIDI queue, state/session serialization.
- `src/EditorWin.cpp`: four-tab Windows GDI/GDI+ editor, kit hit targets, faders, knob controls, groove grid, WAV import dialogue and shell drag/drop.
- `assets/`: original generated visual kits (see provenance).
- `tests/HostSmoke.cpp`: real binary-load test, timing, notes, state and sample recall.
- `tests/RenderDemo.cpp`: render original modeled audio examples.
- `tests/EditorCapture.cpp`: native editor screenshot host, actual groove editing and WAV drag/drop.

## Validation

Smoke tests exercise all three kits, 14 articulations/notes and four sample rates (44.1, 48, 96, 192 kHz), finite and bounded audio, MIDI sample offsets, groove preview, WAV parsing/playback and saving/restoring an embedded sample after deleting the source file. Windows additionally opens the actual native editor. A separate Windows capture test exercises all four tabs, three kits, a custom groove edit and dropping a real generated fixture WAV. Three stereo example grooves are exported from the actual engine for listening.

These tests are not formal audio quality, real-time CPU or commercial DAW conformance certification. The kit views are original generated photographic-style raster images, not measured acoustics or commercial recorded samples. The current release provides stereo output only and no multi-layer/round-robin imported sample mapping, native Linux/macOS editor, MIDI drag-export or host-tempo sync. See the [user guide](USER_GUIDE.md).
