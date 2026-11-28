#!/usr/bin/env python3
"""Prepare local Diamond Crush assets from the user's original IPG.
Never distributes original game resources through the public package.
"""
import argparse
import hashlib
from pathlib import Path
import shutil
import tempfile
import zipfile

TITLE_SHA = "dcad34dd7614cfb08870682addf058fca28c345d7f17020544f9987986c505e8"
TITLE_BYTES = 286220
GEM_BYTES = 8 + 7*28*28*4

def valid_title(data):
    return (len(data)==TITLE_BYTES and data[:8]==b"DCTITLE1"
            and hashlib.sha256(data).hexdigest()==TITLE_SHA)

def valid_gems(data):
    if len(data)!=GEM_BYTES or data[:8]!=b"DCGEMS01":
        return False
    stride=28*28*4
    return all(any(data[8+i*stride+3:8+(i+1)*stride:4]) for i in range(7))

def write_atomic(path,data):
    path=Path(path)
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:
        tmp=Path(f.name)
        try:
            f.write(data)
            f.flush()
        except BaseException:
            tmp.unlink(missing_ok=True)
            raise
    try:
        tmp.replace(path)
    finally:
        tmp.unlink(missing_ok=True)

def prepare(ipg,card,title=None,replace_gems=False):
    from prepare_gems import generate
    ipg=Path(ipg);card=Path(card)
    # Do not replace an existing user's IPG or game state.
    with zipfile.ZipFile(ipg) as z:
        required={"bejeweled_game1.ro","bejeweled_game2.ro","Resources/en/bejeweled.jpg"}
        if not required.issubset(z.namelist()) or z.testzip() is not None:
            raise ValueError("IPG missing resources or corrupt")
    title_path=Path(title) if title is not None else card/"title.dct"
    if not title_path.is_file() or not valid_title(title_path.read_bytes()):
        raise ValueError("Use the exact approved title.dct (not a PNG or alternative title)")
    title_data=title_path.read_bytes()
    card.mkdir(parents=True,exist_ok=True)
    destination=card/"Bejeweled 1.0.ipg"
    if destination.exists() and ipg.resolve()!=destination.resolve():
        if hashlib.sha256(destination.read_bytes()).digest()!=hashlib.sha256(ipg.read_bytes()).digest():
            raise ValueError("Different IPG already installed; refusing to overwrite")
    gems=card/"gems.dct"
    # Prepare everything before replacing any asset. Existing valid atlases,
    # including user-supplied better original captures, are retained.
    with tempfile.TemporaryDirectory(dir=card) as temp:
        stage=Path(temp)
        need_gems=replace_gems or not gems.is_file() or not valid_gems(gems.read_bytes())
        if need_gems:
            generate(ipg,stage/"gems.dct")
            if not valid_gems((stage/"gems.dct").read_bytes()):
                raise ValueError("Gem generator produced invalid atlas")
        if not destination.exists():
            shutil.copyfile(ipg,stage/"original.ipg")
            (stage/"original.ipg").replace(destination)
        if need_gems:
            (stage/"gems.dct").replace(gems)
        write_atomic(card/"title.dct",title_data)
    print("Prepared:",card)
    print("Gem textures: original manual-derived (new)" if need_gems else "Gem textures: existing valid atlas retained")
    print("Saved games and audio preferences were not changed.")
    print("Original full-resolution atlas and exact menu artwork remain unresolved.")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("ipg",type=Path)
    p.add_argument("card",type=Path)
    p.add_argument("--title",type=Path,help="exact approved title.dct; otherwise use the installed file")
    p.add_argument("--replace-gems",action="store_true",help="replace even a valid existing atlas with manual-derived textures")
    a=p.parse_args()
    prepare(a.ipg,a.card,a.title,a.replace_gems)
