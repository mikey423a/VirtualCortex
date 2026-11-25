# 6.55 Harmonic Tremolo

**Harmonic Tremolo** is an original stereo grid effect in the Modulation category. A complementary crossover splits each channel into low and high bands. A sine oscillator raises one band while lowering the other. The controls are Manual Rate, Depth, Crossover, Stereo Phase, Mix, Tempo Sync, Fallback BPM, and Beats per Cycle. Mono processing uses the left oscillator phase. Tempo Sync uses the host BPM when present and the preset BPM otherwise. Tempo changes update oscillator speed without restarting its phase.

Tests at 44.1, 48, and 96 kHz cover unity dry output, channel isolation, opposite band modulation, stereo phase offset, mono processing, host tempo, and fallback BPM. At 48 kHz with a 700 Hz crossover, 2 Hz LFO, and full depth and mix, the positive-to-negative LFO peak-window RMS ratio was 9.17 for an 80 Hz input and 0.126 for a 6 kHz input. Slot movement and grid serialization tests cover the new type.

All 31 portable C++ targets and the catalog generation and identity checks passed locally. The advanced-grid target passed AddressSanitizer and UndefinedBehaviorSanitizer with leak checks disabled.

The catalog now has 39 playable entries, including separate grid and global placements, alongside 689 reference records from the existing snapshot. Native fixtures cover catalog selection, installation into a slot, all editor controls, preset recall, and screenshots at 2560 × 1440 and 822 × 600. Native Windows execution and screenshot review are pending. The candidate remains off the Windows build branches until the December 1 Actions reset. Version 6.54 is the latest verified installer.
