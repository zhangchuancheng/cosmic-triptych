"""Film response, focal planes and print typography for our original procedural scenes."""
import math,sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter,ImageCms,ImageDraw
from titles import title,specs
import echo
work=echo.work
out=work.parent
width=4000
height=6000
dpi=(300,300)
profile=ImageCms.ImageCmsProfile(ImageCms.createProfile('sRGB')).tobytes()
def voice():
    # The two opaque lifeforms occupy the two pressure nodes.
    scene=Image.open(work/'echo4000.png').convert('RGB')
    raw=np.asarray(scene,dtype=np.float32)
    lobes=scene.resize((1000,1500),Image.Resampling.BOX)
    for spread,f in [(.0016,.2),(.009,.42),(.029,.32)]:
        layer=lobes.filter(ImageFilter.GaussianBlur(1000*spread)).resize(scene.size,Image.Resampling.BILINEAR)
        raw+=np.maximum(np.asarray(layer,dtype=np.float32)-14,0)*f
    rng=np.random.default_rng(1101)
    for i in range(0,height,200):
        y=(np.arange(i,i+200)[:,None]+.5)/height
        x=(np.arange(width)[None,:]+.5)/width
        # Fade into the paper's dark field under the lettering.
        fade=1-.91*echo.smooth((y-.776)/.19)
        edge=1-.27*((x-.50)**2*2.3+(y-.475)**2*1.9)**1.65
        a=raw[i:i+200]
        a*=1.06*(fade*edge)[:,:,None]
        a[:]=np.where(a>178.,178.+77.*(1-np.exp(-np.maximum(a-178.,0)/86.)),a)
        a+=rng.standard_normal((200,width,1),dtype=np.float32)*1.27+[1.8,1.4,2.8]
    scene=Image.fromarray(raw.clip(0,255).astype('uint8'))
    del raw
    for sign,fname,pixelWidth in [(-1,'astro',207),(1,'rock',262)]:
        a=Image.open(work/(fname+'.png')).convert('RGBA')
        if sign==1:
            a=a.rotate(16,resample=Image.Resampling.BICUBIC,expand=True)
        a=a.crop(a.getbbox())
        a=a.resize((pixelWidth,round(a.height*pixelWidth/a.width)),Image.Resampling.LANCZOS)
        # Cool light on the astronaut, warm specular reflections on the mineral.
        q=np.asarray(a,dtype=np.float32).copy()
        if sign==1:q[:,:,:3]=np.minimum(q[:,:,:3]**.92*2.47,255)
        else:q[:,:,:3]*=[1.03,1.06,1.08]
        a=Image.fromarray(q.clip(0,255).astype('uint8'))
        u,v=echo.project(echo.src,0.,sign)
        ix,iy=round(width*(.5+u)),round(width*(.75-v))
        if sign==1:ix-=11
        # Faint coloured airlight around each focal point.
        local=520
        x0,y0=ix-local//2,iy-local//2
        b=np.asarray(scene.crop((x0,y0,x0+local,y0+local)),dtype=np.float32).copy()
        grid=np.linspace(-1,1,local)
        halo=np.exp(-4.*(grid[None,:]**2+grid[:,None]**2))[:,:,None]
        b+=halo*([33.,17.,6.] if sign>0 else [2.,14.,25.])
        scene.paste(Image.fromarray(b.clip(0,255).astype('uint8')),(x0,y0))
        scene.paste(a,(ix-a.width//2,iy-a.height//2),a)
    return scene
def save(idx):
    base=voice() if idx==0 else Image.open(work/('city.png' if idx==1 else 'whale.png')).convert('RGB')
    assert base.size==(width,height)
    t=title(idx,width)
    x=round((width-t.width)*.5)
    y=round(height*(.926 if idx==0 else .931)-.5*t.height)
    ink=('#fcf6e8','#ffeddb','#f8ecd6')[idx]
    base.paste(ink,(x,y,x+t.width,y+t.height),t)
    path=out/('%02d %s.png'%(idx+1,specs[idx][0]))
    base.save(path,icc_profile=profile,dpi=dpi,compress_level=3)
    preview=base.resize((800,1200),Image.Resampling.LANCZOS)
    preview.save(work/('p%d.jpg'%idx),quality=96,subsampling=0)
    if idx==0:
        base.crop((1200,2090,2800,3340)).resize((1120,875),Image.Resampling.LANCZOS).save(work/'encounter.jpg',quality=97,subsampling=0)
    print(path,base.size,path.stat().st_size,flush=True)
def triptych():
    w=600
    h=w*3//2
    gap=14
    page=Image.new('RGB',(3*w+2*gap,h),'#e8e1d5')
    close=Image.new('RGB',(3*w+2*gap,w),'#e8e1d5')
    for i in range(3):
        name=out/('%02d %s.png'%(i+1,specs[i][0]))
        with Image.open(name) as src:
            x,y=[(1970,2745),(2010,2600),(806,1222)][i]
            half=[775,410,430][i]
            close.paste(src.crop((x-half,y-half,x+half,y+half)).resize((w,w),Image.Resampling.LANCZOS),((w+gap)*i,0))
            page.paste(src.resize((w,h),Image.Resampling.LANCZOS),((w+gap)*i,0))
    close.save(work/'details.jpg',quality=98,icc_profile=profile,subsampling=0)
    page.save(out/'三联画预览.jpg',quality=97,icc_profile=profile,subsampling=0)
if __name__=='__main__':
    for n in sys.argv[1:] or ['0','1','2','all']:
        if n=='all':triptych()
        else:save(int(n))
