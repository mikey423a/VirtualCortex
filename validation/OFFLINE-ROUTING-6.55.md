# 6.55 offline WAV routing

The WAV renderer accepts Parallel, Series, Dual Mono and Custom routing through its grid text file. It uses the existing PortableAudioEngine and row mixer. Custom configurations describe row inputs, earlier-row source taps, entry slots, signed output, gain, balance, channel mode and averaging. The [renderer guide](../VirtualCortex/README.md#offline-routing) gives the syntax and a Tape Echo into Reverse Delay example.

The parser rejects self and forward connections, invalid tap and entry positions, bad values and Custom directives used with another mode. Errors report a line number. Grid files without a routing directive retain Parallel behavior. A comparison with the parent candidate produced byte-identical 48,000-frame stereo WAVs for both the default renderer chain and an existing grid file.

The WAV fixture verifies a Tape Echo and Reverse Delay series chain, then reconstructs it in Custom mode. The Custom fixture adds two extra delay blocks. Choosing an earlier tap skips one and choosing a later row entry skips the other. Its output matches the series render byte for byte. Moving either route point changes the output. The same test verifies isolated Dual Mono channels and polarity, balance and summing from the first frame.

All 34 portable C++ targets passed. The WAV tests also passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. The parameter binding contract and generated catalog check passed. Native Windows builds and installer tests remain pending the December 1 Actions reset. The latest verified installer is 6.54.
