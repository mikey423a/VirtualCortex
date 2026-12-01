# Windows verification for Virtual Cortex 6.59.0

Verified December 1, 2026 Toronto time. [Windows Actions run 46618635517](https://github.com/mikey423a/VirtualCortex/actions/runs/46618635517) compiled the Windows x64 standalone EXE and VST3 from `3762a9409c89add61a07ae767ffd5d2e90351deb` with JUCE 8.0.10 and ASIO enabled. Job `142542208079` passed all 52 CTest checks, pluginval strictness 5, the 10-second standalone startup check, and the installer installation and removal checks.

The Custom row mixer menu now names the source block and carries its type and bypass state into confirmation. The native processor regression rejects a stale menu after replacement or bypass of the source and accepts the same route when the source is restored. The test exercises the insertion callback path. Physical mouse interaction with the popup and real DAW transport remain pending.

[Download the installer and VST3 ZIP](https://github.com/mikey423a/VirtualCortex/actions/runs/46618635517/artifacts/15472476916). The downloaded ZIP matched Actions SHA-256 `d34d2166d9f2d170fde29b03f136aaea0179c22e821ff7301ec328a0d019a430`. All four payloads matched the build manifest and the VST3 ZIP contained the Windows x64 module.

- Installer SHA-256 `2ee0485716cecac732c55e99eaa002c9ba0bd90af0013071fb715bd488d6b5b5`.
- VST3 ZIP SHA-256 `11a1141c3c6ed9af3de5f5640eb46822b52ad3fd79b41358a7dcc639fa4b1239`.

The [build logs and native screenshots](https://github.com/mikey423a/VirtualCortex/actions/runs/46618635517/artifacts/15472516620) matched Actions SHA-256 `f85d4e6234d9fb742b36a5143a2ffa81d4d384cf157f34d712deb0edefd7d6f5`. Native parallel grid captures at 2560 × 1440 and 822 × 600 differ from 6.58 only in the footer version glyph. Anubis hardware and Windows 11 desktop testing remain pending.
