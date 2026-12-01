# Windows verification for Virtual Cortex 6.61.0

Glass Arp is a stereo, audio-excited four-step resonator. The clock feeds one tuned voice at a time while all four continue to ring. Pick a MIDI note number for the root and a minor seventh, major seventh, suspended second or open fifths voicing. Tempo Sync follows available host BPM with a manual fallback. The sequence runs freely and does not align its starting step to the DAW bar. Old device IDs and preset definitions are preserved.

[Installer and VST3](https://github.com/mikey423a/VirtualCortex/actions/runs/46632304350/artifacts/15480287043) · [Windows run 46632304350](https://github.com/mikey423a/VirtualCortex/actions/runs/46632304350) · [Native screenshots and logs](https://github.com/mikey423a/VirtualCortex/actions/runs/46632304350/artifacts/15479782706)

Compiled source `6ff0b6590dd3d7da016ce68a1ebf28d9bb32895c` in job 142589719003. Windows EXE and VST3 compilation, all 52 CTest checks, pluginval strictness 5, standalone startup and installer install/uninstall passed. At 44.1, 48 and 96 kHz the audio regression checked the tuned impulse response and decay through the next clock step, every note in all four voicings, host BPM override, silent-channel isolation and dry mix. Grid move tests cover all 32 advanced devices. Reviewed all eight editor controls and the labeled slot in native screenshots at 2560 × 1440 and 822 × 600.

The downloaded release archive matched SHA-256 `9d80ec126f1f38e753b2598f6763f08a8526587f2e4e1c67c8825303ec3c9fce`; the downloaded logs archive matched `635b2d988cf343c372f80e63cd8d794301d37b588928050c5942c25eca5981f3`. The verifier passed all four payload hashes and the Windows x64 VST3 member check.

- Installer SHA-256 `e95c6bc08f6b3345bfe4abddcfe3efa409d97362a22cea4024c5cbfbd4d540ce`
- VST3 ZIP SHA-256 `9a77f4d1a370f33173e12107774a407da9cc46595d777d566b349695a887417c`

Installer unsigned. Windows 11 desktop, Anubis hardware and listening tests remain user-side. Physical parallel-popup interaction and real DAW transport checks remain open.
