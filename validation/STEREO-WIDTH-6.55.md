# 6.55 Stereo Width

Stereo Width is an original grid utility with Width, Mono Bass, Bass Crossover, and Output controls. Select the grid slot and search for **Stereo Width** in the Catalog. Width ranges from 0× to 2×. Mono Bass reduces low-frequency side energy with an adjustable 40–500 Hz transition. The effect applies equal and opposite corrections to the two channels, so the stereo sum is preserved at unity output. In a one-channel grid the effect applies only the output trim.

At 48 kHz, with a 160 Hz crossover and Mono Bass at full, a 40 Hz test signal retained about 24% of its original stereo difference amplitude and a 1.6 kHz test signal retained about 98%. The test verifies default unity, 2× width, 0× mono, smoothed live width changes, and mid-signal preservation at 44.1, 48, and 96 kHz. The portable slot movement and serialization checks cover the new type. The catalog registry now contains 37 playable entries, including separate grid and global placements, alongside the existing 689 reference entries.

All 31 portable C++ targets and the catalog registry checks passed locally. AddressSanitizer and UndefinedBehaviorSanitizer passed for the advanced-grid target with leak checks disabled.

Native test fixtures cover catalog search and action, all four editor controls, preset and scene recall, and screenshot capture at 2560 × 1440 and 822 × 600. Windows execution and screenshot review are pending. The source commit is held off the Windows build branches until the December 1 Actions reset. Version 6.54 remains the latest verified installer.
