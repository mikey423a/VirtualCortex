# Native JUCE verification of Chordal Resonator

November 29, 2026. Based on 7586dac396c0520a1a4916e583ed51d3609e9a7c. Compiled the real processor, editor and review/test sources with JUCE 8.0.10 and GCC 14 on x86-64 Linux. The native processor audio suite passed (NAM disabled). In the timing regression a note-on 37 samples into one block and all-notes-off 13 samples into a later block produced exactly the same float output as a host splitting the blocks at both events. The test checked unchanged output before the note, channel filtering, and no incoming-note echo. A new serialized-state test passed for both current settings and a legacy state lacking transpose and MIDI follow.

The native editor showed ON next to an unchecked MIDI follow box. The caption now follows the control value. A focused run selected Minor 9 through the actual editor control, checked its fifth voice and both follow captions, and produced the screenshots below. All six notes, transpose, the MIDI toggle and both page buttons fit in the two reviewed views.

- [2560 by 1440](native-voicing/chord-voicing-2560.png)
- [822 by 600](native-voicing/chord-voicing-822.png)

Run the review binary with an output directory and --voicing-only to reproduce the focused snapshots. The full layout suite stopped at the standalone F11 assertion in the headless Linux environment. OS fullscreen, physical interaction, VST3 host integration, Windows validation and installer checks remain pending. Next focus: sustained-note MIDI handling under overlapping notes and host transport/panic, and physical fullscreen on Windows when CI resumes. No Windows run or build branch update.
