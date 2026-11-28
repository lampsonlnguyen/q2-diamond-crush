#!/usr/bin/env python3
"""Prepare the user-approved 956x697 mockup; install dependencies Pillow, numpy, opencv-python."""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import cv2
import numpy as np
p=argparse.ArgumentParser()
p.add_argument("image",type=Path)
p.add_argument("output",type=Path)
a=p.parse_args()
a.output.mkdir(parents=True,exist_ok=True)
im=Image.open(a.image).convert("RGB").resize((956,697),Image.Resampling.LANCZOS)
mask=Image.new("L",im.size)
ImageDraw.Draw(mask).polygon([(411,274),(520,272),(534,283),(539,392),(528,409),(413,412),(399,400),(399,288)],fill=255)
bg=cv2.inpaint(np.array(im),cv2.dilate(np.array(mask),np.ones((19,19),np.uint8)),7,cv2.INPAINT_TELEA)
base=Image.fromarray(bg).resize((375,320),Image.Resampling.LANCZOS)
rgba=im.convert("RGBA")
rgba.putalpha(mask.filter(ImageFilter.GaussianBlur(1.3)))
gem=rgba.crop((394,268,544,418)).resize((59,69),Image.Resampling.LANCZOS)
header=im.crop((0,0,956,215)).resize((258,58),Image.Resampling.LANCZOS)
def rgb565(image):
    x=np.asarray(image.convert("RGB"),dtype=np.uint16)
    return (((x[:,:,0]>>3)<<11)|((x[:,:,1]>>2)<<5)|(x[:,:,2]>>3)).astype("<u2").tobytes()
(a.output/"title.dct").write_bytes(b"DCTITLE1"+rgb565(base)+gem.tobytes()+rgb565(header))
