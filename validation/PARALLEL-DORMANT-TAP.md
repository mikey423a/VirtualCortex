# Preserve saved taps during parallel insertion

A disabled, empty row in Custom row mixer mode can retain a tap for a disconnected source. The preset stores the tap even when the source is inactive. Such a row now stays available for manual routing and is excluded from Add in Parallel, which otherwise could overwrite the saved tap. Parallel rows mode still uses its independent input and leaves the saved custom routing available. Preset format and the audio routing engine are unchanged.

GCC C++17 passed the portable custom routing, stateful effect routing, routing modes, wire hit, advanced grid and resonator transport suites. The custom routing test rejects a row with a saved inactive tap and a row feeding a later branch. Removing the new tap comparison reproduced the expected regression failure.

The processor regression is staged to check destination eligibility and rejection without overwriting the saved tap. A new JUCE build, physical popup interaction, and DAW transport checks remain pending. Windows 6.56 stays at its verified release.
