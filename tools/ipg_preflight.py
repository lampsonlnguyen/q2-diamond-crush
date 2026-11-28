#!/usr/bin/env python3
"""Read-only preflight for original Bejeweled execution. No DRM operations."""
import argparse
import hashlib
import json
import math
from collections import Counter
from pathlib import Path, PurePosixPath
import plistlib
import struct
import sys
import zipfile

MAX_EXEC = 16 * 1024 * 1024
MAX_MANIFEST = 1024 * 1024

def safe_name(name):
    p = PurePosixPath(name)
    if p.is_absolute() or not p.parts or ".." in p.parts or "\\" in name:
        raise ValueError("unsafe bundle path")
    return p

def inspect(read, exists, source):
    manifest = plistlib.loads(read("Manifest.plist", MAX_MANIFEST))
    if str(manifest.get("GUID")) != "55555":
        raise ValueError("expected Bejeweled bundle 55555")
    platforms = [p for p in manifest["Platforms"] if p.get("PlatformID") == 1]
    if len(platforms) != 1:
        raise ValueError("expected exactly one platform 1 executable")
    platform = platforms[0]
    name = str(safe_name(platform["ExecutablePath"]))
    data = read(name, MAX_EXEC)
    n = len(data)
    sample = data[:65536]
    entropy = -sum((v/len(sample))*math.log2(v/len(sample)) for v in Counter(sample).values())
    header = n >= 40 and data[:4] == b"eapp"
    imports = struct.unpack_from("<I", data, 16)[0] if header else None
    # fliwheel maps the early iPod game images at 0x18000000.
    # This is a preliminary range check, not a full executable validation.
    sane = header and (imports == 0 or 0x18000000 <= imports <= 0x18000000+n-56)
    required = ["bejeweled_game1.ro", "bejeweled_game2.ro", "tweakdata.txt",
                "audio/swap.wav"]
    missing = [p for p in required if not exists(p)]
    ready = bool(sane and not missing and source == "directory")
    return dict(source=source, name=manifest.get("Name"), version=manifest.get("Version"),
                bundle_id="55555", build_id=platform.get("BuildID"),
                executable=name, executable_bytes=n, manifest_bytes=platform.get("Size"),
                executable_sha256=hashlib.sha256(data).hexdigest(),
                prefix_hex=data[:4].hex(), sample_entropy=round(entropy, 4),
                authorization_sidecar=exists(name+".sinf"), eapp_magic=header,
                import_pointer_plausible=bool(sane), missing_required_resources=missing,
                ready_for_host_probe=ready,
                status=("candidate for host execution; not validated" if ready else
                        "requires a readable eApp in a local bundle directory" if not sane or source!="directory"
                        else "required resources missing"))

def scan(path):
    if path.is_dir():
        root=path.resolve()
        def resolve(name):
            dest=(root/safe_name(name)).resolve()
            if root not in dest.parents:
                raise ValueError("path escapes bundle")
            return dest
        def read(name, cap):
            p=resolve(name)
            if p.stat().st_size>cap: raise ValueError("file too large")
            with p.open("rb") as f:
                d=f.read(cap+1)
            if len(d)>cap: raise ValueError("file too large")
            return d
        return inspect(read,lambda name:resolve(name).is_file(),"directory")
    with zipfile.ZipFile(path) as z:
        names=set(z.namelist())
        def read(name,cap):
            safe_name(name)
            info=z.getinfo(name)
            if info.file_size>cap: raise ValueError("member too large")
            with z.open(info) as f: d=f.read(cap+1)
            if len(d)>cap: raise ValueError("member too large")
            return d
        return inspect(read,lambda name:name in names,"ipg")

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("bundle",type=Path)
    ap.add_argument("--require-ready",action="store_true")
    args=ap.parse_args()
    try:
        result=scan(args.bundle)
    except (OSError, ValueError, KeyError, TypeError, zipfile.BadZipFile, plistlib.InvalidFileException) as exc:
        print("Preflight failed:",exc,file=sys.stderr)
        return 1
    print(json.dumps(result,indent=2))
    return 2 if args.require_ready and not result["ready_for_host_probe"] else 0

if __name__=="__main__":
    sys.exit(main())
