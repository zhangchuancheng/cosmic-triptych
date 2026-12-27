"""Bandwise exposure and print lettering for the full-size red city.
All coordinates for a band are relative to the global poster plane.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import time,sys
import numpy as np
from PIL import Image,ImageFilter
from fall_type import title
root=Path(__file__).resolve().parent.parent
work=root/'work'
raw=work/'fall.bin'
paint=work/'fall.rgb'
w,h=32000,48000
def waitraw(y):
    until=time.monotonic()+1200
    while raw.stat().st_size<y*w*6:
        if time.monotonic()>=until:raise TimeoutError('Missing row '+str(y))
        time.sleep(.9)
def read(y,n):
    with raw.open('rb') as f:
        f.seek(y*w*6)
        return np.fromfile(f,dtype=np.uint16,count=n*w*3).reshape(n,w,3)
def expose():
    # Scatter from the nearest bright lamps. Keep the flare radii fixed to
    # physical poster dimensions even when scaling up the master.
    small=np.empty((h//4,w//4,3),np.uint8)
    lut=np.uint8(np.minimum(255,np.arange(65536,dtype='f')*.07))
    def prep(row):
        a=lut[read(row,80)]
        small[row//4:row//4+20]=np.asarray(Image.fromarray(a).reduce(4))
    t=title(1,w)
    top=round(.931*h-t.height*.5)
    left=(w-t.width)//2
    matte=np.asarray(t).astype('f')[:,:,None]/255
    def strip(i):
        n=40
        v=read(i,n).astype('f')*(1/8.)
        glow=np.zeros_like(v)
        for lay,wt,k in lens:
            b=i-lo
            a=max(0,b//k-2)
            z=min(len(lay),(b+n+k-1)//k+2)
            layer=Image.fromarray(lay[a:z]).resize((w,(z-a)*k),Image.Resampling.BILINEAR)
            glow+=np.asarray(layer,dtype='f')[b-a*k:b-a*k+n]*wt
        u=np.arange(i,i+n,dtype='f')[:,None,None]/h
        f=np.clip((u-.797)*6.1,0,1)
        v=(v+glow)*(1-.95*f*f*(3-2*f))
        # Let the same red run from black wine to white heat. Preserve the
        # temperature of rare cool pin lights and suppress broad yellow haloes.
        r,g,b=v[:,:,0],v[:,:,1],v[:,:,2]
        hot=np.clip((r-270)*.00114,0,1)
        cool=np.clip((b-r*.93)/140,0,1)
        g*=.57+hot*.20+cool*.33
        b*=.65+hot*.11+cool*.19
        b+=r*.021
        r*=1.425
        art=255*(1-np.power(1+v/459,-2.39))
        art*=.735+.265*np.clip(art/88.,0,1)
        art+=np.array([4.2,1.8,4.2],dtype='f')*(1-art/255)
        # A small inner falloff excludes scattered light from the opaque core.
        if abs(i-20968)<670:
            x0=2012*8-624
            x=np.arange(-624,624,dtype='f')[None,:]
            y=np.arange(i-20968,i+n-20968,dtype='f')[:,None]
            d=np.sqrt(x*x+y*y)
            a=np.clip((d-345)/233,0,1)[:,:,None]
            art[:,x0:x0+1248]*=.048+.952*a*a*(3-2*a)
        grain=np.random.default_rng(6183+i).standard_normal((n,w,1),dtype=np.float32)
        art+=grain*(.91+.006*art[:,:,:1])
        a=max(i,top)
        b=min(i+n,top+t.height)
        if b>a:
            block=art[a-i:b-i,left:left+t.width]
            mask=matte[a-top:b-top]
            block[:]=block*(1-mask)+mask*np.array([255,230,214],dtype='f')
        return np.uint8(np.clip(art,0,255))
    ready=0
    with ThreadPoolExecutor(max_workers=5) as pool,paint.open('wb') as fp:
        for start in range(0,h,4000):
            end=start+4000
            lo=max(0,start-2720)
            hi=min(h,end+2720)
            waitraw(hi)
            list(pool.map(prep,range(ready,hi,80)))
            ready=hi
            source=Image.fromarray(small[lo//4:hi//4])
            lens=[]
            for span,wt,n in [(1.5,.51,4),(5.5,.44,8),(27,.35,8),(96,.37,16)]:
                smallband=source if n==4 else source.reduce(n//4)
                lens.append((np.asarray(smallband.filter(ImageFilter.GaussianBlur(span*8/n))),wt,n))
            del source,smallband
            for low in range(start,end,800):
                for piece in pool.map(strip,range(low,low+800,40)):
                    piece.tofile(fp)
            fp.flush()
            print('Exposed through',end,'of',h,'at',time.strftime('%H:%M:%S'),flush=True)
    assert paint.stat().st_size==w*h*3
if __name__=='__main__':
    expose()

