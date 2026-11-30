#!/usr/bin/env python3
"""Run the real host board renderer against tiny synthetic RO fixtures.
No copyrighted resources or screenshots are included in CI.
"""
import pathlib, struct, subprocess, tempfile, zipfile
def archive(entries):
    head=bytearray(78)
    head[60:68]=b'RESOpRES'
    struct.pack_into('>H',head,76,len(entries))
    pos=78+10*len(entries)
    data=bytearray()
    for kind,id_,raw in entries:
        head.extend(struct.pack('>4sHI',kind,id_,pos))
        data.extend(raw);pos+=len(raw)
    return head+data
def plane(w,h):
    data=bytearray(532+w*h)
    struct.pack_into('>H',data,0,20)
    struct.pack_into('>HH',data,10,w,h)
    struct.pack_into('>H',data,16,8)
    struct.pack_into('<HH',data,20,0x145b,0x4d6a)
    for y in range(h):
        for x in range(w):
            data[532+y*w+x]=(x//30+y//30)%2
    return data
def bank(first,count):
    data=bytearray(528+12*count)
    struct.pack_into('>H',data,0,16)
    struct.pack_into('>HH',data,10,count,0x1000)
    for i in range(count):
        struct.pack_into('>6H',data,528+12*i,first+i,1,1,256,2,2)
        data.extend(b'\x00\x01\xff\xff')
    return data
def main():
    exe=pathlib.Path('build/board-preview').resolve()
    with tempfile.TemporaryDirectory() as tmp:
        root=pathlib.Path(tmp)
        with zipfile.ZipFile(root/'Bejeweled 1.0.ipg','w',compression=zipfile.ZIP_DEFLATED) as z:
            z.writestr('bejeweled_game1.ro',archive([(b'aPLN',1,plane(320,240))]))
            z.writestr('bejeweled_game2.ro',archive([(b'aPLN',1,plane(240,240)),(b'aBST',1,bank(162,6)),(b'aBST',12,bank(169,10))]))
        # Actual menu renderer: no IPG or saved data required. Exercise all
        # pages, selection positions and active/empty main menu.
        menu=root/'menu.ppm'
        for page,count,active in ((0,7,0),(0,8,1),(1,5,1),(2,4,1),(3,6,1)):
            subprocess.run([str(exe),'--menu',str(menu),str(page),'0',str(active)],check=True,timeout=30)
            first=menu.read_bytes()
            subprocess.run([str(exe),'--menu',str(menu),str(page),str(count-1),str(active)],check=True,timeout=30)
            last=menu.read_bytes()
            assert first.startswith(b'P6\n375 320\n255\n') and len(first)==len(last) and first!=last
            assert subprocess.run([str(exe),'--menu',str(menu),str(page),str(count),str(active)],timeout=30).returncode!=0
        # The production resource notice renderer needs no IPG, gems or title.
        notice=root/'notice.ppm'
        screens=set()
        for i in range(3):
            subprocess.run([str(exe),'--notice',str(notice),str(i)],check=True,timeout=30)
            raw=notice.read_bytes()
            assert raw.startswith(b'P6\n375 320\n255\n') and len(raw)==len(b'P6\n375 320\n255\n')+375*320*3
            screens.add(raw)
        assert len(screens)==3
        assert subprocess.run([str(exe),'--notice',str(notice),'3'],timeout=30).returncode!=0
        out=root/'board.ppm'
        command=[str(exe),str(root),str(out),'42','0']
        # The compiled atlas works even when both external files are missing.
        subprocess.run(command,check=True,timeout=30)
        embedded=out.read_bytes()
        (root/'gems.dct').write_bytes(b'DCGEMS01'+b'\0'*12)
        (root/'gems-cc0.dct').write_bytes(b'broken')
        subprocess.run(command,check=True,timeout=30)
        assert out.read_bytes()==embedded
        (root/'gems-cc0.dct').unlink()
        # Synthetic fixtures only: seven distinct RGBA tiles.
        colors=[(230,20,20),(20,220,20),(20,20,230),(220,210,20),(180,20,200),(240,120,20),(230,230,230)]
        (root/'gems.dct').write_bytes(b'DCGEMS01'+b''.join(bytes((*rgb,0 if x<2 or y<2 or x>25 or y>25 else 128 if x==2 or y==2 else 255)) for rgb in colors for y in range(28) for x in range(28)))
        subprocess.run([str(exe),str(root),str(out),'42','0','--move'],check=True,timeout=30)
        frames=sorted(root.glob('board.ppm.*.ppm'))
        assert 30<=len(frames)<=4096, len(frames)
        header=b'P6\n375 320\n255\n'
        for frame in frames:
            raw=frame.read_bytes()
            assert raw.startswith(header) and len(raw)==len(header)+375*320*3
        assert frames[0].read_bytes()!=frames[-1].read_bytes()
        assert out.read_bytes()==frames[-1].read_bytes()
        # The separately named licensed alternative works without local gems.
        (root/"gems.dct").rename(root/"gems-cc0.dct")
        subprocess.run(command,check=True,timeout=30)
        fallback=out.read_bytes()
        # Local original-derived atlas wins if both exist.
        # Verify the exact atlas shipped in the clean-install package too.
        import shutil
        shutil.copyfile(pathlib.Path("card/gems-cc0.dct"),root/"gems-cc0.dct")
        subprocess.run(command,check=True,timeout=30)
        fallback=out.read_bytes()
        assert fallback==embedded, "Embedded art must exactly match the packaged CC0 atlas"
        (root/"gems.dct").write_bytes(b"DCGEMS01"+b"".join(bytes((255-r,255-g,255-b,255))*784 for r,g,b in colors))
        subprocess.run(command,check=True,timeout=30)
        assert out.read_bytes()!=fallback
        assert not (root/'diamond-save.dat').exists()
        print(f'Actual renderer smoke test: {len(frames)} frames, valid PPM and changed board, no save writes')
if __name__=='__main__': main()
