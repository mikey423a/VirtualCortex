"""Verify the downloaded VirtualCortex-Windows-x64 Actions artifact."""

import argparse
import hashlib
from pathlib import Path, PureWindowsPath
import re
from zipfile import BadZipFile, ZipFile


def verify(directory: Path, version: str) -> list[str]:
    expected_setup = f"VirtualCortex-{version}-Windows-x64-Setup.exe"
    expected_vst = f"VirtualCortex-{version}-VST3-x64.zip"
    required = {"Virtual Cortex.exe", expected_setup, expected_vst}
    manifest = directory / "SHA256SUMS.txt"
    checksums = {}
    for line in manifest.read_text(encoding="utf-8-sig").splitlines():
        if not line.strip() or line.lstrip().startswith(("Algorithm", "---------")):
            continue
        entry = re.fullmatch(r"\s*SHA256\s+([0-9a-fA-F]{64})\s+(.+?)\s*", line)
        if entry is None:
            raise ValueError(f"Unrecognized checksum line: {line}")
        digest, windows_path = entry.groups()
        name = PureWindowsPath(windows_path).name
        if Path(name).suffix.lower() not in (".exe", ".zip") or name in checksums:
            raise ValueError(f"Invalid or duplicate manifest entry: {name}")
        checksums[name] = digest.lower()

    missing = required - checksums.keys()
    if missing:
        raise ValueError(f"Release files missing from manifest: {', '.join(sorted(missing))}")

    payloads = {p.name for p in directory.iterdir()
                if p.is_file() and p.suffix.lower() in (".exe", ".zip")}
    if payloads != checksums.keys():
        raise ValueError(f"Manifest and downloaded payloads differ: {sorted(payloads ^ checksums.keys())}")

    for name, expected in checksums.items():
        with (directory / name).open("rb") as stream:
            actual = hashlib.file_digest(stream, "sha256").hexdigest()
        if actual != expected:
            raise ValueError(f"SHA-256 mismatch: {name}")

    module = "Virtual Cortex.vst3/Contents/x86_64-win/Virtual Cortex.vst3"
    with ZipFile(directory / expected_vst) as bundle:
        member = bundle.getinfo(module)
        if member.file_size == 0 or bundle.namelist().count(module) != 1:
            raise ValueError(f"Empty or duplicate module: {module}")

    return sorted(checksums)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="Extracted VirtualCortex-Windows-x64 artifact")
    parser.add_argument("version", help="Expected Virtual Cortex version, such as 6.56.0")
    args = parser.parse_args()
    try:
        for name in verify(args.directory, args.version):
            print(f"Verified SHA-256: {name}")
    except (OSError, ValueError, KeyError, BadZipFile) as error:
        parser.exit(1, f"Artifact verification failed: {error}\n")


if __name__ == "__main__":
    main()
