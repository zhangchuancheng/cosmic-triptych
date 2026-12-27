"""Print a continuous PNG stream and the local zoom pyramid by bounded strips."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os,sys,time,struct,zlib
from PIL import Image, ImageCms
import numpy as np
root=Path(__file__).resolve().parent.parent
work=root/'work'
src=work/'fall.rgb'
dest=root/'02 文明的指纹·不可抵达.png'
tiles=work/'fall_atlas'
W,H=32000,48000
def waitdata(y):
    limit=time.monotonic()+1200
    while not src.exists() or src.stat().st_size<y*W*3:
        if time.monotonic()>limit:raise TimeoutError('Unexposed at row '+str(y))
        time.sleep(.67)
def rgb(y,n):
    with src.open('rb') as f:
        f.seek(y*W*3)
        return np.fromfile(f,dtype=np.uint8,count=n*W*3).reshape(n,W,3)
def integer(v):
    return struct.pack('>I',v)
def archive():
    # Deflate groups are independently encoded with byte-aligned sync
    # boundaries. Only the last group emits BFINAL. The zlib wrapper and
    # Adler-32 cover every filtered scanline of the full-size master.
    tmp=work/'fall-master.part'
    def pack(start):
        n=100
        pixels=rgb(start,n)
        filtered=np.empty((n,W*3+1),dtype=np.uint8)
        filtered[:,0]=0
        filtered[:,1:]=pixels.reshape(n,-1)
        c=zlib.compressobj(2,zlib.DEFLATED,-15)
        b=c.compress(filtered)+c.flush(zlib.Z_FINISH if start+n==H else zlib.Z_SYNC_FLUSH)
        return b,filtered
    with tmp.open('wb') as f,ThreadPoolExecutor(max_workers=4) as pool:
        def emit(name,data):
            f.write(integer(len(data)));f.write(name);f.write(data)
            f.write(integer(zlib.crc32(data,zlib.crc32(name))))
        f.write(b'\x89PNG\r\n\x1a\n')
        emit(b'IHDR',struct.pack('>2I5B',W,H,8,2,0,0,0))
        icc=ImageCms.ImageCmsProfile(ImageCms.createProfile('sRGB')).tobytes()
        emit(b'iCCP',b'sRGB\x00\x00'+zlib.compress(icc))
        emit(b'pHYs',struct.pack('>2IB',11811,11811,1))
        adler=1
        emit(b'IDAT',b'\x78\x01')
        for first in range(0,H,800):
            waitdata(first+800)
            for data,raw in pool.map(pack,range(first,first+800,100)):
                adler=zlib.adler32(raw,adler)
                emit(b'IDAT',data)
            if (first+800)%4000==0:print('PNG',first+800,time.strftime('%H:%M:%S'),flush=True)
        emit(b'IDAT',integer(adler))
        emit(b'IEND',b'')
    print('PNG complete',tmp.stat().st_size,flush=True)
    os.replace(tmp,dest)
def image_at(x,y,r):
    x,y,r=round(x*8),round(y*8),round(r*8)
    waitdata(y+r)
    # Read just the necessary stripe for each inset.
    return Image.fromarray(rgb(y-r,r*2)[:,x-r:x+r].copy())
def atlas():
    tiles.mkdir(exist_ok=True)
    cover=Image.new('RGB',(2000,3000))
    def save(job):
        im,x,y,prefix=job
        im.crop((x,0,x+1000,1000)).save(tiles/(prefix+str(x//1000)+'_'+str(y)+'.jpg'),quality=97,subsampling=0)
    with ThreadPoolExecutor(max_workers=5) as pool:
        def tile_strip(layer,y,prefix):
            list(pool.map(save,[(layer,x,y,prefix) for x in range(0,layer.width,1000)]))
        for y in range(0,H,4000):
            a=max(0,y-96);b=min(H,y+4096);waitdata(b)
            region=rgb(a,b-a)
            for off in range(0,4000,1000):
                tile_strip(Image.fromarray(region[y-a+off:y-a+off+1000]),(y+off)//1000,'u')
            # Carry neighbouring pixels along every horizontal filter edge.
            mid=Image.fromarray(region).resize((16000,(b-a)//2),Image.Resampling.LANCZOS)
            del region
            for off in (0,1000):
                v=(y-a)//2+off
                tile_strip(mid.crop((0,v,16000,v+1000)),y//2000+off//1000,'')
            low=mid.resize((8000,(b-a)//4),Image.Resampling.LANCZOS)
            del mid
            v=(y-a)//4
            tile_strip(low.crop((0,v,8000,v+1000)),y//4000,'m')
            overview=low.resize((2000,(b-a)//16),Image.Resampling.LANCZOS)
            crop=(y-a)//16
            cover.paste(overview.crop((0,crop,2000,crop+250)),(0,y//16))
            print('Atlas',y+4000,time.strftime('%H:%M:%S'),flush=True)
    cover.save(tiles/'cover.jpg',quality=97,subsampling=0)
    cover.resize((1100,1650),Image.Resampling.LANCZOS).save(work/'fall.jpg',quality=97,subsampling=0)
def detail():
    # Local views are crops of the original, before any JPEG encoding.
    picks=[(2012,2621,239),(2743,1245,131),(974,3555,158),(640,4180,146),(1737,3006,45),(1313,1972,143)]
    size,gap=790,12
    proof=Image.new('RGB',(size*3+gap*2,size*2+gap),'#0c0303')
    for i,point in enumerate(picks):
        d=image_at(*point)
        d.save(work/('fall-view-%d.jpg'%i),quality=98,subsampling=0)
        proof.paste(d.resize((size,size),Image.Resampling.LANCZOS),((i%3)*(size+gap),(i//3)*(size+gap)))
        print('Proof',i,point,d.size,flush=True)
    proof.save(work/'不可抵达局部.jpg',quality=97,subsampling=0)
if __name__=='__main__':
    with ThreadPoolExecutor(max_workers=3) as pool:
        jobs=[pool.submit(f) for f in (archive,atlas,detail) if len(sys.argv)==1 or f.__name__ in sys.argv]
        for j in jobs:j.result()
    print('Export complete')

