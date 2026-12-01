# Windows verification for Virtual Cortex 6.57.0

Verified November 30, 2026 Toronto time. [Windows Actions run 46556754053](https://github.com/mikey423a/VirtualCortex/actions/runs/46556754053) compiled the x64 standalone EXE and VST3 from `67b28e94b1ac9f3879840d39c54f16933923c570` with JUCE 8.0.10 and ASIO enabled. Job `142333660653` passed all 52 CTest checks, including the native processor regression for retaining a saved tap during rejected parallel insertion and the native parallel layout test. Pluginval strictness 5 passed. The standalone stayed open for the 10-second startup check. Inno Setup installed and removed the application and VST3, and the installed VST3 matched the compiled module.

[Download the installer and VST3 ZIP](https://github.com/mikey423a/VirtualCortex/actions/runs/46556754053/artifacts/15443358855). The downloaded archive SHA-256 matched the Actions digest `40e39b68c85ce7bbf76cbeae5c7801b81edaffd95c86b7f973312650b3da2101`. All four downloaded payloads matched the build manifest and the VST3 bundle contained the expected Windows x64 module.

- Installer SHA-256 `771a8772ad09a2e399ebd08dce00c8a2ffcc2d332744ab93b3e1524478e2b62e`.
- VST3 ZIP SHA-256 `4dcce37cc98a505990e0d2f19bd7803195c234f2358d8aa2cf040e65e405a69b`.

The [native screenshots and build logs](https://github.com/mikey423a/VirtualCortex/actions/runs/46556754053/artifacts/15444336496) matched their Actions archive digest `f180d1f0d65b8552d90bae9636d4fbeab4e4c9c94a76b19a64f3de4c743b699d`. The reviewed 2560 × 1440 and 822 × 600 screenshots show the four labeled rows and an inserted plate reverb fed by the cabinet tap. The decoded image differences against 6.56 are confined to the footer version glyph.

See [saved-tap behavior](PARALLEL-DORMANT-TAP.md). Next verify physical mouse interaction with the parallel popup, fullscreen on Windows 11, and transport and live monitoring in a DAW. Anubis I/O and subjective listening remain user-side. The installer is unsigned.
