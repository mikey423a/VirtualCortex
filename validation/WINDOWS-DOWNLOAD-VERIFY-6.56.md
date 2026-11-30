# Verify a downloaded Windows build

Open the GitHub Actions run for the exact candidate commit and confirm compilation and CTest, pluginval level 5, standalone startup, and installer install/uninstall passed. Download and extract its VirtualCortex-Windows-x64 artifact. From the repository checkout, run:

```sh
python3 VirtualCortex/ci/verify-downloaded-windows.py /path/to/extracted/artifact 6.56.0
```

The checker verifies every EXE and ZIP against the build's SHA-256 manifest, requires the named version's installer and VST3 archive, and verifies the VST3 ZIP contains a nonempty module at the Windows x64 bundle path. The Actions run ties the build to the candidate commit. The hashes verify the downloaded bytes against that run's manifest.

Verified on Python 3 with a synthetic PowerShell-style manifest using a BOM, Windows paths and spaced names. The checker rejected the wrong release version, a corrupt installer, an extra unlisted archive, a missing VST3 bundle member and an empty module. A downloaded 6.56.0 artifact and its native Windows checks are still required.


## Verified against the delivered 6.54.0 archive

Verified on November 30, 2026 against [Windows Actions run 44722912165](https://github.com/mikey423a/VirtualCortex/actions/runs/44722912165), built from `d8bc560f1c735a6c0b808169bfbfae50270a7303`. The downloaded Actions ZIP for artifact `14622184123` matched GitHub's recorded digest `f6616675afde779914c340c496eb28a2f9182aaa3656070ca924ef996545bfc4`. The verifier passed all four payloads from the actual PowerShell manifest, including the standalone, installer, VST3 ZIP and experimental NAM ZIP. The VST3 bundle path also passed.

When Actions exposes a `sha256:` digest for the outer artifact, compare that digest with the downloaded ZIP before extraction. Then run the verifier on the extracted files. This compatibility check used 6.54.0. The same checks are pending for a native 6.56.0 build.
