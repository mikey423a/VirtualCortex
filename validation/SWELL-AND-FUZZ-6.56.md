# Auto Swell and Octave Fuzz

Two original grid devices are available in the 6.56 source candidate under **Catalog → Playable Only**. The catalog contains 50 playable placements and 689 reference rows.

| Device | Controls and defaults | Use |
| --- | --- | --- |
| Auto Swell | Threshold −38 dBFS, Rise 280 ms, Rearm 40 ms, Mix 100% | Stereo-linked attack fade with a sustained unity level. Put it before delay and reverb. Increase Rise for slower swells or lower Threshold for softer picking. |
| Octave Fuzz | Drive 24 dB, Octave Blend 70%, Tone 4.2 kHz, Output −5 dB | Symmetric fuzz blends into an even-harmonic waveshaper with 2× oversampling and DC removal. Use single notes ahead of the amp for a clear octave overtone. |

Auto Swell uses a peak envelope with a rearm level 6 dB below the trigger. Rearm measures how long the envelope remains below that level. Its setting is therefore shorter than the total time a decaying note may need before retriggering. Octave Fuzz generates harmonics from the input waveform, so simultaneous notes also produce intermodulation.

## Verification

- All 35 portable C++ targets passed. The advanced grid tests passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. Regression tests cover slot movement with live effect state and serialization of both new IDs.
- At 44.1, 48 and 96 kHz, Auto Swell reached about 50% gain at 90 ms with a 180 ms rise, kept unity during sustain and retriggered after the longer quiet gap. A shorter 20 ms gap preserved the held envelope in the fixture. Stereo gain stayed linked, restart reset the envelope and Mix at zero passed the dry fixture.
- With a 440 Hz sine, full Octave Blend emphasized the 880 Hz overtone and reduced the fundamental to below 1% of its level at zero blend. At 48 kHz, changing Tone from 4.2 kHz to 650 Hz lowered the overtone by 4.34 dB. The silent channel stayed silent. These fixtures characterize the controls and do not quantify aliasing or guitar listening quality.
- The WAV renderer exercised both named slots. The 38,400-frame stereo output for three existing configurations matched the previous candidate byte for byte. The configurations were a default route, American Clean into Cabinet, and Tight High Gain into Cabinet, Grid Stereo Delay and Stereo Plate Reverb. The Shred Lead portable test also passed.

The source builds on the Shred Lead candidate `b08920ad8fc9d4f7f73edba03e0d1e634e5027a3`. The native UI suite includes both new catalog entries, control bindings and captures at 2560 × 1440 and 822 × 600. Windows compilation, these native checks and packaging remain pending. Build branches and the frozen 6.55 candidate remain at their previous revisions.
