#!/usr/bin/env python3
"""Assemble a PRIVATE Q2 test install from a verified CI package and local assets.
Never upload the output as a public release: it contains your own original IPG.
"""
import argparse
import io
from pathlib import Path
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import zipfile
from prepare_assets import prepare, valid_gems, valid_title

PREFIX = ".diamond-crush/"
REQUIRED = {"q2app", "q2-diamond-crush", "README.txt", "LICENSE",
            "LICENSE-ChallengerDeep.txt", "icon.png", "icon-40.png", "pane.png"}
OPTIONAL = {"title.dct", "gems-cc0.dct", "gems-cc0.json"}
MAX_PACKAGE = 4 * 1024 * 1024

def package_files(package):
    # Accept the inner build ZIP or the outer GitHub Actions artifact ZIP.
    with zipfile.ZipFile(package) as outer:
        if outer.namelist() == ["q2-diamond-crush.zip"]:
            info = outer.getinfo("q2-diamond-crush.zip")
            if info.file_size > MAX_PACKAGE:
                raise ValueError("Unexpectedly large build package")
            data = outer.read(info)
        else:
            if Path(package).stat().st_size > MAX_PACKAGE:
                raise ValueError("Unexpectedly large build package")
            data = Path(package).read_bytes()
    files = {}
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        seen = set()
        for info in z.infolist():
            if info.filename in seen:
                raise ValueError("Duplicate package entry")
            seen.add(info.filename)
            if info.filename == PREFIX and info.is_dir():
                continue
            name = info.filename.removeprefix(PREFIX)
            if not info.filename.startswith(PREFIX) or name not in REQUIRED | OPTIONAL:
                raise ValueError("Unexpected package member: " + info.filename)
            if info.is_dir() or stat.S_ISLNK(info.external_attr >> 16) or info.file_size > MAX_PACKAGE:
                raise ValueError("Invalid package member: " + name)
            files[name] = z.read(info)
    if not REQUIRED.issubset(files) or not all(files[n] for n in REQUIRED):
        raise ValueError("Incomplete build package")
    elf = files["q2-diamond-crush"]
    if len(elf) < 52 or elf[:6] != b"\x7fELF\x01\x01" or struct.unpack_from("<H", elf, 18)[0] != 8:
        raise ValueError("Expected a little-endian MIPS ELF")
    manifest = dict(line.split("=", 1) for line in files["q2app"].decode().splitlines() if "=" in line)
    if manifest.get("name") != "Diamond Crush" or manifest.get("game") != "1" or manifest.get("audio") != "2" or manifest.get("root") == "1":
        raise ValueError("Incorrect Q2 card manifest")
    if "title.dct" in files and not valid_title(files["title.dct"]):
        raise ValueError("Package contains an unapproved title")
    return files

def assemble(package, ipg, output, title=None, gems=None, music=False):
    output = Path(output)
    if output.exists():
        raise FileExistsError("Refusing to overwrite " + str(output))
    files = package_files(package)
    if music and not shutil.which("ffmpeg"):
        raise ValueError("Install ffmpeg or omit --music")
    if gems is not None and not valid_gems(Path(gems).read_bytes()):
        raise ValueError("Invalid local gems.dct")
    output.parent.mkdir(parents=True, exist_ok=True)
    # Stage away from the SD card; never write into an existing game folder.
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        root = Path(tmp)
        card = root / ".diamond-crush"
        card.mkdir()
        for name, data in files.items():
            # Original-derived gems are the requested default; do not ship
            # the optional alternate in this private bundle.
            if name.startswith("gems-cc0"):
                continue
            (card / name).write_bytes(data)
        if gems is not None:
            shutil.copyfile(gems, card / "gems.dct")
        prepare(ipg, card, title)
        (card / "q2-diamond-crush").chmod(0o755)
        if music:
            subprocess.run([sys.executable, str(Path(__file__).with_name("prepare_music.py")),
                            str(card / "Bejeweled 1.0.ipg"), str(card)], check=True)
        staged = root / "install.zip"
        with zipfile.ZipFile(staged, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=3) as z:
            for p in sorted(card.rglob("*")):
                if p.is_file():
                    z.write(p, p.relative_to(root).as_posix())
        with zipfile.ZipFile(staged) as z:
            if z.testzip() is not None:
                raise ValueError("Private ZIP failed CRC verification")
            if not valid_title(z.read(PREFIX+"title.dct")) or not valid_gems(z.read(PREFIX+"gems.dct")):
                raise ValueError("Private ZIP missing approved visual assets")
        if output.exists():
            raise FileExistsError("Refusing to overwrite " + str(output))
        staged.replace(output)
    print("Private install:", output, "- merge with your SD card; do not publish.")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("package", type=Path, help="CI artifact or inner build ZIP")
    p.add_argument("ipg", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--title", type=Path, help="exact approved title.dct, required unless in build")
    p.add_argument("--gems", type=Path, help="existing original-derived atlas; otherwise derive locally from manual")
    p.add_argument("--music", action="store_true", help="include original tracks converted to 44.1kHz stereo PCM")
    a = p.parse_args()
    assemble(a.package, a.ipg, a.output, a.title, a.gems, a.music)
