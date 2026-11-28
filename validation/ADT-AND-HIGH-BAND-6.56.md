# Stereo ADT and High Band Tamer

The 6.56 source candidate now has 52 playable catalog placements and 689 reference rows. These two original devices are insertable in any grid slot.

| Device | Controls and defaults | Use |
| --- | --- | --- |
| Stereo ADT | Doubling Delay 16 ms, Right Offset 9 ms, Drift 0.45 ms, Drift Rate 0.55 Hz, Wet Tone 6.5 kHz, Mix 25% | Artificial double tracking with separate short wet delays and a direct dry signal. Try after the cabinet for wide lead lines. |
| High Band Tamer | Corner 3.2 kHz, Threshold −26 dBFS, Max Cut 9 dB, Attack 3 ms, Release 80 ms, Mix 100% | Stereo-linked dynamic treble cut. Try after the cabinet to soften harsh picking while retaining quieter upper harmonics. |

ADT blends the two wet voices into mono when the slot runs in a mono path. The amount and timing affect mono tone because the direct and doubled signals can comb-filter. High Band Tamer applies a common reduction to the two channels, using the louder upper band to drive the envelope. Its threshold measures the filtered signal.

## Verification

- The two devices passed portable audio checks at 44.1, 48 and 96 kHz. At 48 kHz, the ADT impulse appeared at frame 768 on the left and frame 1200 on the right with Drift off and Mix at 100%. Checks covered independent tap movement, maximum delay settings, stereo width, a silent input channel and the undelayed dry path.
- In the 48 kHz two-tone fixture, High Band Tamer reduced the loud 7.1 kHz tone by 3.64 dB and changed the 180 Hz tone by about −0.01 dB. The linked detector preserved the stereo level ratio for identical material at different levels. Below-threshold material returned to unity after the envelope released.
- WAV renders exercised both named blocks and their controls. Default routing, Auto Swell into delay and plate, and Octave Fuzz into Tight High Gain and Cabinet all matched the previous renderer byte for byte on 38,400 stereo frames each.
- The 35 portable C++ targets passed. The advanced grid target passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. Its existing move and serialization fixture covers these two IDs. Catalog import and deterministic generation also passed.

This work builds on commit `0a7764c497e3686aa4cfcff1118f6a2d2a95d1b0`. The native suite includes catalog actions, controls and snapshots at both 2560 × 1440 and 822 × 600. Windows compilation, native inspection, packaging and guitar listening remain pending for the candidate. The build branches and frozen 6.55 are separate.
