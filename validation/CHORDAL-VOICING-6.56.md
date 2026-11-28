# Chordal Resonator voicings and incoming MIDI

Source candidate based on adb171faf4fb47c039269ea7d9fa6b90522019ef. On VOICING, Apply chord writes six editable notes. Minor 9, Open Fifths and Suspended use voice one as root, lowering the voicing in octaves when necessary to fit the editable range. Transpose shifts the entire resonator by up to two octaves in either direction. It does not rewrite the notes. Existing states default to zero transpose and MIDI follow off.

With Follow MIDI Ch 1 on, route a MIDI track to the effect and keep feeding the guitar into its audio input. Held notes drive the tuning. The lowest six distinct held pitches take priority, with shorter chords repeated across voices. Releasing all notes returns to the stored voicing. Note-on with zero velocity, note-off, all-notes-off and all-sound-off are handled. MIDI notes do not pluck the model. Input is consumed separately from outgoing tracking messages. Host events split the grid render at their sample offsets. DAW routing and device behavior await native verification.

## Checked locally

All 35 portable targets and the offline WAV suite passed. Regressions cover all three shape intervals, upper-range voicings, disabled MIDI, channel filtering, held note ordering, releases, panic, transpose equivalence and idle MIDI. GCC syntax-checked the processor, editor and native test sources against JUCE 8.0.10 headers. The native test cases for MIDI offsets, preset isolation and editor interaction are staged for Windows CI.

For recorded-guitar validation, used seconds 10–28 of pedalnet data/in.wav (44.1 kHz mono, Git blob dd861e84635e83205f1162c376a932597b4a569b), followed by four seconds of silence. Source: https://github.com/teddykoker/pedalnet . Its README identifies the file as a compilation of IDMT-SMT-Guitar samples. The test checks recorded guitar; the excerpt's individual playing techniques and tracking chain are unclassified.

At 65% mix the new renderer produced identical PCM bytes to the parent candidate for String, Tube and Bar with legacy settings. In each material a +12 transpose matched raising all six notes by hand, byte for byte. Output peaks were 13173, 13375 and 14889 PCM16 respectively; no full-scale samples. Render measurements do not establish how the attack and decay feel with a live player.

Pending after the Windows build allowance resets: build EXE and VST3, run native MIDI and GUI tests, inspect the two editor sizes, run pluginval, verify installer install/uninstall and hashes, and test DAW/Anubis routing. 6.54 remains the verified Windows release.
