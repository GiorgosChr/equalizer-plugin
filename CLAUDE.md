# Equalizer (equalizer-plugin)

24-band parametric equaliser with zero-latency and linear-phase modes. One of nine plugins built on [plugin-core](https://github.com/GiorgosChr/plugin-core); the collection, development guides and Claude Code skills are in [plugins](https://github.com/GiorgosChr/plugins).

Keep this file, `docs/manual.md` and `docs/dsp.md` in step with the code. `docs/test-results.md`, `docs/parameters.md` and `docs/screenshot.png` are generated; never edit them by hand.

## Architecture

| File | Contents |
|---|---|
| `source/Processor.h`, `.cpp` | parameters, presets, both processing paths, kernel design |
| `source/Editor.h`, `.cpp` | graph, band panel, listen and mode controls |
| `tests/Tests.cpp` | Plugin-specific measurements, screenshot settings, list of transparent settings |
| `CMakeLists.txt` | One `pc_add_plugin` call |
| `libs/plugin-core` | Submodule: DSP, `PluginBase`, UI kit, test harness, `pc_add_plugin` |
| `libs/JUCE` | Submodule, pinned to 9.0.7 |

`Processor` derives from `pc::PluginBase` and overrides `prepare`, `clear`, `render`, `latency`, `maxLatency` and `createEditor`. The base class handles buses, state, presets, undo, A/B, bypass, metering and the 64-sample grid. `render()` works in place on at most 64 samples of 64-bit audio.

Parameters are declared in `layout()` at the top of `Processor.cpp` and read through `pc::ParamRef`. **IDs and choice orders are part of saved projects: append, never rename or reorder.** The plugin code `Eqlz` and manufacturer code `Gchr` must not change either.

`Editor` derives from `pc::EditorBase`. Its constructor must call `open()` as the last statement.

## DSP

### Zero-latency path

Each band is a chain of second-order state-variable filters (A. Simper's trapezoidal SVF), run in 64 bit. Their coefficients do not come from the bilinear transform, which squeezes the response towards Nyquist, but from matching the analogue prototype:

- poles are mapped by impulse invariance;
- zeros follow from matching the magnitude at DC, at Nyquist and at the band's own frequency (M. Vicanek, *Matched Second Order Digital Filters*, 2016);
- for sections with resonant zeros the design tries several strategies (matching Nyquist, matching the slope, the inverse of the flipped section, mapped zeros), measures each against the prototype and keeps the best stable one;
- a cut is the exact inverse of the corresponding boost, and a notch has its zero exactly on the unit circle.

Higher slopes are Butterworth cascades; Q acts on the sharpest pole pair only.

Changes of any setting, including type, slope and on/off, are 20 ms smoothstep ramps between two sets of SVF coefficients. Audio is interpolated per sample inside each 16-sample control step.

### Linear-phase path

The analogue magnitude of all bands is sampled on the FFT grid, turned into a symmetric FIR (cosine-tapered) and applied by overlap-save convolution. Left/right and mid/side bands combine to a 2x2 matrix per frequency, so two filters per channel (direct and cross) cover every placement. A low-priority thread designs new kernels and passes them to the audio thread through a lock-free slot; the first block after a change is crossfaded. Offline renders design on the spot, so automation is followed exactly.

FFT order is 12, 13 or 14 at 44.1/48 kHz and rises by one per doubling of the rate, which keeps the resolution in hertz constant. Latency is three quarters of the FFT size, `3 << (order - 2)` samples: half for block collection, a quarter for the symmetric kernel.

## Technical decisions

- Zero-latency mode runs without oversampling: matched coefficients solve cramping at a fraction of the cost.
- Bands are processed in series, so the order never matters for linear bands and a disabled band costs nothing.
- Listening to a band is not a parameter: it must not be saved or automated.
- Nothing from ZL-Audio's (A)GPL code is reused, so that this source can be MIT.

## Dependencies

JUCE 9.0.7 (AGPLv3 or commercial) and plugin-core (MIT, includes the Inter typeface under OFL 1.1). See `THIRD_PARTY.md`.

## Build

```sh
git submodule update --init            # not --recursive
cmake -B build && cmake --build build --config Release --parallel
```

When the plugin is part of the `plugins` workspace, that build supplies JUCE and plugin-core, and the submodules here stay empty.

## Testing

```sh
./build/equalizer-plugin-tests                       # all cases, each in its own process; CPU cases last, alone
./build/equalizer-plugin-tests --filter=CPU          # cases whose name contains the text
./build/equalizer-plugin-tests --no-timing           # on shared machines: CPU figures without limits
./build/equalizer-plugin-tests --report=docs/test-results.md
./build/equalizer-plugin-tests --parameters=docs/parameters.md
./build/equalizer-plugin-tests --screenshot=docs/screenshot.png
PC_RECORDINGS=~/some/audio ./build/equalizer-plugin-tests     # adds real recordings, every preset
```

A failing measurement is a bug until proven otherwise: fix the code, or show that the expectation was wrong and write down why. Do not widen a limit to make a test pass.

## Actual results

2026-12-30, Apple Silicon, macOS: **200 of 200 checks passed**. pluginval 1.0.4 (VST3, strictness 10) and `auval -strict` (AU) passed. Selected figures; the full list is in `docs/test-results.md`:

| Measurement | Result |
|---|---|
| Bell, 44.1 kHz: largest error, 30 Hz - 10 kHz, Q 0.5 - 2 | 0.898 dB |
| Bell, 44.1 kHz: largest error, extremes (16 kHz or Q 8) | 1.808 dB |
| Bell, 96.0 kHz: largest error, extremes (16 kHz or Q 8) | 0.258 dB |
| Zero latency: THD+N, six bands | -233.414 dB |
| Linear high: THD+N, six bands | -128.643 dB |
| 192 second-order sections, stereo, 48 kHz: share of one core | 6.47 % |
| default settings, stereo, 48 kHz: share of one core | 0.057 % |
| default settings, stereo, 192 kHz: share of one core | 0.200 % |

## Known issues

- A wide boost very close to Nyquist cannot be matched perfectly by a second-order section. Worst measured case: see "Frequency response" in the results (44.1 kHz, bell at 16 kHz, Q 0.5, +18 dB).
- Linear-phase kernels run in 32-bit floating point: noise floor about -129 dB, far below 24-bit audio but above the 64-bit zero-latency path.
- Binaries are not signed or notarised.

## Development history

- 1.0.0 (December 2026): first version.

## Future tasks

- Spectrum matching to a reference
- Band grouping and multi-selection
- Natural-phase mode
