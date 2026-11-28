#!/usr/bin/env python3
"""Prepare user-owned original AAC music for bounded-buffer playback."""
import argparse
from pathlib import Path
import subprocess
import tempfile
import zipfile
p=argparse.ArgumentParser()
p.add_argument("ipg",type=Path)
p.add_argument("card",type=Path)
p.add_argument("--legacy",action="store_true",help="22.05 kHz unsigned mono for older builds")
a=p.parse_args()
out=a.card/"music";out.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(a.ipg) as z:
    for name in ("m1","m2","m3"):
        fmt,channels,rate,suffix=("u8","1","22050",".pcm") if a.legacy else ("s16le","2","44100",".s16")
        target=out/(name+suffix)
        with tempfile.TemporaryDirectory(dir=out) as tmp:
            src=Path(tmp)/"source.m4a";src.write_bytes(z.read(name+".m4a"))
            dst=Path(tmp)/"track.raw"
            subprocess.run(["ffmpeg","-nostdin","-v","error","-i",str(src),"-f",fmt,"-ac",channels,"-ar",rate,str(dst)],check=True)
            n=dst.stat().st_size
            limit=5*1024*1024 if a.legacy else 64*1024*1024
            if not 0<n<=limit or (not a.legacy and n%4):raise ValueError(f"{name}: invalid PCM length {n}")
            dst.replace(target);print(target,n)
