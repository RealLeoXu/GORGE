# GORGE

**Vocal-driven growl bass synth.** Sing into it — your voice's pitch, amplitude, and spectral shape drive the synthesis engine to generate Au5/KOAN Sound-style growl bass in real time. The voice *is* the modulation system.

Made by Leo Xu for Berklee EP-491.

## Download

Grab the latest build from the [Releases](../../releases) page — `GORGEv1.2-mac.zip` contains both VST3 and Audio Unit versions (Universal: Apple Silicon + Intel), plus a few starter presets.

## Install

1. Unzip, then copy each plugin to the matching folder:
   ```
   GORGEv1.2.vst3       ->  ~/Library/Audio/Plug-Ins/VST3/
   GORGEv1.2.component  ->  ~/Library/Audio/Plug-Ins/Components/
   ```
2. Rescan plugins in your DAW (or restart it).
3. **If macOS says the plugin is "damaged" or from an unidentified developer:** this build is signed ad-hoc, not notarized, so Gatekeeper quarantines it after download. Clear that with:
   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/GORGEv1.2.vst3
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/GORGEv1.2.component
   ```
4. (Optional) Copy the included presets into `~/Library/GORGE/Presets/` to have them show up in GORGE's own preset selector.

Full instructions, including how to verify the download's checksum, are in the README bundled inside the zip.

## Source

```
max/GORGEv06June27/     Max project with the RNBO patch (the DSP)
  patchers/             GORGEv06June27.maxpat
  media/                wavetables used by the patch
plugin/                 JUCE plugin
  src/                  processor + custom UI
  export/               RNBO C++ export of the patch
  thirdparty/juce       JUCE 8.0.12 (submodule)
```

The pitch tracker is a YIN implementation in a `codebox~` inside the patch (`input_analysis` subpatcher).

### Build (macOS)

Needs CMake 3.22+ and Xcode command line tools.

```
git clone --recursive https://github.com/RealLeoXu/GORGE.git
cd GORGE/plugin
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target RNBOAudioPlugin_VST3 RNBOAudioPlugin_AU
```

Plugins end up in `build/RNBOAudioPlugin_artefacts/Release/`.

### Editing the DSP

Open `max/GORGEv06June27/GORGEv06June27.maxproj` in Max 9 with RNBO, then export from the rnbo~ object (C++ Source Code target) into `plugin/export/`, class name `rnbomatic`, file name `rnbo_source.cpp`. Rebuild.

## Third-party sounds

The wavetables in `max/GORGEv06June27/media/` (and baked into `plugin/export/rnbomatic_binary.cpp`) come from **Au5 – Hypergrowl 2.0 Producer Pack** by DAW Nation:
https://www.dawnation.net/hypergrowl2

They are not mine and are not covered by this repo's license. Please get the pack from DAW Nation if you want to use those sounds in your own work.

If you are the rights holder and want them removed or changed, please open an issue here and I'll take them down or adjust.

## Built with

- [JUCE](https://juce.com)
- [RNBO](https://rnbo.cycling74.com) (Cycling '74) — voice analysis and synthesis engine, exported to C++
- [Archivo](https://fonts.google.com/specimen/Archivo) font (SIL OFL, see `plugin/assets/fonts/OFL.txt`)
- Used [Claude](https://claude.ai) for code cleanup and debugging

## License

Copyright (c) 2026 Leo Xu.

GORGE's own code and patch are released under the GNU AGPL v3 (see `LICENSE`), the same open-source license JUCE 8 uses. The RNBO C++ library in `plugin/export/rnbo/` is MIT-licensed by Cycling '74. The sample wavetables are third-party, see above.
