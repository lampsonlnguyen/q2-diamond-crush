#!/usr/bin/env python3
"""Convert Bondoki's CC0 match-3 sheet into a separate optional Q2 atlas."""
import argparse
import hashlib
import io
import json
from pathlib import Path
from PIL import Image
from prepare_assets import valid_gems, write_atomic

SOURCE="https://opengameart.org/sites/default/files/gem_bomb_rainbow.png"
PAGE="https://opengameart.org/content/rotating-gems-for-match3"
# First normal-gem row in each three-row group, not bomb/rainbow rows.
ROWS=(("red",12),("green",3),("blue",0),("yellow",18),("purple",9),("orange",6),("white",15))
CELL=52
SIZE=(40*CELL,24*CELL)

def convert(source,card,preview):
    raw=Path(source).read_bytes()
    if len(raw)>8*1024*1024:raise ValueError("Unexpected source size")
    im=Image.open(io.BytesIO(raw))
    if im.format!="PNG" or im.size!=SIZE:raise ValueError(f"Unexpected sprite sheet: {im.size}")
    im=im.convert("RGBA")
    atlas=bytearray(b"DCGEMS01")
    sheet=Image.new("RGBA",(28*7,28))
    for i,(color,row) in enumerate(ROWS):
        tile=im.crop((0,row*CELL,CELL,(row+1)*CELL))
        alpha=tile.getchannel("A")
        lo,hi=alpha.getextrema()
        if lo!=0 or hi<200:raise ValueError("Missing transparency or opaque sprite: "+color)
        bounds=alpha.getbbox()
        if bounds is None:raise ValueError("Empty gem: "+color)
        tile=tile.crop(bounds)
        tile.thumbnail((26,26),Image.Resampling.LANCZOS)
        out=Image.new("RGBA",(28,28))
        out.paste(tile,((28-tile.width)//2,(28-tile.height)//2))
        atlas.extend(out.tobytes())
        sheet.paste(out,(i*28,0))
    if not valid_gems(atlas):raise ValueError("Invalid atlas")
    card=Path(card);card.mkdir(parents=True,exist_ok=True)
    write_atomic(card/"gems-cc0.dct",atlas)
    receipt={"author":"Bondoki","title":"Rotating Gems for Match3","license":"CC0-1.0",
             "license_url":"https://creativecommons.org/publicdomain/zero/1.0/","page":PAGE,
             "source":SOURCE,"source_sha256":hashlib.sha256(raw).hexdigest(),
             "atlas_sha256":hashlib.sha256(atlas).hexdigest(),"rows":dict(ROWS),
             "notes":"First normal gem frame; cropped and resized. Alternative art, not original PopCap assets."}
    write_atomic(card/"gems-cc0.json",(json.dumps(receipt,indent=2)+"\n").encode())
    Path(preview).parent.mkdir(parents=True,exist_ok=True)
    sheet.resize((784,112),Image.Resampling.NEAREST).save(preview)
    print(json.dumps(receipt,indent=2))

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("source");p.add_argument("card");p.add_argument("--preview",required=True)
    a=p.parse_args();convert(a.source,a.card,a.preview)
