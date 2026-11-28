# Spectral Glitch

The 6.56 source candidate adds playable grid block 57. It repeats short slices of a selected stereo frequency band and adds the difference back to the live signal. Band Centre and Bandwidth set the region. The slopes are gradual. Controls include manual step length, host tempo sync, fallback BPM, beat division, burst count, gate length, alternate reverse and mix. The first step passes the live input while history fills.

For a lead preset try the block after the cabinet, centre 2200 Hz, width 2 octaves, four bursts, gate 65 percent and mix 60 percent. At 120 BPM a quarter-beat step is 125 ms.

## Local verification

Synthetic tests exercise band selection, retuning, stereo isolation, first-step passthrough and exact dry mix at 44.1, 48 and 96 kHz. With centre 1800 Hz, width two octaves, 40 ms steps, four bursts, gate 30 percent and full mix, a 48 kHz render changed an 82 Hz sine by −42.5 dB RMS relative to its input. The same measurement on an 1800 Hz sine was −6.1 dB. Both used a 0.3 peak sine and the final 200 ms of a 350 ms render. This measures the changed signal for this setting.

The offline WAV suite checks named slot placement, byte-identical synced and manual renders with equivalent timing, reverse operation and exact dry mix. Catalog consistency passed for 56 playable placements and 689 reference entries.

Parent candidate f8370edb488613c90a67e3aef6a09cb64655ab18. Windows CI, pluginval, native GUI inspection and installer verification are pending. Latest verified Windows release is 6.54.
