#!/usr/bin/env python3
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import sys
font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",15*4)
out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
rows=[];width=[]
for c in range(32,127):
    ch=chr(c);w=round(font.getlength(ch)/4);width.append(w)
    im=Image.new("L",(20*4,20*4));ImageDraw.Draw(im).text((0,14*4),ch,font=font,fill=255,anchor="ls")
    im=im.resize((20,20),Image.Resampling.LANCZOS)
    rows.append("{"+",".join(map(str,im.getdata()))+"}")
out.write_text("static const unsigned char fw[95]={"+",".join(map(str,width))+"};\nstatic const unsigned char fg[95][400]={"+",\n".join(rows)+"};\n")
