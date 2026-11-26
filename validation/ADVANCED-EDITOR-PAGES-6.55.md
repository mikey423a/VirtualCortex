# 6.55 advanced effects editor pages

| Grid effect | First page | Second page |
|---|---|---|
| Reverse Delay | Sound | Tempo Sync, Fallback BPM and Window Beats together on Tempo |
| Tape Echo | Sound | Tempo Sync, Fallback BPM and Delay Beats together on Tempo |
| Shimmer Reverb | Reverb | Interval, Pitched Feedback and Pitched Damping together on Pitch |
| Rotary Speaker | Fast Speed, Slow, Fast and Drum Ramp together on Speed | Crossover, Depth, Horn Balance, Stereo Spread and Mix on Sound |

Named buttons jump between the two pages for these four effects. Single-page devices hide the page buttons. Page changes discard uncommitted text before reusing a knob, then reload its assigned parameter. Paging and layout stay in the editor. Device IDs, names, control indices, DSP and serialized settings are identical to the preceding candidate.

Portable checks exercise access to every control exactly once across all 18 advanced effects, the four named groupings, and the existing sequential order on other devices. All 34 portable C++ targets passed. The pending native tests exercise every control binding, labels and returning to the first page without changing parameter values. Named pages are included in the native capture fixtures at 2560 × 1440 and 822 × 600.

The candidate is staged off the build branches until the December 1 Actions reset. Native compilation, actual Windows screenshots, installer checks and hardware listening remain pending. The latest verified Windows build is 6.54.
