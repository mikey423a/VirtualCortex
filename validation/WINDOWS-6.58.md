# Windows verification for Virtual Cortex 6.58.0

Verified November 30, 2026 Toronto time. [Windows Actions run 46565187613](https://github.com/mikey423a/VirtualCortex/actions/runs/46565187613) compiled the x64 standalone EXE and VST3 from `636381c5ab3f0b151073add24d087042eaf92804` with JUCE 8.0.10 and ASIO enabled. Job `142362238388` passed all 52 CTest checks, pluginval strictness 5, the 10-second standalone startup check, installer installation and removal, and verification of the installed VST3 module.

The native processor regression simulates a stop and restart during host bypass. The resumed output matches an explicit MIDI panic, differs when stale sustain remains, and responds to held live MIDI sent while stopped. Dry audio and MIDI passthrough pass the bypass checks, and the rendered effect tail retains nonzero energy after re-enabling. The test uses a simulated playhead and explicitly calls the JUCE bypass callback. Behavior depends on the DAW continuing to send blocks, transport information and MIDI while bypassed.

[Download the installer and VST3 ZIP](https://github.com/mikey423a/VirtualCortex/actions/runs/46565187613/artifacts/15447986533). The downloaded archive matched the Actions SHA-256 digest `79a6b5d691e561f9c3169f37b08e06f5a582c42c7f18585a3bfc9fce21c1aeed`. The four payloads matched the build manifest, and the VST3 ZIP contained the expected Windows x64 module.

- Installer SHA-256 `ef0602465c96d342af4edc9eafe9efb3ef9fb6e056e5d84c0392de71df294608`.
- VST3 ZIP SHA-256 `ac1ecc2f30763ca6b2e5968ece128d6c246a9499c32bacefd33d1cd9748bc5bd`.

The [downloaded native screenshots and build logs](https://github.com/mikey423a/VirtualCortex/actions/runs/46565187613/artifacts/15447518813) matched their Actions digest `f3e9798bfb92fe483cf1fe04e1378cfa37f7dbb4574ba9b80d5fd1ac2bc3652e`. The native parallel layout test passed at 2560 × 1440 and 822 × 600. The image comparison against 6.57 found changes within the footer version glyph only.

Remaining checks cover the parallel popup with physical mouse input, fullscreen on a Windows 11 desktop, and stop/restart and live monitoring in a DAW. Anubis and subjective listening remain user-side. The installer is unsigned.
