import struct,sys,zlib
from pathlib import Path
def png(path,n,mono):
    pixels=bytearray()
    for y in range(n):
        pixels.append(0)
        for x in range(n):
            u=(x+.5)/n*2-1;v=(y+.5)/n*2-1
            inside=abs(u)+abs(v)<.76
            if mono:
                rgba=(255,255,255,255 if inside else 0)
            elif inside:
                k=1 if v<0 else .65
                rgba=(int(85*k),int(210*k),int(245*k),255)
            else:
                rgba=(18,29,48,255 if max(abs(u),abs(v))<.94 else 0)
            pixels.extend(rgba)
    def chunk(t,d):
        return struct.pack(">I",len(d))+t+d+struct.pack(">I",zlib.crc32(t+d)&0xffffffff)
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",n,n,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(pixels))+chunk(b"IEND",b""))
for name,n in (("icon.png",52),("icon-40.png",40),("pane.png",96)):
    png(Path(sys.argv[1])/name,n,name=="pane.png")
