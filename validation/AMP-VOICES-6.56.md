# 6.56 original amp voices

**American Clean** and **Tight High Gain** are separate insertable amplifiers in the grid and Playable Only catalog. Both expose Gain, Bass, Mid, Treble, Presence, Sag and Output. American Clean adds Bright. Tight High Gain adds an adjustable input high-pass called Tight and uses cascaded gain stages with filtering between them. Both use two-times oversampling around the nonlinear stages and share the grid's existing preset and slot-move handling.

Use a Cabinet block or cabinet IR after the amp to add speaker filtering. The legacy Amp remains the entry point for loaded NAM and VCMLP1 models. The new voices are original algorithms. No factory captures, cabinet IRs or named commercial model weights are bundled.

The registry now contains 48 playable entries including separate grid and global placements, plus the existing 689 reference entries.

## Portable verification

- At 44.1, 48 and 96 kHz the tests covered gain response, Bright, bass EQ, Tight, Sag, silent-channel isolation, parameter changes, mono grid binding and restart. At 48 kHz, the American Clean 500 Hz fixture measured 0.30% distortion through the fifth harmonic at its default gain and 0.035-peak input, and 22.35% at maximum gain and 0.12-peak input. These are different input and control settings from the measurement fixture.
- Tight High Gain at 48 kHz attenuated a 62.5 Hz fixture by 8.16 dB at maximum Tight compared with minimum Tight. The corresponding 1 kHz fixture retained more than 90% of its amplitude. Maximum Sag reduced the sustained-load fundamental by 2.87 dB in the tested high-gain setting.
- The WAV renderer verified that both voices produce distinct output and a downstream Cabinet affects the result. Existing amp/effect and default routes matched the frozen 6.55 renderer byte for byte on the 14,400-frame stereo fixture. The advanced grid tests cover both new device IDs, state on move, and serialization.
- All 35 portable C++ targets passed. The amp voice tests passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. The WAV, parameter binding and catalog importer/generation tests passed.

Windows compilation, native editor and preset checks, package verification, Anubis and guitar listening remain pending. The new amp work is staged for 6.56 separately from the frozen 6.55 candidate. Neither build branch was advanced for this change. Version 6.54 remains the latest verified installer.
