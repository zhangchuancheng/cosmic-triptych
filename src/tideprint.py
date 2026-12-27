"""Expose the original 16-bit urban scene and set the custom poster lettering."""
import sys, os, subprocess, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image, ImageCms, ImageFilter
from titles import title
root=Path(__file__).resolve().parent.parent
work=root/'work'
icc=ImageCms.ImageCmsProfile(ImageCms.createProfile('sRGB')).tobytes()
def film(code,export=False):
    raw=np.memmap(work/(code+'.bin'),dtype=np.uint16,mode='r')
    w=round((raw.size/4.5)**.5)
    h=w*3//2
    raw=raw.reshape(h,w,3)
    print('Exposure at',w,h,flush=True)
    # Scatter from the brightest sources, not the average ambient red.
    blocks=80
    group=np.empty((h,w,3),np.uint8)
    out=np.empty_like(group)
    for row in range(0,h,blocks):
        x=raw[row:row+blocks].astype('f')/8
        group[row:row+blocks]=np.uint8(np.clip(x*.56,0,255))
    paper=Image.fromarray(group)
    del group
    lens=[]
    for span,weight in [(1.5,.53),(5.5,.47),(27,.39),(96,.42)]:
        n=1 if span<1 else 2 if span<5 else 4 if span<50 else 8
        r=paper.reduce(n) if n>1 else paper
        lens.append((np.asarray(r.filter(ImageFilter.GaussianBlur(span*w/4000/n))),weight,n))
    del paper

    print('Diffusion complete',flush=True)
    def strip(i):
        v=np.asarray(raw[i:i+80],dtype=np.float32)/8
        glow=np.zeros_like(v)
        for lay,wt,n in lens:
            # Interpolate over the full PSF at strip edges.
            first=max(0,i//n-2)
            last=min(len(lay),(i+80)//n+2)
            li=Image.fromarray(lay[first:last]).resize((w,(last-first)*n),Image.Resampling.BILINEAR)
            glow+=np.asarray(li)[i-first*n:i-first*n+80]*wt
        u=np.arange(i,i+80,dtype='f')[:,None,None]/h
        f=np.clip((u-.797)*6.1,0,1)
        v=(v+glow)*(1-.95*f*f*(3-2*f))
        v[:,:,0]*=1.26
        v[:,:,1]*=1.01
        v[:,:,2]*=1.06
        art=255*(1-np.power(1+v/482,-2.32))
        art*=.765+.235*np.clip(art/95.,0,1)
        art+=np.array([6,3.0,5.0],dtype='f')*(1-art/255)
        art+=np.random.default_rng(372+i).standard_normal((len(v),w,1),dtype=np.float32)*(1.65+.009*art[:,:,:1])
        out[i:i+80]=np.uint8(np.clip(art,0,255))
    with ThreadPoolExecutor(max_workers=5) as pool:
        list(pool.map(strip,range(0,h,80)))
    print('Color complete',flush=True)
    del lens,raw
    im=Image.fromarray(out)
    del out
    t=title(1,w)
    x=(w-t.width)//2
    y=round(.931*h-.5*t.height)
    im.paste('#ffeddb',(x,y,x+t.width,y+t.height),t)
    im.resize((1100,1650),Image.Resampling.LANCZOS).save(work/(code+'.jpg'),quality=97,subsampling=0)
    if not export:return
    assert im.size==(16000,24000)
    folder=work/'tide_atlas'
    folder.mkdir(exist_ok=True)
    def detail(x,y,half):
        return im.crop(tuple(round(i*w/4000) for i in (x-half,y-half,x+half,y+half)))
    def tiles(layer,prefix):
        def tile(ix):
            x=(ix%(layer.width//1000))*1000
            y=(ix//(layer.width//1000))*1000
            part=layer.crop((x,y,x+1000,y+1000))
            part.save(folder/(prefix+str(x//1000)+'_'+str(y//1000)+'.jpg'),quality=97,subsampling=0)
        with ThreadPoolExecutor(max_workers=5) as pool:
            list(pool.map(tile,range((layer.width//1000)*(layer.height//1000))))
    def archive():
        target='02 文明的指纹·双面城.png'
        im.save(work/'tide-output.png',icc_profile=icc,dpi=(300,300),compress_level=2)
        os.replace(work/'tide-output.png',root/target)
        print('Master PNG complete',flush=True)
    with ThreadPoolExecutor(max_workers=1) as io:
        job=io.submit(archive)
        low=im.resize((8000,12000),Image.Resampling.LANCZOS)
        low.resize((2000,3000),Image.Resampling.LANCZOS).save(folder/'cover.jpg',quality=97,subsampling=0)
        tiles(low,'m')
        del low
        tiles(im,'')
        print('Atlas complete',flush=True)
        # Detail views are windows into the same master at a constant scale.
        landmarks=[(2004,2545,215),(2947,1301,215),(974,3555,215),(640,4180,215),(3265,3387,215),(1313,1972,215)]
        side,gap=790,12
        spread=Image.new('RGB',(side*3+2*gap,side*2+gap),'#100407')
        for i,(x,y,r) in enumerate(landmarks):
            d=detail(x,y,r)
            d.save(work/('tide-view-%d.jpg'%i),quality=98,subsampling=0)
            spread.paste(d.resize((side,side),Image.Resampling.LANCZOS),((i%3)*(side+gap),(i//3)*(side+gap)))
        spread.save(work/'双面城局部.jpg',quality=97,subsampling=0)
        job.result()
if __name__=='__main__':
    begin=time.perf_counter()
    if len(sys.argv)==1:
        from cityflow import gen
        work.mkdir(exist_ok=True)
        field,_=gen()
        field.astype('f').tofile(work/'cityfield.f32')
        subprocess.run(['g++','-O3','-ffast-math','-std=c++17','-fopenmp','src/tide.cpp','-o','work/tide.exe'],cwd=root,check=True)
        subprocess.run([str(work/'tide.exe'),'16000','work/cityfield.f32','work/tide.bin','2'],cwd=root,check=True)
        film('tide',True)
        (work/'tide.bin').unlink()
    else:
        film(sys.argv[1],'--final' in sys.argv)
    print('Total seconds',round(time.perf_counter()-begin,2))

