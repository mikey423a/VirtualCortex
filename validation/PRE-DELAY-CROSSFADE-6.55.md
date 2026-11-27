# 6.55 Plate and Shimmer pre-delay crossfade

**Pre-delay Crossfade** is an optional per-slot switch for Stereo Plate Reverb and Shimmer Reverb. On Shimmer it sits on the Reverb page. It blends between two fixed delay taps over 30 ms so changing the time does not sweep a moving read head through the input. A mid-fade change queues the latest setting. Switching it off finishes the active fade before resuming the original glide. The reverb tank keeps running through the change.

Previous presets retain the original glide by default. Both switch IDs append to the existing settings. The switch affects how the time changes, and both modes can settle at the same delay. During a crossfade the two taps may still interfere when they contain signals of different phase.

## Verification

- All 34 portable C++ targets passed, including the updated grid endpoint and editor page checks. AddressSanitizer and UndefinedBehaviorSanitizer passed on the six-effects test target with leak detection disabled.
- At 44.1, 48 and 96 kHz, the Plate test changed pre-delay from 0 to 100 ms with sustained 400 and 700 Hz test tones that align at both taps. The crossfade matched the fixed-delay wet reference sample for sample. The original glide differed during the change. These are phase-matched measurement signals, and no general listening equivalence follows.
- The Plate and Shimmer tests covered rapid retargets, toggling while a fade runs, restart and changing the setting while a tail rings. The grid tests verified that both effects reach the new 225 ms tap and exactly match a static reference when a later impulse arrives.
- With the new switches off, a comparison against the prior candidate rendered 480,000 stereo frames across both effects at 44.1, 48 and 96 kHz, including pre-delay and other control changes. Both raw outputs had SHA-256 6814f9c69e78757ac114cf6ea9b045706abdce40461a7946717823b8c16345d6 and matched byte for byte.

Native fixtures cover the switch, restoring earlier presets and screenshots at 2560 × 1440 and 822 × 600. Windows compilation, native screenshots, pluginval, installation, package checks and hardware listening are pending. The candidate stays off the build branches until the December 1 Actions reset. The latest verified Windows build is 6.54.
