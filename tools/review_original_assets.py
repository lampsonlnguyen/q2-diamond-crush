#!/usr/bin/env python3
"""Private original asset audit; never install, publish or guess event bindings."""
import argparse
import hashlib
import json
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path
from PIL import Image, ImageDraw
from inspect_original import inventory

def digest(data):
    return hashlib.sha256(data).hexdigest()

def sprite_image(path):
    # Pillow does not support PAM on all supported versions.
    header, raw = path.read_bytes().split(b"ENDHDR\n", 1)
    values = dict(line.split(b" ",1) for line in header.splitlines()[1:])
    w,h=int(values[b"WIDTH"]),int(values[b"HEIGHT"])
    if values[b"DEPTH"]!=b"4" or len(raw)!=w*h*4:
        raise ValueError("Invalid native sprite output")
    return Image.frombytes("RGBA",(w,h),raw)

def sheet(items, output, columns, tile):
    if not items:
        return
    tw,th=tile
    for start in range(0,len(items),columns*8):
        page=items[start:start+columns*8]
        canvas=Image.new("RGB",(tw*columns,th*((len(page)+columns-1)//columns)),(23,29,40))
        draw=ImageDraw.Draw(canvas)
        for index,(label,image) in enumerate(page):
            x,y=(index%columns)*tw,(index//columns)*th
            image=image.copy()
            image.thumbnail((tw-12,th-28),Image.Resampling.LANCZOS)
            canvas.paste(image,(x+(tw-image.width)//2,y+4+(th-28-image.height)//2),image if image.mode=="RGBA" else None)
            draw.text((x+6,y+th-20),label,fill="white")
        canvas.save(output.with_name(output.stem+f"-{start//(columns*8)+1:02d}.png"))

def review(ipg, output, build):
    output=Path(output)
    if output.exists():
        raise FileExistsError("Choose a new output directory")
    build=Path(build).resolve()
    with zipfile.ZipFile(ipg) as z, tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        stage=Path(tmp)/"review"
        stage.mkdir()
        report=inventory(z)
        report["ipg_sha256"]=digest(Path(ipg).read_bytes())
        plane_items=[];sprite_items=[]
        stats={"planes":0,"sprites":0,"unsupported":0}
        for bank in ("bejeweled_game1.ro","bejeweled_game2.ro"):
            source=Path(tmp)/bank
            source.write_bytes(z.read(bank))
            for item in report[bank]["resources"]:
                key=f"{source.stem}-{item['kind']}-{item['id']}"
                if item["kind"]=="aPLN":
                    dest=stage/(key+".ppm")
                    cmd=[str(build/"plane-preview"),str(source),str(item["id"]),str(dest)]
                    if subprocess.run(cmd,timeout=10).returncode:
                        item["preview_status"]="unsupported";stats["unsupported"]+=1
                        dest.unlink(missing_ok=True);continue
                    with Image.open(dest) as im:
                        image=im.convert("RGB")
                    png=dest.with_suffix(".png");image.save(png);dest.unlink()
                    item.update(preview_status="decoded",preview=png.name,rgba_sha256=digest(image.convert("RGBA").tobytes()))
                    plane_items.append((key,image));stats["planes"]+=1
                elif item["kind"]=="aBST":
                    for sprite in item["sprites"]:
                        dest=stage/(key+f"-sprite-{sprite['id']}.pam")
                        # Use the existing production palette convention, not an
                        # unverified alternate interpretation.
                        cmd=[str(build/"sprite-preview"),str(source),str(item["id"]),str(sprite["id"]),"be",str(dest)]
                        if subprocess.run(cmd,timeout=10).returncode:
                            sprite["preview_status"]="unsupported";stats["unsupported"]+=1
                            dest.unlink(missing_ok=True);continue
                        image=sprite_image(dest)
                        png=dest.with_suffix(".png");image.save(png);dest.unlink()
                        sprite.update(preview_status="decoded",preview=png.name,rgba_sha256=digest(image.tobytes()),visible_pixels=sum(a>0 for a in image.getchannel("A").getdata()))
                        sprite_items.append((f"Bank {item['id']} / ID {sprite['id']}",image));stats["sprites"]+=1
        # Compare the exact archive path against the runtime's declared cue table.
        source=(Path(__file__).resolve().parents[1]/"src/cues.c").read_text()
        match=re.search(r"names\[CUE_COUNT\]\s*=\s*\{([^}]+)\}",source,re.S)
        if not match: raise ValueError("Cannot locate runtime cue table")
        paths={"audio/"+name+".wav" for name in re.findall(r'"([a-z0-9_]+)"',match[1])}
        for sound in report["wav"]:
            sound["runtime_cue"]=sound["path"].lower() in paths
            sound["sha256"]=digest(z.read(sound["path"]))
            sound["duration_ms"]=round(1000*sound["frames"]/sound["rate"])
        report["missing_runtime_cues"]=sorted(paths-{s["path"].lower() for s in report["wav"]})
        report["music"]=[{"path":n,"bytes":z.getinfo(n).file_size,"sha256":digest(z.read(n))} for n in z.namelist() if n.lower().endswith(".m4a")]
        report["decoded"]=stats
        sheet(plane_items,stage/"planes.png",3,(330,270))
        sheet(sprite_items,stage/"sprites.png",3,(240,84))
        (stage/"inventory.json").write_text(json.dumps(report,indent=2)+"\n")
        stage.rename(output)
    return report

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("ipg",type=Path)
    p.add_argument("output",type=Path)
    a=p.parse_args()
    root=Path(__file__).resolve().parents[1]
    subprocess.run(["make","preview"],cwd=root,check=True)
    a.output.parent.mkdir(parents=True,exist_ok=True)
    report=review(a.ipg,a.output,root/"build")
    print("Private asset audit:",report["decoded"],"WAV",len(report["wav"]),"music",len(report["music"]))

if __name__=="__main__":
    main()
