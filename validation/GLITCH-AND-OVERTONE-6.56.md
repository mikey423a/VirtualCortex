# Glitch Repeat and Feedback Overtone

Two original blocks are available in the 6.56 source candidate under **Catalog → Playable Only**. The catalog contains 54 playable placements and 689 reference rows.

| Block | Controls and defaults |
| --- | --- |
| Glitch Repeat | Manual Step 125 ms, Fallback BPM 120, Beats per Step 0.25, Tempo Sync on, 4 Bursts per Step, Gate Length 75%, Alternate Reverse off, Mix 65% |
| Feedback Overtone | Threshold −42 dBFS, Harmonic 2, Rise 320 ms, Release 210 ms, Amount 50% |

Glitch Repeat captures the previous step in a rolling history and repeats a short fragment with a soft window at the edges of each burst. The first step passes dry while history fills. Lower the gate length for hard chops and enable Alternate Reverse to reverse every other burst. The clock follows host BPM when supplied, with the internal tempo as fallback. It runs from its own step phase.

Feedback Overtone adds a synthesized harmonic to the immediate dry path. Harmonic 2 is an octave up, Harmonic 3 is an octave plus a fifth, and Harmonic 4 is two octaves up. Place it ahead of heavy drive or pitch effects for clearer tracking. Use it on single notes and held bends. The overtone ramps in and releases after the note fades, with a bounded output level.

For Shred Lead, put Feedback Overtone before Tight High Gain. Add Glitch Repeat after the Cabinet and before Delay and Plate to keep the main trails flowing around the stutters.

## Verification

- At 44.1, 48 and 96 kHz, Glitch Repeat applied a 100 ms step at 150 BPM with 0.25 beats per step. Tests checked forward and reversed slice content, gate duty, unchanged silent channel, a live tempo change at maximum capture length and cleared history after restart.
- Feedback Overtone tracked a 220 Hz synthetic input at those three sample rates. Harmonics 2 and 3 produced 440 and 660 Hz respectively. Tests checked the swell, release, stereo isolation and exact dry behavior at zero amount.
- The offline WAV tests verified that host sync matched manual timing byte for byte at the same division. They also checked the reverse control and the overtone tail. Three previous rigs matched the prior render byte for byte on 38,400-frame stereo fixtures.
- All 35 portable C++ targets passed. The advanced grid target passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. The slot movement and serialization suite includes both new IDs.

The source builds on commit `eee8da38a1b197d2e0058f882dc674908cc6618f`. Native checks cover the new catalog actions, continuous and stepped controls, and captures at 2560 × 1440 and 822 × 600. Windows compilation, native review, installer packaging and hands-on guitar listening remain pending. The frozen 6.55 build and public build branch heads are separate from this candidate.
