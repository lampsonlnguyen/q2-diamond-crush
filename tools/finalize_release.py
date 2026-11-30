#!/usr/bin/env python3
"""Finalize a tested CI artifact with the exact approved local title.
The output is a public-safe upgrade ZIP, not a private original-assets bundle.
Does not publish, retag or modify the tested executable.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile
from assemble_private import PREFIX, package_files
from prepare_assets import valid_title

def finalize(package, title, output, expected_sha=None):
    package, title, output = map(Path, (package, title, output))
    if output.exists():
        raise FileExistsError(output)
    if expected_sha is not None:
        actual = hashlib.sha256(package.read_bytes()).hexdigest()
        if actual != expected_sha.lower():
            raise ValueError("CI artifact SHA256 mismatch")
    files = package_files(package)
    data = title.read_bytes()
    if not valid_title(data):
        raise ValueError("Exact approved title.dct required")
    # The user selected original-derived gems. Keep their installed atlas;
    # no CC0 fallback or player-owned original resources in this upgrade.
    # Retain the licensed default atlas in public upgrade packages.
    files = dict(files)
    files["title.dct"] = data
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        staged = Path(tmp) / "release.zip"
        with zipfile.ZipFile(staged, "w", compression=zipfile.ZIP_DEFLATED) as z:
            for name, data in sorted(files.items()):
                info = zipfile.ZipInfo(PREFIX + name)
                info.create_system = 3
                info.external_attr = (0o100755 if name == "q2-diamond-crush" else 0o100644) << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                z.writestr(info, data)
        subprocess.run([sys.executable, str(Path(__file__).with_name("check_package.py")),
                        str(staged), "--require-title"], check=True)
        with zipfile.ZipFile(staged) as z:
            if any(z.read(PREFIX+n) != d for n,d in files.items()):
                raise ValueError("Package bytes changed")
        if output.exists():
            raise FileExistsError(output)
        staged.replace(output)
    print(output, "SHA256", hashlib.sha256(output.read_bytes()).hexdigest())

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("package", type=Path)
    p.add_argument("title", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--artifact-sha256", help="expected SHA256 of downloaded CI artifact")
    a = p.parse_args()
    finalize(a.package, a.title, a.output, a.artifact_sha256)
