# AjavDrummer user guide

## Kit

Choose Maple Studio, Birch Punch or Vintage Club in the header. The full photorealistic kit is playable: click a drum/cymbal or the corresponding trigger pad. The inspector shows the selected piece and provides articulation, Audition, Tune (−12 to +12 semitones), Damping (0–100%), Attack (0–100%), Level (−27 to +9 dB), waveform and Sample / model blend. Click the articulation button for alternate snare, hat and ride strikes. The photo has clickable overlays—not independently rotating 3D hardware.

## Add your own samples

1. Select a piece on Kit, Samples or the bottom trigger strip.
2. Click **Load WAV...** or drag a WAV onto the editor.
3. The sample is loaded into the selected piece and blend is set to 100% sample. Press Audition to hear it.
4. Adjust Sample / model blend to combine the WAV with the physical-model-inspired sound (0 = modeled, 100 = imported). Use Tune to alter pitch/resampling. Clear returns the channel to its modeled instrument.

Supported files: RIFF/WAVE mono or stereo, PCM 16-, 24-, 32-bit integer or 32-bit IEEE float, 8–192 kHz, 2 frames up to 30 seconds, up to 64 MB source. The file waveform displays the original first channel. Samples are embedded as float PCM in the plug-in state—moving the original file does not invalidate a recalled project. Memory is capped at 128 MB of retained sample PCM per instance to ensure old playing voices never reference freed memory. To clear accumulated replaced data, save/reopen a project or reinstantiate the plug-in. Sample playback is velocity scaled, linearly interpolated, one-shot; the sample per piece is shared by all its articulations.

## Mixer

Each of the nine drum strips has level, pan, meter, mute and solo. Drag the fader up/down to change level; drag the pan knob. Overhead adds a stereo weighted sum, Room controls cross-fed delay simulation, Bus comp controls master envelope compression, and Output spans −36 to +12 dB. Variation adds slight per-hit pitch/velocity/phase changes.

## Grooves

Choose one of eight original grooves or edit a step in the 16-step grid. Editing makes a copy of the selected groove into **Custom** and toggles the step. The playhead follows the internal sequencer with tempo 60–220 BPM, swing and velocity variation. Preview is internal stereo audio, not MIDI output, and stops on session restore; it requires the host to process audio.

## MIDI notes

| Instrument | GM MIDI notes |
| --- | --- |
| Kick | 35, 36 |
| Snare | 38 center, 40 rim, 37 side stick |
| High tom | 48, 50 |
| Mid tom | 45, 47 |
| Floor tom | 41, 43 |
| Hi-hat | 42 closed, 44 pedal, 46 open |
| Crash L | 49, 55 |
| Ride | 51, 59 bow; 53 bell |
| Crash R | 52, 57 |

Incoming note on drives a velocity-sensitive hit. Note-offs do not cut one-shots. MIDI CC4 can choke the open hat when pedal is fully closed; closed/pedal hat hits also choke previous open or closed hats. CC120 and CC123 stop active voices. All incoming channels are accepted; channel 10 is conventional for drums.

## Native screens

[Kit views, mixer, groove grid, user sample library](screenshots/README.md).
