import struct,sys,zipfile,zlib,json,hashlib
from pathlib import Path
from prepare_assets import valid_title,valid_gems
with zipfile.ZipFile(sys.argv[1]) as z:
    assert z.testzip() is None
    prefix=".diamond-crush/"
    for name in ("q2app","q2-diamond-crush","README.txt","LICENSE","LICENSE-ChallengerDeep.txt"):
        assert z.read(prefix+name)
    assert len(z.namelist())==len(set(z.namelist())), "duplicate package entries"
    for name in z.namelist():
        assert name.startswith(prefix) and ".." not in name.split("/") and "\\" not in name, name
    tables={p.stem for p in (Path(__file__).parent.parent/"lang").glob("*.tsv")}
    packed={n[len(prefix+"lang/"):-4] for n in z.namelist() if n.startswith(prefix+"lang/")}
    assert len(tables)==33 and packed==tables|{"ascii"}, "languages missing"
    manifest=dict(line.split("=",1) for line in z.read(prefix+"q2app").decode().splitlines() if "=" in line)
    assert manifest.get("name")=="Diamond Crush" and manifest.get("game")=="1" and manifest.get("audio")=="2", "audio2 manifest required"
    assert manifest.get("root")!="1"
    assert manifest.get("needs")=="devices", "Q2 Pod 1.9.6 Devices dependency required"
    assert not any(n.rsplit("/",1)[-1].startswith(("diamond-save.dat","audio-source.cfg")) or n.endswith(("menu.dct","gems.dct")) for n in z.namelist()), "do not overwrite player state or install obsolete menu art"
    elf=z.read(prefix+"q2-diamond-crush")
    assert elf[:6]==b"\x7fELF\x01\x01" and struct.unpack_from("<H",elf,18)[0]==8
    for name,size in (("icon.png",52),("icon-40.png",40),("pane.png",96)):
        data=z.read(prefix+name)
        assert data[:8]==b"\x89PNG\r\n\x1a\n"
        assert struct.unpack_from(">IIBB",data,16)==(size,size,8,6)
        i=8;chunks=[]
        while i<len(data):
            n=struct.unpack_from(">I",data,i)[0]
            kind=data[i+4:i+8];payload=data[i+8:i+8+n]
            assert zlib.crc32(kind+payload)&0xffffffff==struct.unpack_from(">I",data,i+8+n)[0]
            if kind==b"IDAT":chunks.append(payload)
            i+=12+n
        if name=="pane.png":
            raw=zlib.decompress(b"".join(chunks))
            assert len(raw)==size*(1+size*4)
            alpha=[]
            for y in range(size):
                row=raw[y*(1+size*4):(y+1)*(1+size*4)]
                assert row[0]==0
                for x in range(size):
                    r,g,b,a=row[1+x*4:5+x*4]
                    assert not a or (r,g,b)==(255,255,255)
                    alpha.append(a)
            assert min(alpha)==0 and max(alpha)==255
    if prefix+"title.dct" in z.namelist():
        data=z.read(prefix+"title.dct")
        assert valid_title(data), "Title does not match the exact approved artwork"
        print("Animated title asset included and format validated")
    else:
        assert "--require-title" not in sys.argv[2:], "Tagged release requires approved card/title.dct"
        print("WARNING: title.dct absent; install the separate approved title asset")
    assert prefix+"gems-cc0.dct" in z.namelist(), "Every package must include the default gem atlas"
    if prefix+"gems-cc0.dct" in z.namelist():
        atlas=z.read(prefix+"gems-cc0.dct")
        meta=json.loads(z.read(prefix+"gems-cc0.json"))
        assert valid_gems(atlas) and meta["license"]=="CC0-1.0" and meta["author"]=="Bondoki"
        assert meta["atlas_sha256"]==hashlib.sha256(atlas).hexdigest()=="463e240b503429c55e38422a730ac7c1bde21f3e59786fcff48139e24efb9fdd", "Bundled atlas must match verified CC0 artwork"
    assert not any(n.lower().endswith((".ipg",".pcm",".m4a",".wav",".s16")) for n in z.namelist())
print("Package and Q2 Pod 1.9.6 icons validated")
