# Tresses

A macro-oscillator with 24 synthesis engines (virtual analog, phase distortion, 6-op FM, wave terrain, string machine, chiptune, waveshaping, formants, additive, wavetables, chords, speech, swarms, noise, particles, strings, modal bodies, kick, snare and hi-hat) and a low-pass gate. Built on the open-source Plaits DSP by Emilie Gillet.

**Play it in the browser:** https://raymalonemac.github.io/tresses/

| | Web app | Plugin |
|---|---|---|
| Where | Any browser, incl. iPhone / iPad Safari | AUM, Loopy Pro, GarageBand (AUv3), Mac and Windows DAWs (AU / VST3) |
| Play | On-screen or computer keys, MIDI in (Chrome / Edge) | MIDI from the host |
| Source | `index.html` (built from `web/`) | `plugin/` (JUCE 8, CMake) |

## The panel

- **FREQUENCY / HARMONICS / TIMBRE / MORPH:** as on the module. FREQUENCY transposes played notes (±4 octaves).
- **Small knobs (−/+):** how much each note's envelope moves TIMBRE, FM and MORPH.
- **Engines:** left button steps through the classic engines (teal icons), right button through noise and percussion (red icons), long press either for the eight newer engines (orange LED). Click an icon to jump straight to it.
- **Jacks:** TRIG pings the voice, LEVEL turns the low-pass gate on or off (off = drone), OUT and AUX pick the outputs.
- **Side panel / host parameters:** DECAY and LPG COLOUR (the module's hidden second functions).

Computer keys: `A`–`K` play notes, `Z` / `X` change octave, `Space` plays the last note.

## Downloads (plugin)

- **macOS** (Apple Silicon + Intel, AU / VST3 / Standalone): https://github.com/raymalonemac/tresses/releases/latest/download/Tresses-macOS.pkg
- **Windows** (x64, VST3 / Standalone): https://github.com/raymalonemac/tresses/releases/latest/download/Tresses-Windows-Setup.exe

The installers are not signed or notarized. On a Mac, if it is blocked: System Settings → Privacy & Security → Open Anyway. On Windows: More info → Run anyway.

## Building

**Web app:** `WASI_SDK=/path/to/wasi-sdk sh web/build_wasm.sh` (only after changing `core/`), then `python3 web/build.py tresses` writes `index.html`.

**Mac plugin:** `cmake -S plugin -B build -G Xcode && cmake --build build --config Release`

**iPhone / iPad AUv3 (for AUM):**
```
cmake -S plugin -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS \
      -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DTRESSES_TEAM_ID=YOUR_TEAM_ID
open build-ios/Tresses.xcodeproj
```
Pick the `Tresses_Standalone` scheme and your iPhone, then Run. With a free Apple ID the install expires after 7 days; a paid developer account lasts a year.

## Licence

DSP: MIT (Emilie Gillet). Panel art: CC BY-SA 3.0 (Emilie Gillet), adapted. Rest: MIT. See [LICENSE.md](LICENSE.md). Not affiliated with Mutable Instruments.
