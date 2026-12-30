# Equalizer: manual

24-band parametric equaliser with zero-latency and linear-phase modes. See [parameters.md](parameters.md) for all ranges and defaults.

![Equalizer](screenshot.png)

## Working with bands

| Gesture on the graph | Effect |
|---|---|
| Double-click the background | Add a band |
| Double-click a node | Reset its gain |
| Drag a node | Frequency and gain; Shift keeps the gain, Alt keeps the frequency, Cmd/Ctrl moves finely |
| Scroll wheel | Q |
| Right-click a node | Type, reset gain, remove |
| Right-click the background | Add band, display range, input and output spectrum on or off |
| Delete or Backspace | Remove the selected band |

**Slope** applies to cuts, shelves and tilt. **Placement** decides which part of the stereo signal a band acts on. **Listen** plays only the region of the selected band; it is never saved with the project.

## Phase modes

| Mode | Latency at 48 kHz | Use |
|---|---|---|
| Zero latency | 0 | Tracking, mixing, almost everything. Phase moves as in an analogue equaliser. |
| Linear low | 3072 samples (64 ms) | Material that is later summed with an unprocessed copy |
| Linear medium | 6144 samples (128 ms) | Finer resolution in the bass |
| Linear high | 12288 samples (256 ms) | Narrow bands at low frequencies |

Linear phase preserves the waveform's timing but puts part of the ringing before the transient. On drums and picked guitars the zero-latency mode usually sounds tighter.

**Gain scale** multiplies all band gains: 0 % is flat, 200 % doubles every move. Useful for judging whether an EQ curve is too much.

## Tips

- High-gain guitars: a 36 dB/oct low cut near 80 Hz keeps palm mutes tight, a narrow cut around 3 to 5 kHz removes fizz. The *High-gain guitar* preset is a starting point.
- Mono the low end by placing a low cut on **Side** near 120 Hz.

## The window

| Control | Effect |
|---|---|
| Preset menu, `<` `>` | Factory presets, your own presets, save, show the preset folder |
| Undo, Redo | Parameter changes |
| A / B, Copy | Two complete settings to compare; Copy sends the current one to the other slot |
| Bypass | Click-free, with the delay kept, so the timing never jumps |
| Knobs | Drag, or type into the value; double-click resets |
| Level meters | Left input, right output, with peak hold; click to reset |
| Bottom right corner | Resizes the window; the size is saved with the project |

Hover over a control for an explanation.
