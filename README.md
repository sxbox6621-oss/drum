# AjavDrummer

![AjavDrummer Maple Studio native editor](docs/screenshots/01-maple-studio.png)

**AjavDrummer** is an original modeled acoustic drum instrument and user WAV sample player. Three photorealistic full drum kits, click-to-play kit pieces, per-piece sculpting and mixing, an editable groove sequencer, and an embedded sample library in a native Windows plug-in editor.

[Build and download](https://github.com/sxbox6621-oss/drum/actions/workflows/build.yml) · [Screenshot gallery](docs/screenshots/README.md) · [User guide](docs/USER_GUIDE.md) · [Engineering notes](docs/ENGINEERING.md)

## Download and installation

Open the latest successful **Build AjavDrummer** run in [Actions](https://github.com/sxbox6621-oss/drum/actions/workflows/build.yml) and download the Windows x64 or Linux x64 artifact. The Windows artifact contains `AjavDrummer.dll` with the three kit images embedded, while Linux contains `AjavDrummer.so` and uses the host's generic controls. Place the file in your legacy VST2 plug-in scan folder, rescan, and insert AjavDrummer on a MIDI instrument track.

The **AjavDrummer-Audio-Demos** artifact contains three WAV grooves rendered directly by the engine. They are original synthesized audio, not recorded commercial kit samples.

## Kits

| Kit | Character |
| --- | --- |
| Maple Studio | Balanced burgundy maple kit, resonant toms and rounded kick |
| Birch Punch | Slate-black contemporary kit, higher pitch / brighter, shorter sound |
| Vintage Club | Marine-pearl vintage-inspired kit, lower fundamental, warmer longer decay |

All three use nine individually selectable and mixable instrument channels: kick, snare, two rack toms, floor tom, hi-hat, left crash, ride and right crash. The kit images were generated specifically for this project and are original photorealistic visual assets, not photos of named commercial products.

## Main features

- 48 fixed synthesis voices; up to 24 damped modes per voice; separate membrane/cymbal models, attack noise, velocity, timing variation, and hi-hat choke.
- Snare center/rim/side-stick, closed/open/pedal hi-hat, ride bow/bell and multiple GM MIDI note aliases.
- **Load your own mono or stereo WAV on any kit piece** via Load WAV or drag-and-drop. Model-to-sample blend, pitch adjustment, live waveform, and embedded session recall.
- Nine-channel mixer: level, pan, mute, solo, channel meters; overhead and room simulation, bus compression and output.
- Eight original groove patterns, editable 16-step grid with a custom groove, tempo, swing and variation.
- 82 normalized plug-in parameters, sample-accurate MIDI note offsets, project-state chunks with the custom groove and user sample PCM.
- Original fixed-size 1280 × 820 native Windows UI. Linux uses generic host parameter controls.

## Build

Use CMake 3.16+ and a C++17 compiler; Windows requires Visual Studio C++ build tools.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Linux:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/RenderDemo demo
```

## Scope and limitations

AjavDrummer is independently engineered, with an original graphical interface and drum modeling engine. It is not a reproduction of a proprietary commercial product or sample library. Sound quality is subjective; the audio demos let you judge the synthesis yourself. The engine simulates drumhead modes, excitation noise, damping, cymbal modes and a simplified room, not full finite-element acoustic modeling or measured studio microphone responses. The current build is stereo only, with one user sample per piece, no separate velocity layers or MIDI export/DAW tempo sync. No macOS plug-in/editor is provided. Verify DAW interoperability and legacy format rights before distribution.
