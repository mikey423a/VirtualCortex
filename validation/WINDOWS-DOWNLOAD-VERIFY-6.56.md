# Verify a downloaded Windows build

Open the GitHub Actions run for the exact candidate commit and confirm compilation and CTest, pluginval level 5, standalone startup, and installer install/uninstall passed. Download and extract its VirtualCortex-Windows-x64 artifact. From the repository checkout, run:

```sh
python3 VirtualCortex/ci/verify-downloaded-windows.py /path/to/extracted/artifact 6.56.0
```

The checker verifies every EXE and ZIP against the build's SHA-256 manifest, requires the named version's installer and VST3 archive, and verifies the VST3 ZIP contains a nonempty module at the Windows x64 bundle path. The Actions run ties the build to the candidate commit. The hashes verify the downloaded bytes against that run's manifest.

Verified on Python 3 with a synthetic PowerShell-style manifest using a BOM, Windows paths and spaced names. The checker rejected the wrong release version, a corrupt installer, an extra unlisted archive, a missing VST3 bundle member and an empty module. A downloaded 6.56.0 artifact and its native Windows checks are still required.
