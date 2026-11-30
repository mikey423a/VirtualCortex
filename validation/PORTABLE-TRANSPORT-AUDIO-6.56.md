# Portable resonator transport audio verification

The transport regression now renders the production Chordal Resonator at 44.1, 48 and 96 kHz. The simulated transport stop matches the explicit MIDI panic sample for sample at each rate. The fixture detects a stale pitch if the stop is omitted. After stopping with a sustained note and feeding silence, the next 512 samples retain nonzero resonator energy at all three rates. The render also includes a live note while stopped and a restart.

Six portable tests passed on GCC, covering the updated transport render, advanced-grid state, stateful effect routing, custom routing, routing modes and wire hit testing. The source checkout was recovered from GitHub and its original files were checked against their blob hashes. Host-level JUCE tests, physical popup interaction and the Windows release continue to require a native build. Windows Actions were held on November 30.
