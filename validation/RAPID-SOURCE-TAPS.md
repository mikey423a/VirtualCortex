# Rapid source-tap edits

Candidate based on verified 6.54 (notes 51e65512dce61380e2a9ed2211a61e4220febaa7, Windows run 44722912165).

With Smooth Source Taps enabled, a fresh edit now starts a 5 ms fade from the current mix of live tap signals to the latest destination. This lets rapid edits reverse or redirect a fade immediately. When Smooth Connections is also enabled, a disconnect still fades its last connected tap mix. The downstream delay and reverb remain stateful.

All 31 locally built portable C++ targets passed. The routing and effect tests cover live reversals, disconnect and reconnect during a fade, and a stereo delay feeding a stereo reverb at 44.1, 48 and 96 kHz. With row averaging on or off, the highest sample error against an independent tap/source mix was 1.86265e-08. The old mixer failed the 44.1 kHz rapid edit case with 0.00930543 maximum deviation from that reference. The revised effect-routing executable also passed ASan and UBSan with leak checking disabled. The old and revised routers produced bit-identical output over 48,000 stereo frames with source-tap smoothing disabled and the source-connection, row-entry and row-output options varied.

The candidate is held off the build branches to conserve GitHub Actions minutes before the December 1 reset. Windows application verification and packaging are pending. The next build needs a version increment and the existing Windows release checks. Anubis testing remains user-side.
