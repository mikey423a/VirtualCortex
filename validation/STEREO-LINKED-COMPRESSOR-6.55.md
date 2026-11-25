# 6.55 Stereo Linked Compressor

**Stereo Linked Compressor** is a playable grid device under Dynamics. Its louder detector channel controls a shared gain for both channels, preserving their balance during compression. It has Threshold, Ratio, Attack, Release, Makeup, Mix, and Detector HP controls. Mix blends the compressed signal with dry. Detector HP filters the level detector so bass transients can trigger less gain reduction. A 0 Hz setting bypasses that filter. It has independent per-slot state and follows preset recall, scenes, and grid slot moves.

Portable grid tests at 44.1, 48, and 96 kHz cover the 4:1 static gain curve at −18 dB threshold, equal gain with either channel driving the detector, attack and release, exact dry signal at zero Mix, a 50% blend, mono operation, and the detector filter. At 48 kHz, a 40 Hz sine at 0.5 peak produced an output-to-input RMS ratio of 0.392 without Detector HP and 1.000 with Detector HP set to 250 Hz. The legacy Peak Compressor comparison exercised 48,000 samples with varying controls and matched the prior candidate bit for bit.

All 31 portable C++ targets and the catalog registry checks passed locally. AddressSanitizer and UndefinedBehaviorSanitizer passed for the advanced-grid target with leak checks disabled. The legacy comparison SHA-256 is 433b72544d572b5f950479a0c64c773f4cee67565d57c985ab787ee3a2c55da6.

The catalog registry now has 38 playable entries including separate grid and global placements, plus 689 entries from the existing reference snapshot. The native fixtures cover discovery, insertion, controls, preset and scene recall, and editor snapshots at 2560 × 1440 and 822 × 600. The importer fixture needs its Beautiful Soup dependency on the Windows runner.

The candidate is off the build branches to conserve GitHub Actions minutes before the December 1 reset. Windows application testing, screenshot review, and installer verification remain pending. Version 6.54 is the latest verified installer.
