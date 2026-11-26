# Six original grid effects in 6.55

These effects are available under Playable Only in the catalog and in the grid device menu. They add six independent processor types with new IDs 42–47. Existing block IDs, controls, presets and effect algorithms retain their previous behavior. All six use the existing slot, move, scene and preset paths. The registry has 46 playable entries including separate grid and global placements, and 689 reference entries.

| Effect | Controls and behavior |
|---|---|
| Stereo Plate Reverb | Decay, pre-delay, damping, diffusion, width and mix. Four input all-passes per channel feed an eight-line damped feedback tank. |
| Shimmer Reverb | Plate controls plus interval, pitched feedback and pitched damping. A spectral shifter replaces part of two feedback modes in the tank. At zero pitched feedback its output matches the plate for the same settings. |
| Rotary Speaker | Slow and fast rates, drum ramp, crossover, depth, horn balance, stereo spread and mix. Horn and drum have independent speed ramps, amplitude modulation and moving delays. |
| Reverse Delay | Window, feedback, swell, low-pass, width, mix and optional tempo sync with fallback BPM and beats. Overlapped reverse grains read from a shared history. Time changes crossfade over 30 ms and rapid changes queue the latest window. Both manual and synced windows are capped at 2 s. |
| Tape Echo | Time, feedback, drive, tone, wow, flutter, stereo spread, mix and optional tempo sync with fallback BPM and beats. Separate tracks filter and saturate recirculated repeats. Delay-time changes move the read head gradually. Nominal time is capped at 2 s before spread and modulation. |
| Polyphonic Pitch Shift | Transpose −12 to +12 semitones and mix. A phase-locked spectral shifter processes chords directly. Zero transposition and zero mix can pass dry audio exactly. Transposed wet audio has a nominal 42.7 ms delay at 48 and 96 kHz and 46.4 ms at 44.1 kHz. This delay is internal to the effect and the host receives no separate compensation for that grid path. |

See the [effects follow-up](EFFECTS-FOLLOWUP-6.55.md) for the optional shorter pitch delay, the stereo routing fix, and advanced effects in the offline renderer.

## Portable verification

GCC built and ran 32/32 portable C++ test targets. The characterization tests render at 44.1, 48 and 96 kHz, exercise maximum delay storage at 8 and 192 kHz, and include sustained tones, synthetic chords, impulses and setting changes. The advanced-grid tests verify all 18 advanced types through grid moves and serialization. The six new processors render wet audio through the mono grid. Host and fallback tempo renders matched the corresponding manual-time configuration sample for sample. The catalog generation and registry/identity checks passed. The unchanged HTML importer fixture was unavailable locally because BeautifulSoup was absent.

- At 48 kHz, adding 20 ms of pre-delay shifted the wet plate impulse by exactly 960 samples. In the 0.5–1.5 s window the plate fixture retained approximately 0.00177 summed squared sample energy at 3.6 s Decay, versus 3.56e-10 at 0.4 s.
- Shimmer generated a 660 Hz component from 330 Hz input in the calibrated fixture. At 48 kHz its measured amplitude rose from 0.000270 to 0.01498. The 12 s Decay and maximum Feedback stress test remained bounded while the interval and pre-delay changed. This test measures a specific operating case.
- Rotary produced the expected slow and fast modulation sidebands. The 48 kHz speed-change fixture measured a maximum adjacent-sample step of 0.0114 near the switch with a 0.22-peak input.
- A 100 ms reverse fixture played the later of two struck impulses first, with the opposite sign of the earlier strike. Feedback generated further repeats. The sustained-tone fixture measured a maximum adjacent-sample step of 0.00827 at 48 kHz during rapid window changes.
- The 48 kHz Tape fixture measured the first and second repeat peaks at 0.335 and 0.101 at their onsets. With maximum drive the first onset fell to 0.0583. The stereo modulation fixture produced different left and right outputs.
- Pitch tests retained all three expected voices in a low B1-based chord at −2 and −5 semitones. The −2 semitone fixture used 0.1-amplitude notes and measured approximately 0.093, 0.094 and 0.074 at the shifted components. The 48 kHz +12-semitone fixture measured 4.81e-6 amplitude at the 14 kHz fold frequency for a 17 kHz input voice. This fixture does not establish general aliasing, transient quality or suitability for low-latency live monitoring.

The advanced-grid and six-effects targets passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. The maximum-window tests cover enough frames to run the reverse reads through their entire cycle.

## Windows and listening

The candidate is tracked by the commit containing this note. The commit stays off the build branches until the December 1 GitHub Actions reset. Native tests have test cases for all six catalog actions, editor controls at 2560 × 1440 and 822 × 600, preset/scene state and callback allocations. The Windows EXE/VST3 build, native screenshot review, pluginval, standalone startup, installer install/uninstall and hashes are pending. The latest verified installer is still 6.54. Anubis and musical listening remain user-side. The pitch window delay also needs an actual playing check on the user's intended audio setup.
