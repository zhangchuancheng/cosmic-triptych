"""Echo: continuous radial wave field. Run with Blender --background --python, or CPython.

Run echo32_plates.cjs first. Default produces three proofs; -- --movie makes the loop.
GL receives two additive pressure channels and the stationary suit, mineral and type.
"""
from pathlib import Path
import sys, time, subprocess as sp, argparse

here=Path(__file__).resolve().parent
root=here.parent
work=root/'work'
sys.path[:0]=[str(here),str(work/('wave-gl' if sys.version_info.minor==13 else 'wave-runtime'))]
import numpy as np
import moderngl as gl
import echo

W,H=4320,6480
fps=60
duration=12
N=fps*duration
size=(W,H)
begin=time.monotonic()
def report(*words):
    print('%.2fs'%(time.monotonic()-begin),*words,flush=True)

from echo_flow import fullscreen
vertex=(here/'echo32.vert').read_text(encoding='utf-8')
fragment=(here/'echo32.frag').read_text(encoding='utf-8')
grade=(here/'echo32_grade.frag').read_text(encoding='utf-8')

def geometry(side,detail,batch=0,groups=1):
    # Sample the entire cloud in wave travel time. Each grain keeps its
    # own depth scatter, radius and reflectance throughout the loop.
    rng=np.random.default_rng(89350+side+batch*761)
    js=np.linspace(0,16.4,16384,dtype=np.float32)
    rs=.038+js*(.020+js*(.0009+.00019*js))
    n=int(detail*440000)
    def R():return rng.random(n,dtype=np.float32)
    def G():return rng.standard_normal(n,dtype=np.float32)
    for _ in range(12):
        r=(.038**1.50+R()*(1.24**1.5-.038**1.5))**(1/1.5)
        j=np.interp(r,rs,js).astype('f')
        a=(R()-.5)*6.28318530718
        u=.178-r*np.cos(a)
        v=1.04*r*np.sin(a)
        x,y=echo.project(u,v,side)
        keep=(abs(x)<.70+.09*r)&(abs(y)<.95+.18*r)&(u>-.41)
        # A thin sheet, slower eddies along its flanks, and loose spray.
        dust=G()*(.54+1.65*R()**4+6.*R()**20)
        radius=.000315*np.exp(.417*G())*(1.+1.05*R()**55)*(detail*groups)**(-.32)
        light=np.exp(.54*G())*(.76+.86*np.sqrt(r))*(1./(detail*groups)**.48)
        yield np.column_stack((j[keep],a[keep],dust[keep],radius[keep],light[keep])).astype('f')

def encode_stream(file):
    return sp.Popen(['ffmpeg','-hide_banner','-loglevel','warning','-nostdin','-n',
        '-f','rawvideo','-pixel_format','rgb24','-video_size',f'{W}x{H}','-framerate',str(fps),'-i','pipe:0',
        '-an','-vf','scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p',
        '-c:v','av1_nvenc','-level','6.2','-tier','1','-preset','p6','-tune','hq','-rc','vbr','-cq','16','-b:v','162M',
        '-maxrate','225M','-bufsize','310M','-g','120','-bf','3','-spatial-aq','1','-aq-strength','6',
        '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-movflags','+faststart',str(file)],
        stdin=sp.PIPE,creationflags=getattr(sp,'CREATE_NO_WINDOW',0))

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--movie',action='store_true')
    ap.add_argument('--detail',type=float,default=3.6)
    ap.add_argument('--proof',default='0,70,244')
    opt=ap.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    ctx=gl.create_standalone_context(require=330)
    report(ctx.info['GL_RENDERER'])
    scene=ctx.program(vertex_shader=vertex,fragment_shader=fragment)
    post=ctx.program(vertex_shader=fullscreen,fragment_shader=grade)
    waves=ctx.texture(size,2,dtype='f2')
    waves.repeat_x=waves.repeat_y=False
    particles=ctx.framebuffer(color_attachments=[waves])
    final=ctx.framebuffer(color_attachments=[ctx.texture(size,4)])
    fixed=ctx.texture(size,4,(work/'plate32-movie.rgba').read_bytes())
    screen=ctx.vertex_array(post,[])
    scene['W']=float(W)
    post['field']=0
    post['art']=1
    layers=[]
    count=0
    for side in (-1,1):
        for data in geometry(side,opt.detail):
            count+=len(data)
            buf=ctx.buffer(data.tobytes())
            va=ctx.vertex_array(scene,[(buf,'3f 2f','xyz','rl')])
            layers.append((side,va))
    report('particles',count)
    ctx.blend_func=(gl.ONE,gl.ONE)
    ctx.enable(gl.PROGRAM_POINT_SIZE)
    def frame(i):
        cycle=((i+365)%N)/N
        particles.use()
        particles.clear()
        ctx.enable(gl.BLEND)
        # Two temporal samples integrate narrow glints without softening the type.
        for shutter in (-.155,.155):
            scene['phase']=(cycle+shutter/N)%1.
            for side,va in layers:
                scene['side']=side
                va.render(mode=gl.POINTS)
        ctx.disable(gl.BLEND)
        final.use()
        waves.build_mipmaps(0,10)
        waves.use(0)
        fixed.use(1)
        post['phase']=cycle
        screen.render(vertices=3)
        return final.read(components=3,alignment=1)
    if not opt.movie:
        for i in map(int,opt.proof.split(',')):
            data=frame(i)
            sp.run(['ffmpeg','-v','error','-y','-f','rawvideo','-s',f'{W}x{H}','-pix_fmt','rgb24',
                '-i','pipe:0','-frames:v','1','-vf','scale=1100:1650:flags=lanczos','-q:v','2',
                str(work/f'fine-check-{i}.jpg')],input=data,check=True)
            report('proof',i)
        return
    out=work/'fine-master.mp4'
    if out.exists(): raise FileExistsError(out)
    enc=encode_stream(out)
    try:
        for i in range(N):
            data=frame(i)
            if i==0:first=data
            enc.stdin.write(data)
            if i%60==59:report(i+1,'frames')
    finally:
        enc.stdin.close()
        result=enc.wait()
    if result:raise RuntimeError('Encoder exited with '+str(result))
    report('frame 720 = frame 0',frame(N)==first)
    report(out,out.stat().st_size)
if __name__=='__main__':main()
