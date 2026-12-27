"""Compile and render the procedural map to work/city.png.

Run python src/citypost.py with NumPy, Pillow and g++ (OpenMP). All content
is synthesized from the seeded field in cityflow.py, no source images.
"""
from pathlib import Path
import argparse
import subprocess
import numpy as np
from PIL import Image, ImageFilter
from cityflow import gen

root=Path(__file__).resolve().parent.parent
base=root/"work"
base.mkdir(exist_ok=True)

def film(w, final):
    h=w*3//2
    hdr=np.memmap(base/"city.bin",dtype=np.uint16,mode="r",shape=(h,w,3)).astype(np.float32)/8.
    display=Image.fromarray(np.uint8(np.clip(hdr,0,255)))
    # Low contrast shadows receive less glare than the clusters of traffic and lamps.
    glow=Image.fromarray(np.uint8(np.clip((hdr-96)*.31,0,255)))
    for src,rad,weight in [(display,1.38,.24),(display,11,.18),(display,68,.15),
                           (glow,2.67,.69),(glow,16,.77),(glow,103,.57)]:
        spread=src.filter(ImageFilter.GaussianBlur(rad*w/4000))
        hdr+=np.asarray(spread,dtype=np.float32)*weight
    y=np.linspace(0,1,h,dtype=np.float32)
    fade=np.clip((y-.79)*6,0,1)
    hdr*=(1-.91*(fade*fade*(3-2*fade)))[:,None,None]
    rng=np.random.default_rng(214)
    rgb=np.empty((h,w,3),dtype=np.uint8)
    for r in range(0,h,100):
        block=hdr[r:r+100]
        block+=np.array([8.4,4.2,6.5],np.float32)
        block=255*(1-np.exp(-block/219))
        grain=rng.normal(0,1,(len(block),w,1))
        block+=grain*(2.6+.024*block[:,:,:1])
        rgb[r:r+100]=np.uint8(np.clip(block,0,255))
    out=Image.fromarray(rgb)
    if final:
        out.save(base/'city.png',compress_level=3)
    out.resize((800,1200),Image.Resampling.LANCZOS).save(base/'city-prev.png')
    out.crop((w//2-500,int(h*.437)-500,w//2+500,int(h*.437)+500)).save(base/'city-detail.png')

if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument('--preview',action='store_true')
    ap.add_argument('--regrade',action='store_true')
    args=ap.parse_args()
    width=2400 if args.preview else 4000
    if not args.regrade:
        field,_=gen()
        field.astype(np.float32).tofile(base/"cityfield.f32")
        subprocess.run(["g++","-O3","-ffast-math","-fopenmp","-std=c++17","src/city.cpp",
                        "-o","work/city.exe"],cwd=root,check=True)
        subprocess.run([str(base/"city.exe"),str(width),"work/cityfield.f32","work/city.bin","2"],cwd=root,check=True)
    film(width,not args.preview)
