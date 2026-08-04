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

## Built with

- [JUCE](https://juce.com)
- [RNBO](https://rnbo.cycling74.com) (Cycling '74) — voice analysis and synthesis engine, exported to C++

---

(c) 2026 Leo Xu. All rights reserved. Contact: mxu5@berklee.edu
