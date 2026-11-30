# Parallel editor checks in Windows CI

The existing focused native parallel editor test now runs through CTest. It places a plate reverb on Row 3 from the cabinet tap, checks the enabled destination, and captures 2560 × 1440 and 822 × 600 PNGs in the existing UI artifact directory. The Windows build script already invokes all registered tests and uploads that directory's PNGs.

The focused command passed on Linux in 881ef37f6fe49b679c5f71b4bd3f22fc3c3948d3. This follow-up changes test registration only. Fresh CTest, Windows package checks and physical popup interaction remain pending. No build-trigger ref was updated.
