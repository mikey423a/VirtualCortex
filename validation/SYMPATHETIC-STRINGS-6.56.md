# Sympathetic Strings in the 6.56 source candidate

Built on e01cf216a6464d70bb6e97542ac11e81e5308515. Grid ID 56 adds six stereo resonances tuned to the root, third, fifth, octave, tenth and twelfth. Set the root using its MIDI note number and switch the third and tenth together between major and minor. The decay control sets the root resonance's time to fall by 60 dB. High damping shortens the upper strings' decay. Each input channel excites only its own bank. The catalog now lists 55 playable placements plus 689 reference entries.

For a lead in A minor, try root 45, Minor enabled, decay 1.5 seconds and mix 20 percent between the cabinet and delay. Picking an A, C or E should leave more ringing than nearby out-of-key notes.

## Local validation

All 35 portable C++ targets passed with GCC, including tuned excitation, major/minor third selection, decay after silence, channel isolation, exact dry mix and cleared state on restart at 44.1, 48 and 96 kHz. The catalog generator consistency test passed. The offline WAV suite passed, including named slot placement, different major/minor renders and byte-identical dry output. The device is opt-in and existing block IDs and parameter defaults are preserved.

Pending Windows CI, pluginval, native editor review, installer and artifact verification, followed by listening and Anubis hardware tests. The delivered Windows build remains 6.54. This candidate has not been promoted.
