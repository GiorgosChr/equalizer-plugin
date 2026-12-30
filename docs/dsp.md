# Equalizer: DSP reference

Shared building blocks (filters, detector, oversampler, crossovers, linear-phase convolution) live in [plugin-core](https://github.com/GiorgosChr/plugin-core/blob/main/docs/dsp.md); this page covers how the Equalizer uses them. Measurements are in [test-results.md](test-results.md).

## Zero-latency path

Each band is a chain of second-order state-variable filters (A. Simper's trapezoidal SVF), run in 64 bit. Their coefficients do not come from the bilinear transform, which squeezes the response towards Nyquist, but from matching the analogue prototype:

- poles are mapped by impulse invariance;
- zeros follow from matching the magnitude at DC, at Nyquist and at the band's own frequency (M. Vicanek, *Matched Second Order Digital Filters*, 2016);
- for sections with resonant zeros the design tries several strategies (matching Nyquist, matching the slope, the inverse of the flipped section, mapped zeros), measures each against the prototype and keeps the best stable one;
- a cut is the exact inverse of the corresponding boost, and a notch has its zero exactly on the unit circle.

Higher slopes are Butterworth cascades; Q acts on the sharpest pole pair only.

Changes of any setting, including type, slope and on/off, are 20 ms smoothstep ramps between two sets of SVF coefficients. Audio is interpolated per sample inside each 16-sample control step.

## Linear-phase path

The analogue magnitude of all bands is sampled on the FFT grid, turned into a symmetric FIR (cosine-tapered) and applied by overlap-save convolution. Left/right and mid/side bands combine to a 2x2 matrix per frequency, so two filters per channel (direct and cross) cover every placement. A low-priority thread designs new kernels and passes them to the audio thread through a lock-free slot; the first block after a change is crossfaded. Offline renders design on the spot, so automation is followed exactly.

FFT order is 12, 13 or 14 at 44.1/48 kHz and rises by one per doubling of the rate, which keeps the resolution in hertz constant. Latency is three quarters of the FFT size, `3 << (order - 2)` samples: half for block collection, a quarter for the symmetric kernel.

## Shared conventions

- Processing is 64 bit, in blocks of at most 64 samples cut on a grid that starts with the stream. Results therefore do not depend on the host's buffer size.
- Parameter changes are smoothed; nothing allocates, locks or waits on the audio thread.
- Bypass crossfades to a dry signal with the same latency.
- Input that is not a finite number is replaced by silence.
