# 6.55 pitch and offline rendering follow-up

**Shorter Delay** is an optional grid control on Polyphonic Pitch Shift. It uses the same frequency analysis and reshapes the overlap of the rendered signal. It defaults off, including in earlier candidate presets that lack the property. Both window outputs share an FFT and are computed continuously during processing. Changing the setting fades between them in 20 ms. Reversing a change mid-fade reverses the fade from its current position.

| Sample rate | Standard wet path | Shorter wet path |
|---|---:|---:|
| 44.1 kHz | 2048 samples / 46.44 ms | 1280 samples / 29.02 ms |
| 48 kHz | 2048 samples / 42.67 ms | 1280 samples / 26.67 ms |
| 96 kHz | 4096 samples / 42.67 ms | 2560 samples / 26.67 ms |

The numbers are internal wet-path delays. Audio interface buffers and other plugins contribute additional latency, and the VST3 host receives no separate compensation for this grid effect. Musical listening and Anubis performance remain unverified.

After independently driven stereo audio, going through a mono routing interval previously left the right channel with stale tracked phases and missing wet samples when stereo resumed. Both channel histories now remain current after they first differ. Identical input histories share one FFT until their first split. The regression reproduced the right-channel failure before the fix and matches a continuous stereo reference sample for sample after mono routing in both modes.

The offline WAV renderer now handles all 18 advanced grid effects via their catalog names. Config files can override a control by ID in native units. Unknown control IDs, out-of-range values, non-finite input and nonbinary switch values fail with the relevant line number. Existing unquoted names and normalized standard-block parameters remain supported. Synced delays use their configured fallback tempo during offline rendering.

## Verification

- GCC compiled and ran 34 portable C++ targets, including the separate routing-mode and grid Stereo Delay targets. The updated parser and WAV tests passed with the final change. The effect characterization passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled.
- At 48 kHz the offline WAV tool matched its reference tones at both the 2048- and 1280-frame offsets. The synthetic low-B chord retained all three shifted voices at −5 semitones in Shorter Delay mode at 44.1, 48 and 96 kHz. The 48 kHz amplitudes were approximately 0.097, 0.103 and 0.095 for 0.1-amplitude input voices.
- A sustained stereo switching fixture completed both fades and a rapid reversal, with a maximum adjacent-sample step of about 0.0081 on the measured channel. This covers the fixture and does not establish universal click-free behavior.
- A direct comparison against parent commit `37560a12223900c3c4cae223e2f2547a841776be` rendered standard pitch and shimmer at all three sample rates. The 480,000 stereo frames used changing controls and input transitioning from identical to independent channels and then to silence. The renders matched bit for bit. SHA256 `f9ba13b69ab48b86849667f185d620e3c20783bae5834e5ee929648ee12db0d1`.
- WAV format, model serialization parity, training/alignment, neural benchmark smoke, 138 host parameter bindings, and catalog generation/identity checks passed. The unchanged HTML importer fixture requires BeautifulSoup, which was absent locally.

Native Windows fixtures now cover the Shorter Delay editor at 2560 × 1440 and 822 × 600, visibility, binding, and defaulting off when the preset property is absent. Windows compilation, actual screenshots, pluginval, standalone startup, install/uninstall, and package hashes are pending. The candidate stays off the Actions build branches until the December 1 quota reset, and 6.54 remains the verified installer.
