# Shred Lead factory rig

The **Shred Lead** preset loads a one-row series rig for fluid, mid-forward shred leads. It uses original Virtual Cortex effects and a built-in cabinet filter, so it needs no external capture or impulse response. The factory preset replaces the current rig and scene bank. Save the current preset first if you want to keep it.

| Slot | Block | Settings |
| --- | --- | --- |
| A | Tight High Gain | 28 dB gain, −2 dB bass, +3 dB mids, −0.5 dB treble, +1 dB presence, 0.18 sag, −7 dB output, 0.65 Tight |
| B | Cabinet | Built-in cabinet filter |
| C | Low/High Cut | 72 Hz high-pass, 6.6 kHz low-pass, full mix |
| D | Grid Stereo Delay | 310/410 ms, 28% feedback, 42% cross feedback, 21% mix, 52% ducking, 190 ms duck release |
| E | Stereo Plate Reverb | 1.55 s decay, 16 ms pre-delay, 10% mix |

Start with the bridge pickup. Reduce Gain slightly and raise Tight if the low strings smear. For a lower-output single-coil, back off Tight and add gain to taste. Switch the delay and plate off for a dry comparison before adjusting the amp.

## Verification

- 35 of 35 portable C++ targets passed. The amp and Shred Lead render tests also passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled.
- The preset grid ran at 44.1, 48 and 96 kHz. A synthetic picked-note input with identical left/right feeds measured a −5.16 dBFS peak at 48 kHz. Early signal energy was 2.84 dB below the dry-only amp and cabinet chain. Delay-only stereo difference energy during notes was 9.91 dB below the equivalent unducked chain. The full rig produced a measurable stereo tail after the input ceased.
- The native test checks selection via the factory preset menu, reset of preexisting bypass, post-delay and scene state, the exact grid and control values, state serialization and captures at 2560 × 1440 and 822 × 600. Windows CI has yet to execute it.

The source is staged on top of the 6.56 amp candidate `e5fe5a9e2e377a3c7109cef4cc05f78d2d818da9`. The frozen 6.55 candidate is separate. Windows compilation, native review, packaging and pickup-specific listening remain pending. The test fixture measures signal behavior and headroom for its input level.
