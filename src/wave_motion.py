"""Echo: time-dependent particle pass. Run with Blender --background --python, or CPython.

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
in vec3 xyz;
in vec2 rl;
uniform float phase;
uniform float side;
uniform int train;
out vec2 power;
out float spread;
const float TAU=6.28318530718;
const float W=2160.;
const vec2 axis=vec2(cos(.604),sin(.604));
const vec2 ortho=vec2(-axis.y,axis.x);
void main(){
    float amber=0.5+side*0.5;
    float t=TAU*phase;
    float lag=amber*.93;
    vec2 focus=vec2(0,.063)+axis*(side*.178);
    vec3 p=xyz;
    float radius=rl.x*W;
    float e=rl.y;
    if (train==1) {
        // Each emitter has ten travelling crests. The next crest appears in
        // complete darkness while the oldest dissolves beyond the crossing.
        float advance=20.*phase+.44*sin(2.*t-lag)+.19*sin(t+lag);
        float j=mod(10.*xyz.y+advance-.85*amber,10.);
        float a=xyz.x;
        float phi=a*(1.56-.083*j);
        float d=.037+.0136*j+.00091*j*j;
        float envelope=smoothstep(0.,1.2,j)*(1.-smoothstep(7.45,9.98,j));
        float bend=sin(32.*d-2.*t+side+phi*3.);
        float width=(.00038+.00028*j)*(1.+.38*smoothstep(3.,7.,j));
        float h=xyz.z;
        float du=-d*cos(phi);
        float dv=d*sin(phi);
        du+=.0115*sin(33.*dv+1.43*side+7.*d+.36*sin(t))*smoothstep(0.,.18,d);
        du+=width*h*cos(phi)+.0035*bend*smoothstep(0.,.21,d);
        dv-=width*h*sin(phi);
        p.z=.18+.027*sin(80.*dv+32.*d+.4*sin(2.*t))+.002*h;
        p.xy=focus+side*(axis*du+ortho*dv);
        float local=2.*t-lag-j*.47;
        float msg=pow(.5+.5*cos(local),3.);
        float second=.5+.5*sin(t+side*1.57);
        float path=(1.-a*a);
        e*=path*path*envelope*(.56+.056*j)*(1.03+.5*sin(34.*dv+12.*d+.62*sin(local)));
        e*=(.62+msg*(1.7+.75*second))*(.9+.2*sin(72.*dv-3.*t));
        radius*=1.02+.22*smoothstep(-.4,.8,bend);
    } else {
        // Particle orbits in a projected 3D swell. Position, scattering
        // and luminous flux use the delayed phase at the rest position.
        vec2 q=p.xy-focus;
        float r=length(q)+.00001;
        vec2 n=q/r;
        vec2 tangent=vec2(-n.y,n.x);
        float az=n.x*side;
        float az2=n.y*side;
        float travel=2.*t-lag-r*23.7+.7*az+.56*sin(n.y*3.+r*6.)+2.1*p.z;
        float front=cos(travel);
        float longWave=sin(t-10.*r+3.*az2+side);
        float shear=sin(3.*t-42.*r+12.*p.z+1.4*az);
        float billow=sin(4.*t-55.*r+11.*az2+20.*p.z);
        float rise=.0035+.014*smoothstep(.07,.43,r);
        float boundary=smoothstep(0.,.064,min(.505-abs(p.x),.76-abs(p.y)));
        float amp=rise*(.27+.73*smoothstep(.042,.22,r))*boundary;
        p.xy+=amp*(n*(.84*sin(travel)+.39*longWave+.21*shear+.07*billow)+
              tangent*(.55*front+.42*sin(t+10.*p.z+6.*az)+.16*shear));
        p.z+=rise*(.62*front+.24*shear);
        float froth=.5+.5*cos(travel+.7*az2);
        e*=max(.18,.70+.18*longWave+.115*shear+.095*billow+.92*froth*froth)*.49;
        e*=1.+.085*sin(6.*t+340.*p.z+101.*r);
        radius*=1.+.094*front+.052*shear;
    }
    gl_Position=vec4(2.*p.x,-p.y/.75,.3*p.z,1.);
    float sigma=clamp(sqrt(.126+radius*radius*.264),.38,2.4);
    gl_PointSize=ceil(sigma*5.);
    spread=gl_PointSize*gl_PointSize/(2.*sigma*sigma);
    float flux=(.7+.3*clamp(1.+p.z*3.,.65,1.35))*pow(max(.01,radius),1.62)*e/(sigma*sigma);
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
    float seam=exp(-dot(pos+vec2(0,.063),pos+vec2(0,.063))*96.);
    float pulse=.5+.5*cos(t*2.-2.9);
    float overlap=sqrt(max(0.,nearGlow.x*nearGlow.y));
    vec3 c=color(bands)+.22*color(nearGlow)+.164*color(farGlow);
    c+=seam*(.064+.25*pulse*pulse)*(1.-exp(-overlap*2.))*vec3(.95,.945,1.);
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
    # Same seed sequence, density and material fields as the still renderer.
    scale=detail**(-.29)
    for i in range(12):
        yield echo.wave(side,int(detail*360000),909+25*i+side,scale)

def signals(side):
    rng=np.random.default_rng(2038+side)
    n=128000
    t=rng.uniform(-1,1,n)
    ring=np.floor(rng.random(n)*10.)*.1
    width=rng.normal(size=n)*(.59+3.4*rng.random(n)**5)
    rad=.00022*np.exp(rng.normal(size=n)*.45)
    intensity=np.exp(rng.normal(size=n)*.41)
    return np.column_stack((t,ring,width,rad,intensity)).astype('f')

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
        for train,stream in [(0,geometry(side,opt.detail)),(1,[signals(side)])]:
            for data in stream:
                count+=len(data)
                buf=ctx.buffer(data.tobytes())
                va=ctx.vertex_array(scene,[(buf,'3f 2f','xyz','rl')])
                layers.append((side,train,va))
    report('particles',count)
    ctx.blend_func=(gl.ONE,gl.ONE)
    ctx.enable(gl.PROGRAM_POINT_SIZE)
    def frame(i):
        cycle=((i+210)%N)/N
        particles.use()
        particles.clear()
        ctx.enable(gl.BLEND)
        # Two temporal samples integrate narrow glints without softening the type.
        for shutter in (-.155,.155):
            scene['phase']=(cycle+shutter/N)%1.
            for side,train,va in layers:
                scene['train']=train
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
                str(work/f'wave-check-{i}.jpg')],input=data,check=True)
            report('proof',i)
        return
    out=work/'wave-master.mp4'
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
