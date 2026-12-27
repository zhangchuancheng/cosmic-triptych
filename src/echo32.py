"""Render the opening pose of Echo at 32000 x 48000 from the continuous GPU field.
Run echo32_plates.cjs, then this with Blender in the background, then echo32_publish.cjs.
"""
from pathlib import Path
import sys, json
sys.path.insert(0,str(Path(__file__).resolve().parent))
from echo_fine import work, geometry, gl, np, report, vertex, fragment, fullscreen, grade

W,H=32000,48000
TW,TH=8192,4096
margin=1024
span=(TW+2*margin,TH+2*margin)
phase=365./720.
batch_count=8
detail=3.6
output=work/'echo32.rgb'
tile_vertex="""#version 330 core
in vec4 star;
uniform vec2 origin,span;
out vec2 power;
out float spread;
void main(){
    gl_Position=vec4(2.*((star.xy-origin)/span)-1.,0.,1.);
    float radius=star.z;
    float sigma=clamp(sqrt(.13+radius*radius*.31),.44,12.);
    gl_PointSize=ceil(sigma*5.4);
    spread=gl_PointSize*gl_PointSize/(2.*sigma*sigma);
    float flux=pow(radius,1.62)*abs(star.w)/(sigma*sigma);
    power=(star.w<0.?vec2(1.,0.):vec2(0.,1.))*flux;
}
"""

def variant(source,name):
    return source.replace('#version 330 core','#version 330 core\n#define '+name,1)

def project(ctx):
    # Evaluate the same nonlinear motion as the movie, once, in global coordinates.
    fb=ctx.simple_framebuffer((4,4))
    fb.use()
    proj=ctx.program(vertex_shader=variant(vertex,'STORE'),varyings=['packedPoint'])
    proj['W']=float(W)
    proj['phase']=phase
    buckets=[[] for _ in range(0,H,TH)]
    n=kept=0
    for batch in range(batch_count):
        for side in (-1,1):
            proj['side']=float(side)
            for data in geometry(side,detail,batch,batch_count):
                buf=ctx.buffer(data.tobytes())
                va=ctx.vertex_array(proj,[(buf,'3f 2f','xyz','rl')])
                out=ctx.buffer(reserve=len(data)*16)
                va.transform(out,mode=gl.POINTS,vertices=len(data))
                p=np.frombuffer(out.read(),dtype='f').reshape(-1,4)
                va.release()
                buf.release()
                out.release()
                n+=len(p)
                x,y=p[:,0],p[:,1]
                inBounds=(x>-margin)&(x<W+margin)&(y>-margin)&(y<H+margin)&(np.abs(p[:,3])>1.e-6)
                p=p[inBounds]
                kept+=len(p)
                if not kept:raise RuntimeError('Empty projection')
                y=np.ascontiguousarray(p[:,1])
                for i,b in enumerate(buckets):
                    sel=(y>=i*TH-margin)&(y<(i+1)*TH+margin)
                    if sel.any(): b.append(p[sel])
        report('field',batch+1,'of',batch_count,'projected',n,'in bounds',kept)
    fb.release()
    proj.release()
    return buckets

def render(ctx,buckets):
    # The guard band covers all filter footprints. Aligned mipmaps keep the
    # broad glow from changing at tile boundaries, including the last row.
    grains=ctx.program(vertex_shader=tile_vertex,fragment_shader=variant(fragment,'PRINT'))
    post=ctx.program(vertex_shader=fullscreen,fragment_shader=variant(grade,'PRINT'))
    grains['span']=span
    waves=ctx.texture(span,2,dtype='f2')
    waves.repeat_x=waves.repeat_y=False
    field=ctx.framebuffer(color_attachments=[waves])
    final=ctx.framebuffer(color_attachments=[ctx.texture((TW,TH),4)])
    screen=ctx.vertex_array(post,[])
    post['field']=0
    post['sampleSpan']=span
    post['edge']=float(margin)
    post['phase']=phase
    textures=[]
    meta=json.loads((work/'plate32.json').read_text(encoding='utf-8'))
    for i,(name,sampler) in enumerate([('human','human'),('amber','mineral'),('title','title')],1):
        rect=tuple(meta[name][key] for key in ('left','top','width','height'))
        tex=ctx.texture(rect[2:],4,(work/f'plate32-{name}.rgba').read_bytes())
        tex.repeat_x=tex.repeat_y=False
        textures.append(tex)
        post[sampler+'Rect']=rect
        post[sampler+'Map']=i
    ctx.blend_func=(gl.ONE,gl.ONE)
    ctx.enable(gl.PROGRAM_POINT_SIZE)
    with output.open('xb') as out:
        for i,b in enumerate(buckets):
            y=i*TH
            h=min(H-y,TH)
            row=np.empty((h,W,3),np.uint8)
            buf=ctx.buffer(np.concatenate(b).tobytes())
            b.clear()
            va=ctx.vertex_array(grains,[(buf,'4f','star')])
            for x in range(0,W,TW):
                w=min(W-x,TW)
                grains['origin']=(x-margin,y-margin)
                field.use()
                field.clear()
                ctx.enable(gl.BLEND)
                va.render(mode=gl.POINTS)
                ctx.disable(gl.BLEND)
                final.use()
                waves.build_mipmaps(0,10)
                waves.use(0)
                for j,tex in enumerate(textures,1):tex.use(j)
                post['offsetPx']=(x,y)
                screen.render(vertices=3)
                pixels=final.read(viewport=(0,0,w,h),components=3,alignment=1)
                row[:,x:x+w]=np.frombuffer(pixels,np.uint8).reshape(h,w,3)
            va.release()
            buf.release()
            row.tofile(out)
            report('rows',y+h,'of',H)
    if output.stat().st_size!=W*H*3:raise RuntimeError('Incomplete file')
    report(output,output.stat().st_size)

if __name__=='__main__':
    if output.exists():raise FileExistsError(output)
    ctx=gl.create_standalone_context(require=330)
    report(ctx.info['GL_RENDERER'])
    render(ctx,project(ctx))
