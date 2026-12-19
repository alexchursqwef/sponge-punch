# SPONGE PUNCH — JUCE VST3 starter project

A modular pedal-chain vocal plugin project for Windows 11 / FL Studio. The interface is inspired by the user's supplied reference: dark stage, colorful tactile pedal modules, pink patch cables, a lower module tray, and an artist-profile selector.

## Build
1. Install Visual Studio 2022 with **Desktop development with C++**, CMake, and Git.
2. Push this folder to a GitHub repository.
3. GitHub Actions builds `SPONGE PUNCH` as a VST3 artifact.
4. Download the artifact and copy `SPONGE PUNCH.vst3` to `C:\Program Files\Common Files\VST3\`.

## Current implementation status
- Modular chain UI: 17 module types are listed; add modules from the Add menu, reorder by drag, bypass by clicking, and remove the last module. The lower tray is currently a visual/library placeholder; full drag-out/drag-back interaction is not complete.
- Six artist-style starter profiles: Whitener, benjamingotbenz, 3goth2002, Scally Milano, Kai Angel, 9mice. These are starting parameter profiles, not verified reconstructions of the artists' private processing chains.
- Audio DSP implemented in this starter: gate-like noise reduction, basic EQ gain, compressor, saturation, reverb, delay, chorus, phaser, stereo width, limiter, input/output/mix. Channel EQ currently shares the basic EQ stage; Flangus combines chorus and phaser as a simple effect.
- LIVE AUTO currently performs input-level and rough pitch-periodicity analysis. It does **not yet perform transparent real-time pitch correction**. Tune, Pitch, De-Esser, Doubler and Flanger are chain modules without dedicated DSP in this version. The 20-second calibration workflow is not implemented yet.
- The in-plugin ANALYZE INPUT button enables continuous analysis of the host input. VST plugins receive audio from the DAW; microphone routing is configured in FL Studio.

## Next engineering pass
Implement high-quality pitch correction with key/scale selection, dedicated de-essing, doubler, flanger, per-module parameter panels, full drag-out/drag-back library interaction, 20-second calibration, proper pitch correction, dedicated de-esser/doubler/flanger, waveform history, and preset save/load. Test latency, denormals, stereo handling, and automation in FL Studio before production use.
