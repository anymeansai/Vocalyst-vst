# Vocalyst

**Vocalyst** is a vocal plugin: one plugin that takes a raw vocal to a finished mix in seconds.
It ships with **Vocalyst Tune**, the same pitch corrector as a plugin of its own, and the free
**Vocalyst Auto Key** companion that finds the song key for you.

Built with [JUCE 8](https://juce.com). Ships as **VST3**, **AU** (macOS) and **Standalone**; **AAX** builds when
you point CMake at an AAX SDK.

## Screenshots

Three switchable skins (Settings > Theme): **Brushed Metal**, **White** and **Dark**.

| Brushed Metal | White | Dark |
| --- | --- | --- |
| ![Brushed Metal](docs/screenshots/metal_mix_advanced.png) | ![White](docs/screenshots/white_mix_advanced.png) | ![Dark](docs/screenshots/dark_mix_advanced.png) |

| Simple mode | Tune page | Meters (spectrum + stereo width) |
| --- | --- | --- |
| ![Simple mode](docs/screenshots/metal_mix_simple.png) | ![Tune](docs/screenshots/white_tune.png) | ![Meters](docs/screenshots/dark_mix_meters.png) |

| Preset browser | Analyze | Settings | Vocalyst Auto Key |
| --- | --- | --- | --- |
| ![Presets](docs/screenshots/metal_presets.png) | ![Analyze](docs/screenshots/white_analyze.png) | ![Settings](docs/screenshots/dark_settings.png) | ![Auto Key](docs/screenshots/metal_autokey.png) |

## Features

- **Presets**: a fresh instance opens on *Pop - Radio Ready*, a complete tuned and polished chain. Three Init presets (empty, a hygiene-only clean chain, and a full chain with every tool set neutral) to build your own sound from, plus 59 main-vocal and 37 ad-lib chains grouped by genre (Pop, R&B, Trap, Rage, Hip-Hop, Soul, Afrobeats, Indie, Hyperpop, Plugg). Every preset is a full effect chain you can open and edit. A NEW CHAIN button in the browser starts from scratch.
- **29 vocal effects in one plugin**: add, remove and drag effects into any order, with per-module bypass. Every effect has its own PRESET menu with professional starting points (Gentle / Medium / Strong de-essing, Vocal Lead / Smooth / Punchy / Parallel compression, Vocal Plate / Hall reverb, Eighth Pop / Dotted Throw delay and so on).
- **Simple and Advanced mode**: Simple gives six macros (Tune, Clean, Tone, Drive, Width, Space) that bend the loaded preset without editing it. Advanced exposes every parameter of every effect.
- **Tune**: real-time pitch correction, as a tab inside Vocalyst and as the separate **Vocalyst Tune** plugin (same engine, same page). Pick key and scale, click keys to allow or forbid notes, choose the voice range, and shape it with Amount, Retune Speed, Humanize, Flex-Tune, Vibrato, Transpose, Formant, Detune (tuning reference) and Tracking. Two engines: **Modern** keeps the voice's formants in place so corrections and transposes still sound like the same singer; **Classic** moves them with the pitch for the vintage hard-tune sound. NATURAL / TIGHT / HARD shortcuts, a tuner display with a cents meter, note lanes and sung-vs-corrected curves, and MIDI control where held notes become the allowed notes.
- **Auto Key**: a chroma-based key finder inside Vocalyst (detect from the vocal itself) **and** the separate *Vocalyst Auto Key* plugin for the instrumental or master bus, linked to Vocalyst through a small shared file so the key follows automatically.
- **Analyze**: measures the raw vocal while the song plays (noise floor, loudness percentiles, crest factor, plosives, sibilance level, long-term spectrum with tilt, resonances and harshness) and proposes Low Cut, Gate, De-Esser, Compressor/Glue and EQ settings with the reasoning for each, applied in one click.
- **Meters**: toggleable strip with an input-vs-output spectrum analyzer and stereo width per band (8 bands, phase problems shown in red), plus input/output loudness.
- **100 % wet by default, with a Dry/Wet knob**: the whole vocal goes through the chain like any insert plugin. The footer Dry/Wet knob (100 % = fully processed) blends in latency-aligned dry signal for parallel tricks; presets never touch it. If you still hear an untreated voice next to the processed one, check that your audio interface's direct monitoring is off and that no second copy of the vocal track is playing.
- **Live mode (zero latency with tuning)**: the LIVE button in the footer switches Tune to a splice-based shifter that works inside one pitch period (under 5 ms of delay, about 0 when the singer is on pitch) and tells the DAW the plugin has no latency, so a vocalist can track through the full chain with correction on. Every other module is already zero-latency. Switch LIVE off for mixing to get the studio algorithm (20 ms, reported exactly). "Live mode on open" is available in Settings.
- **Gain match and bypass**: BYPASS and GAIN MATCH sit in the footer of every page. The DAW's own bypass button drives the same time-aligned bypass. Gain match A/Bs the processed vocal against the dry one at equal loudness (the applied gain is shown); bypass keeps the dry signal time-aligned with the reported latency.
- **Three skins**: Brushed Metal (machined chassis, chrome knobs, LCD readouts), White (clean and bright) and Dark (the same layout in a dark room). Switch in Settings; the choice is saved per computer and shared by every Vocalyst window, including Auto Key.
- **Settings** (gear button in the header): theme, interface size (90 to 150 %), page to open on, default Simple/Advanced mode, meters on open, gain match on open, Auto Key link on open, tooltips, shortcuts to the preset and community folders, and reset to defaults. Stored in `Vocalyst/settings.xml` in the app-data folder.
- **Community tab**: a local shared-preset library (`Documents/Vocalyst/Community/*.vocalystpreset`) to share, import and load chains from other users. No online account needed.
- **Key display**: key and scale selectors in the header, with 9 scales including chromatic, pentatonic and blues.

### The 29 modules

| Clean | Dynamics | Tone | Color | Modulation | Space |
| --- | --- | --- | --- | --- | --- |
| Gate | Compressor | EQ (4-band) | Saturation | Doubler | Slap |
| Pop Filter (plosives) | | | | | |
| Breath Control | | | | | |
| Tune (pitch correction) | Glue Comp | Air | Distortion | Harmonizer | Delay (tempo-synced, ducking) |
| Low Cut | Limiter | | Exciter | Chorus | Reverb (pre-delay, ducking) |
| High Cut | Transient | | Lo-Fi | Flanger | |
| De-Esser | | | Telephone | Phaser | |
| | | | | Tremolo | |
| | | | | Auto-Pan | |
| | | | | Widener | |

**Tune** is a real-time monophonic pitch corrector. The **Modern** engine cuts the voice into pitch-synchronous grains
(pitch marks tracked on the waveform itself) and re-spaces them, so formants stay in place, consonants and breaths pass
untouched, and an in-tune voice comes out sample-identical; latency is a constant 29 ms. **Classic** is a
period-synchronous dual-tap resampler (20 ms), **Live** a zero-latency splice shifter.
Latency is reported to the host only while Tune is active.

## Download (macOS, Windows, Linux)

Grab the latest build from the **Releases** page of this repository:

- **macOS**: `Vocalyst-x.y.z-macOS-Installer.pkg`. A normal Apple installer with checkboxes for VST3, Audio Unit and the
  standalone apps (universal, Apple Silicon + Intel). It is not notarized, so macOS asks you to allow it once; see
  [docs/INSTALL-macOS.md](docs/INSTALL-macOS.md). `Vocalyst-macOS.zip` has the raw bundles for manual installs.
- **Windows**: `Vocalyst-Windows.zip` (copy the `.vst3` folders into `C:\Program Files\Common Files\VST3`).
- **Linux**: `Vocalyst-Linux.tar.gz` (copy the `.vst3` folders into `~/.vst3`).

Every push also builds all three platforms on GitHub Actions; the zips are available under *Artifacts* on each run.
Publishing a release tagged `vX.Y.Z` (or running the workflow manually with that tag) attaches the files to it.

## Building

Requirements: CMake 3.22+, a C++17 compiler, git. Linux additionally needs the usual JUCE packages
(`libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libfreetype-dev libfontconfig1-dev libcurl4-openssl-dev libgl1-mesa-dev`).

```bash
git clone https://github.com/anymeansai/Vocalyst-vst.git
cd Vocalyst-vst
cmake -B build -DCMAKE_BUILD_TYPE=Release      # downloads JUCE 8.0.15 automatically
cmake --build build --config Release -j
```

Outputs land in `build/Vocalyst_artefacts/Release/` and `build/VocalystAutoKey_artefacts/Release/`
(`VST3/Vocalyst.vst3`, `Standalone/Vocalyst`, and `AU/Vocalyst.component` on macOS).
Add `-DVOCALYST_COPY_PLUGINS=ON` to install into your user plugin folders after each build.

Options:

| CMake option | Default | Purpose |
| --- | --- | --- |
| `JUCE_PATH` | *(download)* | Use a local JUCE checkout |
| `VOCALYST_BUILD_AUTOKEY` | ON | Build the Vocalyst Auto Key companion |
| `VOCALYST_BUILD_TESTS` | ON | Build `VocalystTests` (offline DSP / preset tests, `ctest`) |
| `VOCALYST_BUILD_SCREENSHOT` | OFF | Build the headless editor screenshot tool |
| `VOCALYST_AAX_SDK_PATH` | *(empty)* | Enable the AAX format |
| `VOCALYST_COPY_PLUGINS` | OFF | Copy plugins to the user plugin directories |

Run the tests with `./build/VocalystTests_artefacts/Release/VocalystTests` or `ctest --test-dir build`.

## Using it

1. Put **Vocalyst** on the vocal track. Pick a preset (PRESETS tab: Main Vocal / Ad-libs / User).
2. Set the key: choose it in the header, or press **AUTO KEY** to pull it from *Vocalyst Auto Key* (placed on the beat),
   detect it from the vocal itself, or link it so it follows Auto Key automatically.
3. Press **ANALYZE**, play the vocal, and apply the suggested gate/EQ/compression starting point.
4. **SIMPLE** mode: turn the six macros. **ADVANCED** mode: click a tile in the chain to edit its parameters, drag tiles to re-order, `+ ADD` any of the 27 effects, `x` to remove.
5. Save your own chains as user presets, or **SHARE** them to the community folder as `.vocalystpreset` files.

## Project layout

```
Source/Core        module registry (27 specs), scales, key detector, vocal analyzer, shared-key bridge
Source/DSP         pitch detector (YIN), pitch shifter, filters/utilities, Modules/ (all 27 effects)
Source/Presets     preset model + generated factory data (tools/gen_presets.py)
Source/Plugin      VocalystProcessor (APVTS, chain engine, presets, state) and the editor UI
Source/AutoKey     Vocalyst Auto Key processor + editor
Tests              offline test runner and headless screenshot tool
```

## Activation

Vocalyst needs a license key from the AnyMeans store. Enter it once in the activation window; after
that the plug-in works offline. To move it to another computer, deactivate in Settings first.
Details: [docs/LICENSING.md](docs/LICENSING.md).

Once a day, shortly after the window opens, the plug-in asks the store for the latest version
(`/api/version`) in the background. When a newer build is out, a small notice with a Download button
appears in the bottom-right corner; dismissing it hides that version for good. Settings > Check for
updates turns it off.

## License

Proprietary, closed source. Copyright (c) 2026 AnyMeans Audio, all rights reserved. See [LICENSE](LICENSE). The installers include
the end-user licence ([installer/EULA.txt](installer/EULA.txt)) and privacy policy ([installer/PRIVACY.txt](installer/PRIVACY.txt)).
JUCE is (c) Raw Material Software and is downloaded at configure time under its own license; Inter is under the SIL OFL.
