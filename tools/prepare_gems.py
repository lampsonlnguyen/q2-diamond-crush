#!/usr/bin/env python3
"""Optional screenshot-derived gem textures from the player's original IPG.
Not the original sprite atlas. No new colors or drawn facets are introduced.
"""
import argparse, hashlib, io, zipfile
from pathlib import Path
from PIL import Image, ImageDraw
MANUAL_SHA256 = '6f3335bd4708af0613a429d1af9d5add897941714ec7375ad74d703c4b06da53'
# Original English manual, first gameplay screenshot, source pixel centers.
# Order: red, green, blue, yellow, purple, orange, white.
SAMPLES = [(369,283,'square'),(369,269,'round'),(369,254,'blue'),(355,298,'diamond'),(369,298,'triangle'),(355,269,'hex'),(398,269,'round')]
SHAPES = {
    'square':[(2,2),(11,2),(11,11),(2,11)],
    'round':[(5,1),(9,1),(12,4),(12,9),(9,12),(4,12),(1,9),(1,4)],
    'blue':[(4,1),(9,1),(12,4),(7,12),(6,12),(1,4)],
    'diamond':[(6,1),(12,7),(6,12),(1,7)],
    'triangle':[(7,1),(12,12),(1,12)],
    'hex':[(6,1),(12,4),(12,9),(6,12),(1,9),(1,4)],
}
def generate(ipg, output, preview=None):
    with zipfile.ZipFile(ipg) as z:
        raw=z.read('Resources/en/bejeweled.jpg')
    if hashlib.sha256(raw).hexdigest()!=MANUAL_SHA256:
        raise ValueError('Unrecognized English manual; crop coordinates are version-specific')
    im=Image.open(io.BytesIO(raw)).convert('RGB')
    if im.size!=(760,2200): raise ValueError('Unexpected manual dimensions')
    atlas=bytearray(b'DCGEMS01')
    sheet=Image.new('RGB',(28*7,28),(15,22,45))
    for i,(x,y,shape) in enumerate(SAMPLES):
        tile=im.crop((x-7,y-7,x+7,y+7)).resize((28,28),Image.Resampling.BICUBIC).convert('RGBA')
        mask=Image.new('L',(112,112)); d=ImageDraw.Draw(mask)
        d.polygon([(u*8+4,v*8+4) for u,v in SHAPES[shape]],fill=255)
        mask=mask.resize((28,28),Image.Resampling.LANCZOS)
        tile.putalpha(mask);atlas.extend(tile.tobytes());sheet.paste(tile,(i*28,0),tile)
    Path(output).write_bytes(atlas)
    if preview: sheet.resize((784,112),Image.Resampling.NEAREST).save(preview)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('ipg');p.add_argument('output');p.add_argument('--preview');a=p.parse_args();generate(a.ipg,a.output,a.preview)
