"""Echo: continuous radial wave field. Run with Blender --background --python, or CPython.

Run wave_overlay.cjs first. Default produces three proofs; -- --movie makes the loop.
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

W,H=2160,3240
fps=60
duration=12
N=fps*duration
size=(W,H)
begin=time.monotonic()
def report(*words):
    print('%.2fs'%(time.monotonic()-begin),*words,flush=True)

vertex="""#version 330 core
in vec3 xyz; // travel coordinate, launch angle, scatter
in vec2 rl;
uniform float phase;
uniform float side;
out vec2 power;
out float spread;
const float TAU=6.28318530718;
const float W=2160.;
const vec2 axis=vec2(cos(.604),sin(.604));
const vec2 ortho=vec2(-axis.y,axis.x);
float reach(float s){ return .038+s*(.020+s*(.0009+.00019*s)); }
void main(){
    float amber=.5+side*.5;
    float t=TAU*phase;
    float k=mix(1.65,3.79,amber);
    float j=xyz.x;
    float a=xyz.y;
    float dust=xyz.z;
    float d=reach(j);
    vec2 n=vec2(-cos(a),sin(a));
    vec2 tangent=vec2(n.y,-n.x);
    // A single, closed 360-degree front per voice. Travelling compression
    // carries a crest across the cloud. Its folds increase with distance.
    float fan=.5+.5*n.x;
    float rough=smoothstep(.038,.356,d*(.62+1.25*fan));
    float advance=8.*phase-.52*amber+.22*sin(2.*t-k*.41)+.115*sin(t+k);
    float delays=sin(3.*a+4.5*d+k+.62*sin(t-4.*d))+.58*sin(6.*a-8.*d+k+.63*cos(t));
    float arg=TAU*(j-advance-(.055+.135*rough)*delays);
    float ca=cos(arg);
    float sa=sin(arg);
    float ripple=sin(2.*a+5.*d+k+.34*sin(t));
    float rise=sin(3.*a-8.*d-k+.31*cos(t+k));
    float roll=sin(6.*a+14.*d+rise+.37*cos(2.*t-k));
    float compression=.80-.135*rough+.075*ripple;
    float pos=j-compression*(sa+.060*sin(2.*arg))/TAU;
    pos+=dust*(.044+.165*rough);
    float r=reach(pos);
    float elastic=.020+.112*rough;
    r*=1.+elastic*(ripple+.84*rise+.43*roll+.65*n.y);
    float front=smoothstep(.012,.15,d);
    vec2 q=r*(n+tangent*(.010+.074*rough)*sin(3.*a+4.*r+k+.34*cos(t)));
    q.y*=1.04;
    // Nested eddies bend the same material sheet from the source outwards.
    float u=q.x,v=q.y;
    float spin=sin(8.*u+7.*v+k+.36*sin(t));
    float c1=sin(16.*v+4.4*r+k+1.3*spin+.34*sin(2.*t+k));
    float c2=sin(15.*u-6.*v-k+.8*c1+.25*cos(2.*t));
    float z=r*(.13*c1+.087*roll+.142*rise+.06*dust);
    q+=vec2(c1,c2)*(.0026*front+.034*rough);
    float twist=sin(30.*q.x+14.*q.y+k+1.34*c1+.37*cos(t+side));
    float sheet=sin(38.*q.y-19.*q.x+1.12*c2+k+.46*sin(t));
    q+=(.0014*front+.014*rough)*vec2(sheet,twist);
    q+=(.00047+.0042*rough)*vec2(sin(85.*q.x+49.*q.y+sheet*2.+k+.72*sin(t)),
                                 cos(69.*q.y-70.*q.x+twist*2.+.5*sin(t)));
    q+=.0014*dust*rough*tangent;
    q.x+=side*(.27+.072*cos(2.*t+9.*r))*q.y*exp(-q.y*q.y*51.)*smoothstep(.026,.174,r);
    q.x-=.076*smoothstep(.12,.5,abs(q.y));
    // Attenuation at the *other* source, not an aperture around this one.
    float behind=-q.x-.125*tanh(4.4*q.y)+.05*smoothstep(.10,.48,abs(q.y));
    float gate=1.-smoothstep(.136,.280,behind+.043*sheet*rough);
    float inner=smoothstep(.042,.078,d);
    float falloff=1.-.85*smoothstep(.49,1.05,d);
    float weight=.135+1.97*pow(max(0.,1.-fan),3.1);
    float line=.5+.5*ca;
    float envelope=.52+.27*sin(4.*a+2.93*j+k)+.21*sin(2.*a-1.68*j+side);
    float energy=(.058+.038*rough+line*line*(.32+.68*envelope))*(.885+.19*roll+.17*c1+.14*twist);
    float sentence=.78+.32*cos(2.*t-.95*j-.94*amber+.48*rise)+.11*cos(t-j*.43+k);
    float e=rl.y*energy*sentence*gate*falloff*inner;
    e*=mix(weight,1.,smoothstep(.074,.36,d))*(1.11+1.04*rough);
    e*=1.+.25*rough*sin(2.*a+5.*r+k+.7*cos(t));
    float radius=rl.x*W*(1.+.063*sin(3.*t+z*87.)+.065*ca);
    vec2 p=vec2(0,.063)+side*(axis*(.178+q.x)+ortho*q.y);
    gl_Position=vec4(2.*p.x,-p.y/.75,.3*z,1.);
    float sigma=clamp(sqrt(.126+radius*radius*.264),.38,2.4);
    gl_PointSize=ceil(sigma*5.);
    spread=gl_PointSize*gl_PointSize/(2.*sigma*sigma);
    float flux=pow(radius,1.62)*e/(sigma*sigma);
    power=vec2(1.-amber,amber)*flux;
}
"""
fragment="""#version 330 core
in vec2 power;
in float spread;
out vec2 pressure;
void main(){
    vec2 d=gl_PointCoord-vec2(.5);
    pressure=power*exp(-dot(d,d)*spread);
}
"""
fullscreen="""#version 330 core
out vec2 uv;
void main(){
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(2.*uv-1.,0.,1.);
}
"""
grade="""#version 330 core
uniform sampler2D field;
uniform sampler2D art;
uniform float phase;
in vec2 uv;
out vec4 result;
vec2 at(float k){return textureLod(field,uv,k).rg;}
vec3 color(vec2 v) {
    vec3 rgb=vec3(.056,.455,1.01)*v.x+vec3(1.02,.344,.062)*v.y;
    rgb+=vec3(.056,.075,.06)*min(v.x,v.y);
    return 1.-exp(-rgb);
}
void main(){
    vec2 pos=(uv-.5)*vec2(1.,1.5);
    float t=phase*6.28318530718;
    vec2 s0=at(0.)*.5;
    vec2 bands=(s0+.085*at(1.4))*.51;
    vec2 nearGlow=(.53*at(2.6)+.47*at(3.7))*.22;
    vec2 farGlow=(.54*at(5.)+.46*at(6.65))*.18;
    float overlap=sqrt(max(0.,nearGlow.x*nearGlow.y));
    vec3 c=color(bands)+.22*color(nearGlow)+.164*color(farGlow);
    c+=.15*(1.-exp(-overlap*1.5))*vec3(.95,.945,1.);
    c*=1.-.52*pow(dot(pos,pos),1.65);
    c*=1.-.962*smoothstep(.773,.964,uv.y);
    // Light shoulder protects the highlights where the two voices intersect.
    c=min(c,vec3(.685))+.315*(1.-exp(-max(c-.685,vec3(0.))/.315));
    c+=vec3(.0065,.009,.019);
    vec4 layer=texture(art,uv);
    if(layer.a>.001 && uv.y<.78){
        vec2 reflected=at(6.0)*.5;
        vec3 bounce=vec3(.05,.48,1.)*reflected.r+vec3(1.,.48,.09)*reflected.g;
        layer.rgb=layer.rgb*(1.+.038*sin(2.*t+uv.x*7.))+.058*(1.-exp(-bounce));
    }
    result=vec4(mix(c,layer.rgb,layer.a),1.);
}
"""

def geometry(side,detail):
    # Sample the entire cloud in wave travel time. Each grain keeps its
    # own depth scatter, radius and reflectance throughout the loop.
    rng=np.random.default_rng(89350+side)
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
        radius=.000315*np.exp(.417*G())*(1.+1.05*R()**55)*detail**(-.32)
        light=np.exp(.54*G())*(.76+.86*np.sqrt(r))*(1./detail**.48)
        yield np.column_stack((j[keep],a[keep],dust[keep],radius[keep],light[keep])).astype('f')

def encode_stream(file):
    return sp.Popen(['ffmpeg','-hide_banner','-loglevel','warning','-nostdin','-n',
        '-f','rawvideo','-pixel_format','rgb24','-video_size',f'{W}x{H}','-framerate',str(fps),'-i','pipe:0',
        '-an','-vf','scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p',
        '-c:v','h264_nvenc','-preset','p6','-tune','hq','-profile:v','high','-rc','vbr','-cq','16','-b:v','90M',
        '-maxrate','145M','-bufsize','220M','-g','120','-bf','3','-spatial-aq','1','-aq-strength','6',
        '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-movflags','+faststart',str(file)],
        stdin=sp.PIPE,creationflags=getattr(sp,'CREATE_NO_WINDOW',0))

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--movie',action='store_true')
    ap.add_argument('--detail',type=float,default=1.16)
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
    fixed=ctx.texture(size,4,(work/'wave-overlay.rgba').read_bytes())
    screen=ctx.vertex_array(post,[])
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
        waves.build_mipmaps(0,8)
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
                str(work/f'flow-check-{i}.jpg')],input=data,check=True)
            report('proof',i)
        return
    out=work/'flow-master.mp4'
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
