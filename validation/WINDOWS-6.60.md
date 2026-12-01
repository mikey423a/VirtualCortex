# Windows verification for Virtual Cortex 6.60.0

Petal Cascade is a stereo granular pitch delay. Each feedback pass transposes the previous repeat again. Cross Feedback moves energy between channels and Repeat Tone darkens successive repeats. Vowel Current uses two resonant formants to sweep guitar audio through oo, ah and ee. Mouth sets the resting sound, signed Pick Response sets the direction of the sweep, and Release controls its return. Both are independent six-control grid devices. Existing device IDs retain their meanings.

[Download installer and VST3](https://github.com/mikey423a/VirtualCortex/actions/runs/46630091208/artifacts/15477514430). [Windows run 46630091208](https://github.com/mikey423a/VirtualCortex/actions/runs/46630091208) built commit `c1b0f3a05d0cc6cc8db02e888a36ad54ca2ed709`. Job 142582019652 passed all 52 CTest checks, pluginval strictness 5, standalone startup and installer installation/removal. The first candidate failed MSVC compilation of the new regression fixture. Brace initialization resolved the ambiguity. The corrected build manifest read 6.60.0 from the standalone executable.

Portable tests at 44.1, 48 and 96 kHz checked the 200-to-400 Hz octave shift, feedback into the opposite channel, pick-driven and static upper formants, silent-channel isolation and exact zero-mix dry output. Grid move tests covered all 31 advanced devices. The Windows native processor suite includes scene and preset round trips and callback allocation checks for the new IDs. The playable catalog now contains 59 entries including grid variants.

Both downloaded archives matched their Actions digests. The verifier checked all four packaged payloads and the x64 VST3 bundle member.

- Package ZIP SHA-256 `299c6067989395b7664c53fbc31c24ed7d71db7396535b5ac364edc2180d554c`
- Installer SHA-256 `347c34653775ab75ab49fea13ec57765d39929f46f8d92306b8d49c5e1af241b`
- VST3 ZIP SHA-256 `a368a1ccdeb46e18a4d7a9a6fdcc725a94e252c3652eb8e95d81b7db4c4f8237`
- [Diagnostics and native screenshots](https://github.com/mikey423a/VirtualCortex/actions/runs/46630091208/artifacts/15477159780) SHA-256 `98c8dad4e849912942878b728586651b8327cbf13950a86f1279649d05e6d52a`

Reviewed both native device editors at 2560 × 1440 and 822 × 600. Each displayed its six controls and labeled grid slot. Anubis, subjective listening and physical Windows 11 desktop testing remain user-side. The installer is unsigned. Physical parallel-menu interaction and real DAW transport remain outstanding.
