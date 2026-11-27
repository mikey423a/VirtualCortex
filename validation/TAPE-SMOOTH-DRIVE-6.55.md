# 6.55 Tape Echo Smooth Drive

Tape Echo has an optional per-slot Smooth Drive switch on its Sound page next to Tape Drive. Manual time joins the tempo controls on the Tempo page. The new control appends to the existing preset fields and defaults off. Changing the mode blends the recording paths over 5 ms. At zero drive, both modes use the same linear recording path.

Smooth Drive averages the existing saturation curve between consecutive samples in the tape recording and feedback path. The change can soften high frequencies as well as reduce foldback. It uses the existing delay buffers and leaves the dry signal on its original path.

## Portable verification

| Sample rate | Reduction at the third-harmonic fold frequency | Reduction at the fifth-harmonic fold frequency |
|---|---:|---:|
| 44.1 kHz | 5.16 dB | 36.10 dB |
| 48 kHz | 5.14 dB | 35.33 dB |
| 96 kHz | 5.14 dB | 35.33 dB |

The fixture used a sustained sine at 0.18 times the sample rate into 24 dB Tape Drive and measured folded components relative to each render's fundamental. For example, at 48 kHz this is an 8.64 kHz source with the checked components at 22.08 kHz and 4.8 kHz. The fixture isolates the recorder with feedback and wow/flutter off. These measurements cover those frequencies and settings. Guitar listening and general alias rejection remain unverified.

- A separate fixture covered live mode changes with active feedback, automation to near-zero drive, stereo isolation, tail decay and restart. An advanced-grid test checks the new switch writes the intended audio path.
- With Smooth Drive off, a 480,000-stereo-frame comparison against the previous candidate matched byte for byte through time, feedback, drive and sync changes at 44.1, 48 and 96 kHz. Both renders had SHA-256 2fd61c35fb032adb91d5a89fefc580247f594032ff9e695d508892b07f892b4c.
- All 34 portable C++ targets passed. The effects suite passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. The offline WAV tests, parameter binding contract and generated catalog check passed.

Native fixtures cover switch binding, the missing-property preset default, and screenshots at 2560 × 1440 and 822 × 600. Windows compilation, native screenshots, pluginval, installation and hardware listening are pending. The candidate stays off the build branches until the December 1 Actions reset. The latest verified Windows build is 6.54.
