#!/usr/bin/env python3
"""Convert music from a personally supplied Bejeweled IPG using ffmpeg."""
import argparse
from pathlib import Path
import subprocess
import zipfile

p=argparse.ArgumentParser()
p.add_argument("ipg",type=Path)
p.add_argument("card",type=Path)
a=p.parse_args()
out=a.card/"music"
out.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(a.ipg) as z:
    for name in ("m1","m2","m3"):
        data=subprocess.run(["ffmpeg","-v","error","-i","pipe:0","-f","u8","-ac","1","-ar","22050","pipe:1"],input=z.read(name+".m4a"),capture_output=True,check=True).stdout
        if not 0<len(data)<=5*1024*1024:
            raise ValueError(f"{name}: invalid PCM length {len(data)}")
        (out/(name+".pcm")).write_bytes(data)
        print(name,len(data))
