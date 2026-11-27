# 6.55 Tape Echo and Reverse Delay ducking

Tape Echo and Reverse Delay have optional Ducking and Duck Release controls on the Tempo / Duck page. This page also has manual time and the existing tempo sync controls. The normalized Ducking amount defaults to zero and Duck Release defaults to 250 ms, with a 20–2000 ms range.

The louder dry input channel drives one gain envelope for both wet outputs. The attack time constant is 5 ms. Release controls how quickly the repeats return as the input falls. Gain is applied after the delay's feedback path, so the ducked level does not change what the delay records or feeds back. The dry contribution retains its normal mix level.

## Portable verification

- At 44.1, 48 and 96 kHz, the sustained-tone fixture tested right-input-only triggering with active repeats on both channels. At 48 kHz, maximum Ducking reduced measured wet energy by about 15.3 dB during the playing window in both effects.
- Measured 120–190 ms after input ended at 48 kHz, the 25 ms Release render recovered to within 0.14 dB of the unducked wet energy. With 850 ms Release it remained about 14.1 dB lower. These results are specific to the tested input, delay and feedback settings.
- Returning Ducking to zero exposed the same feedback tail as the continually unducked instance, sample for sample. Zero Mix passed dry audio exactly. Grid tests exercised both control mappings.
- The default-off result matched the previous candidate byte for byte across 600,000 stereo frames at the three sample rates, including tempo and time changes, feedback changes and Tape Echo's Smooth Drive. Both renders had SHA-256 9cc74dbdd4a59dbf80d08ebc915700d9f4ed6abcf38a18c434e9aefabd6f4d2f.
- All 34 portable C++ targets passed. The effects suite also passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. The parameter contract and generated catalog check passed.

Native review fixtures exercise parameter binding, the default when an older preset omits Ducking, and both editor sizes. They will run alongside Windows EXE and VST3 compilation, pluginval, startup, and installer checks after the December 1 Actions reset. Hardware listening remains pending. Version 6.54 is the latest verified Windows installer.
