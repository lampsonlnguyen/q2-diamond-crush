#!/usr/bin/env python3
"""Inspect local Fliwheel RGBA textures and import explicitly mapped original gems."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from PIL import Image, ImageDraw
from prepare_assets import valid_gems,write_atomic

COLORS=("red","green","blue","yellow","purple","orange","white")
MAX_BYTES=16+4096*4096*4

def read_texture(path):
    if path.stat().st_size>MAX_BYTES:
        raise ValueError("Texture too large")
    data=path.read_bytes()
    if len(data)<16 or data[:8]!=b"DCTEX001":
        raise ValueError("Invalid texture header: "+path.name)
    w,h=struct.unpack_from("<II",data,8)
    if not 0<w<=4096 or not 0<h<=4096 or len(data)!=16+w*h*4:
        raise ValueError("Invalid texture dimensions: "+path.name)
    return Image.frombytes("RGBA",(w,h),data[16:]),hashlib.sha256(data).hexdigest()

def texture_path(root,name):
    if not isinstance(name,str) or Path(name).name!=name or not name.endswith(".dctex"):
        raise ValueError("Expected local capture filename")
    path=(root/name).resolve()
    if path.parent!=root.resolve():raise ValueError("Texture outside capture folder")
    return path

def inventory(root,output):
    root=Path(root);output=Path(output);output.mkdir(parents=True,exist_ok=True)
    entries=[]
    paths=sorted(root.glob("tex-*.dctex"))
    if not paths or len(paths)>2048:raise ValueError("No textures or capture limit exceeded")
    for start in range(0,len(paths),48):
        chunk=paths[start:start+48]
        sheet=Image.new("RGB",(6*176,((len(chunk)+5)//6)*152),(45,45,45))
        draw=ImageDraw.Draw(sheet)
        for i,path in enumerate(chunk):
            im,sha=read_texture(path)
            entries.append(dict(file=path.name,width=im.width,height=im.height,sha256=sha))
            thumb=im.copy();thumb.thumbnail((164,120))
            x,y=(i%6)*176,(i//6)*152
            for yy in range(y,y+120,12):
                for xx in range(x,x+164,12):
                    draw.rectangle((xx,yy,min(xx+11,x+163),yy+11),fill=(120,120,120) if ((xx-x)//12+(yy-y)//12)%2 else (185,185,185))
            sheet.paste(thumb,(x+(164-thumb.width)//2,y+(120-thumb.height)//2),thumb)
            draw.text((x+2,y+122),path.name[:17],fill="white")
            draw.text((x+2,y+135),f"{im.width}x{im.height}",fill="white")
        sheet.save(output/f"textures-{start//48:03}.png")
    (output/"textures.json").write_text(json.dumps(entries,indent=2)+"\n")
    print(f"{len(entries)} decoded textures; inspect contact sheets and source dimensions")

def import_gems(root,mapping,output,replace=False):
    root=Path(root);output=Path(output)
    if output.exists() and not replace:raise ValueError("Atlas already exists; use --replace only after review")
    spec=json.loads(Path(mapping).read_text())
    if set(spec)!=set(COLORS):raise ValueError("Map exactly the seven original gem colors")
    atlas=bytearray(b"DCGEMS01");receipt={}
    for color in COLORS:
        row=spec[color]
        im,sha=read_texture(texture_path(root,row["file"]))
        if row["sha256"]!=sha:raise ValueError(color+": capture hash mismatch")
        crop=row["crop"]
        if not isinstance(crop,list) or len(crop)!=4 or any(type(x)!=int for x in crop):raise ValueError("Invalid crop")
        x,y,w,h=crop
        if x<0 or y<0 or w<=0 or h<=0 or x+w>im.width or y+h>im.height:raise ValueError(color+": crop outside source texture")
        flip=row.get("flip_y",False)
        if type(flip)!=bool:raise ValueError("flip_y must be boolean")
        tile=im.crop((x,y,x+w,y+h))
        if flip:tile=tile.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        if tile.getchannel("A").getextrema()[0]==255 or tile.getchannel("A").getextrema()[1]==0:
            raise ValueError(color+": choose a visible original transparent sprite region")
        tile=tile.resize((28,28),Image.Resampling.LANCZOS) if tile.size!=(28,28) else tile
        atlas.extend(tile.tobytes())
        receipt[color]={"file":row["file"],"sha256":sha,"crop":crop,"flip_y":flip,"resampled":(w,h)!=(28,28)}
    if not valid_gems(atlas):raise ValueError("Invalid resulting atlas")
    output.parent.mkdir(parents=True,exist_ok=True)
    write_atomic(output,atlas)
    write_atomic(output.with_suffix(output.suffix+".provenance.json"),(json.dumps(receipt,indent=2)+"\n").encode())
    print("Imported explicitly mapped runtime textures; visual parity still requires inspection.")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest="action",required=True)
    i=sub.add_parser("inventory");i.add_argument("capture",type=Path);i.add_argument("output",type=Path)
    g=sub.add_parser("gems");g.add_argument("capture",type=Path);g.add_argument("mapping",type=Path);g.add_argument("output",type=Path);g.add_argument("--replace",action="store_true")
    a=p.parse_args()
    if a.action=="inventory":inventory(a.capture,a.output)
    else:import_gems(a.capture,a.mapping,a.output,a.replace)
