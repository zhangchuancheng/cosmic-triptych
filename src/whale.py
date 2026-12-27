"""The ruins of time. Procedural whale and city, all coordinates in camera units.
blender --factory-startup -b -P src/whale.py -- 4000 48
"""
import bpy,sys,random as r,math,numpy as np
from mathutils import Vector as V
from math import sin,cos,pi
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'work'
width,samples=map(int,sys.argv[sys.argv.index('--')+1:][:2])
height=width*3//2
root.mkdir(exist_ok=True)
r.seed(8173)
U=r.uniform
X,Y,Z=map(V,((1,0,0),(0,1,0),(0,0,1)))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
def obj(name,data):
    ob=bpy.data.objects.new(name,data)
    scene.collection.objects.link(ob)
    return ob
camera=obj('The drifting vault',bpy.data.cameras.new('Camera'))
camera.location=(50,75,180)
camera.data.clip_end=440
camera.data.type='ORTHO'
camera.data.ortho_scale=150
scene.camera=camera
scene.render.engine='CYCLES'
pref=bpy.context.preferences.addons['cycles'].preferences
pref.compute_device_type='OPTIX'
pref.refresh_devices()
for device in pref.devices: device.use=device.type=='OPTIX'
scene.cycles.device='GPU' if any(d.use for d in pref.devices) else 'CPU'
scene.cycles.samples=samples
scene.cycles.max_bounces=2
scene.cycles.sample_clamp_indirect=3.0
scene.cycles.diffuse_bounces=1
scene.cycles.use_adaptive_sampling=False
scene.cycles.use_denoising=False
scene.render.resolution_percentage=100
scene.render.resolution_x,scene.render.resolution_y=width,height
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
scene.render.image_settings.color_depth='8'
scene.render.image_settings.compression=25
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.world=bpy.data.worlds.new('Darkness')
scene.world.color=(.084,.102,.119)
def sun(direction,tint,strength,size):
    light=bpy.data.lights.new('Solar wind','SUN')
    light.color=tint
    light.energy=strength
    light.angle=size
    ob=obj('Solar wind',light)
    ob.rotation_euler=(-V(direction)).to_track_quat('-Z','Y').to_euler()
sun((-.46,.92,.23),(1,.86,.68),4.6,.12)
sun((.84,.78,-.52),(1,.6,.24),16,.061)
sun((-.93,-.6,.12),(.36,.63,.86),1.85,.10)
sun((-.8,.15,.92),(.76,.83,.9),.71,.35)
def mat(name,color,emission=0):
    m=bpy.data.materials.new(name)
    if bpy.app.version < (5,0,0): m.use_nodes=True
    n=m.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=(*color,1)
    n.inputs['Roughness'].default_value=.79
    n.inputs['Specular IOR Level'].default_value=.24
    if emission:
        n.inputs['Emission Color'].default_value=(*color,1)
        n.inputs['Emission Strength'].default_value=emission
        m.cycles.emission_sampling='NONE'
    return m
mats=[mat('Concrete',c) for c in [(.62,.52,.39),(.3,.256,.214),(.43,.398,.33),(.77,.686,.54),(.47,.49,.49),(.15,.16,.17),(.12,.104,.094),(.038,.031,.026)]]
mats+=[mat('Relics',(1,.355,.053),4),mat('Quartz',(1,.72,.39),14),mat('Glass',(.02,.047,.055)),mat('Phosphor',(.29,.81,1),5)]
verts=[]; faces=[]; ids=[]
def f(i,*idx):
    faces.append(idx)
    ids.append(i)
def flush(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for m in mats:mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',np.asarray(ids,dtype=np.int32))
    mesh.update()
    obj(name,mesh)
    print(name,len(verts),'verts',len(faces),'surfaces',flush=True)
    verts.clear();faces.clear();ids.clear()
def box(c,a,b,h,i):
    # Three half-axes describe a single prism
    j=len(verts)
    if a.cross(b).dot(h)<0:b=-b
    aa=c-a-b;bb=c+a-b;cc=c+a+b;dd=c-a+b
    verts.extend((tuple(aa-h),tuple(bb-h),tuple(cc-h),tuple(dd-h),tuple(aa+h),tuple(bb+h),tuple(cc+h),tuple(dd+h)))
    faces.extend([(j,j+3,j+2,j+1),(j,j+1,j+5,j+4),(j+1,j+2,j+6,j+5),(j+2,j+3,j+7,j+6),(j+3,j,j+4,j+7),(j+4,j+5,j+6,j+7)])
    ids.extend([i]*6)
def block(c,x,y,z,i):box(c,X*x,Y*y,Z*z,i)
def axes(d):
    a=d.orthogonal().normalized()
    return a,d.cross(a).normalized()
def rod(p,q,rad,i):
    d=(q-p)*.5
    a,b=axes(d)
    box(p+d,a*rad,b*rad,d,i)
nblocks=0
colors=(0,0,0,1,2,2,3,3,3,3,4,5)
def tower(p,d,a,w,h,bright):
    global nblocks
    nblocks+=1
    b=d.cross(a).normalized()
    ra=a*w*U(.38,.62)
    rb=b*w*U(.3,.53)
    col=r.choice(colors) if bright else r.choice((1,2,5,6,7,4))
    box(p+d*h*.395,ra,rb,d*h*.605,col)
    if h<.35 or w<.13 or r.random()>.68:return
    if h>.7:
        box(p+d*h*.94,ra*.74,rb*.85,d*h*.205,col)
        if r.random()<.45:
            rod(p+d*h,p+d*h*U(1.23,1.55),.012,6)
        else:
            box(p+d*h*1.146,ra*.82,rb*.93,d*.018,6)
    if h>.51:
        glow=r.random()<.12
        for j in range(1,int(h/.095)):
            if glow and r.random()<.20:
                k=8
            elif j%2==0:k=5
            else:continue
            box(p+d*(j*.082),ra*1.015,rb*1.015,d*.014,k)
def curve(ctrl, t):
    n=len(ctrl)-1
    s=max(min(t*n,n),0)
    i=min(n-1,int(s));s-=i
    a,b,c,d=ctrl[max(0,i-1)],ctrl[i],ctrl[i+1],ctrl[min(i+2,n)]
    return (b*2+(c-a)*s+(a*2-b*5+c*4-d)*(s*s)+(-a+3*b-3*c+d)*(s*s*s))*.5
def bone(coords,scale=1,city=.38,up=.15,tint=2,base=Z,facets=10):
    pts=[V(c[:3]) for c in coords]
    widths=[V((c[3]*scale,c[4]*scale if len(c)>4 else c[3]*scale)) for c in coords]
    length=sum((p-q).length for p,q in zip(pts,pts[1:]))
    rings=max(7,int(length*2.9))
    last=-1
    for m in range(rings+1):
        t=m/rings
        o=curve(pts,t)
        w=curve(widths,t)
        d=(curve(pts,t+.001)-curve(pts,t-.001)).normalized()
        side=d.cross(base).normalized()
        depth=side.cross(d)
        start=len(verts)
        angles=[]
        for j in range(facets):
            ang=(j*2*pi/facets)+.06*sin(t*4*pi)
            outward=side*cos(ang)+depth*sin(ang)
            local=(side*(w.x*cos(ang))+depth*(w.y*sin(ang)))
            verts.append(tuple(o+local*U(.9,1)))
            angles.append((local,outward))
        if m==0:f(tint,*range(start,start+facets))
        else:
            for j in range(facets):
                k=(j+1)%facets
                f(tint,last+j,start+j,start+k,last+k)
        if m==rings:f(tint,*range(start+facets-1,start-1,-1))
        last=start
        for j,(local,outward) in enumerate(angles):
            g=max(w.x,w.y)
            if r.random()>=city*min(1,g/.46):continue
            radius=local.length
            s=U(.115,.31)*min(1,g/.55)
            h=U(.13,.45)*min(1,g/.68)
            protrude=(r.random()<up and outward.y>-.06)
            if protrude:h*=U(2,5);s*=1.3
            pos=o+local*.88+d*U(-.12,.12)
            orient=outward if not protrude else (outward+Y*.6).normalized()
            along=orient.cross(d.cross(orient)).normalized()
            tower(pos,orient,along,s,h+.14*radius,r.random()>.15)


# Cranial vault, curved rostrum and two detached mandibles
for s in (-1,1):
    def head(ctrl,**kw):
        bone([(x+.17*z*s,y-.36*z*s,z*s,w,e) for x,y,z,w,e in ctrl],**kw)
    head([(5,116,.1,.18,.24),(13,117,1.8,1.05,1.2),(23,117,3,1.74,2.22),
          (31,115,3.3,2.46,2.2),(36,112,3.2,4.2,3.03),(40,109,2.5,4.4,3.1),
          (44,105,2.4,2.56,2.78),(45,103,2,1,1.9)],city=.95,up=.19,facets=21)
    head([(6,115.5,0,.2,.25),(19,115.3,.6,1.15,1),(30,112,1.5,2.7,2.27),(36,106,2,4.44,2),(42,102.5,2,2.6,2.2),(43,101,1,1,1)],city=.71,facets=16)
    head([(23,113,3,.25,.3),(30,112,5.4,.78,.5),(34,110,7.1,1.1,.83),(35,107,7.6,.61,.6),(34,105,7.6,.45,.44),(31,104,7,.43,.56),(29,106,6.1,.42,.4),(29,109,5,.86,.72),(30,111,4,.38,.51)],city=.5,up=.06)
    head([(4.8,111,.1,.2,.3),(7,110,.63,.95,1),(12,107.3,2.65,1.03,1.02),(22,103.2,5.8,1.3,1.38),(32,101.9,6.42,1.69,1.59),(38,102,5,2.19,1.9),(40,104,4.8,1,1.02)],city=.83,up=.065,facets=15)
    head([(34,102,5,.64,.75),(36,105,5.5,1.03,1),(36,107,6,.3,.41)],city=.66)
    head([(15,115,2,.35,.46),(26,111,4.7,.5,.66),(31,110,6.8,.75,.53)],city=.54)
# Ruined avenues and spires run along the top of the whale
for i in range(1600):
    x=U(9,44)
    q=(x-9)/35
    z=U(-1,1)*min(5,x*.23)
    y=117.7-13*q**4-.2*abs(z)
    h=.15+U(.3,2)*(1.25-abs(z)*.09)*(.65+.8*q)
    if r.random()<.09:h*=U(1.5,2.35)
    tower(V((x,y,z)),Y,X,U(.14,.49),h,True)
flush('01  Pelagic city / mandibles and skull')
spine=[V(x) for x in [(42,105,0),(52,101,0),(64,94,-1),(72,82,-2),(75,70,-1),(69,58,1),(56,49,3),(46,40,3),(46,32,1),(56,28,-1)]]
def frame(t):
    pos=curve(spine,t)
    axis=(curve(spine,t+.001)-curve(spine,t-.001)).normalized()
    up=Z.cross(axis).normalized()
    roll=.3+sin(t*2*pi)*.28
    norm=up*cos(roll)+Z*sin(roll)
    side=axis.cross(norm)
    return pos,axis,norm,side
# Deep segmented vertebrae, dorsal neural processes and paired lateral processes.
N=50
spacing=np.linspace(1.3,.65,N)
spacing/=sum(spacing)
offset=0
for i,step in enumerate(spacing):
    t=offset+step*.5
    offset+=step
    o,a,b,c=frame(t)
    size=1.62+1.14*sin(t*pi*1.48)-1.25*t
    size=max(.81,size+.6*t)
    span=(curve(spine,t+step*.44)-curve(spine,t-step*.44)).length*.5
    def vertebra(ctrl,**kw):
        bone([(*(o+a*x+b*y+c*z),w*size) for x,y,z,w in ctrl],base=c,**kw)
    vertebra([(-span,0,0,1.04),(-span*.65,0,0,1),(.06,0,0,.84),(span*.68,0,0,.97),(span,0,0,1.04)],city=.71,facets=13,up=.04)
    vertebra([(-span*.45,size*.27,0,.54),(.33*span,size*1.72,0,.46),(1.45*span,size*2.28,0,.32),(1.56*span,size*2.61,0,.35)],city=.6,up=.1)
    if t>.34:
        vertebra([(-span*.6,-size*.73,0,.29),(.31*span,-size*1.37,0,.24),(span*.59,-size*1.68,0,.14)],city=.4,up=.04)
    for sign in (-1,1):
        vertebra([(-span*.22,0,sign*size*.38,.33),(span*.34,size*.2,sign*size*1.2,.51),(span*.67,size*.22,sign*size*1.86,.17)],city=.38,up=.04)
    if i%18==17:flush('02  Remnant / spinal district %d'%i)
flush('03  Remnant / spinal district')
for sign in (-1,1):
    for i in range(14):
        t=i/13
        p,a,b,c=frame(.045+t*.323)
        g=sin((.19+.81*t)*pi)**.74
        length=10+18*g
        # Broad rib basket, bowed in depth.
        d=(b*.42+Y*.78+X*.06).normalized()
        d=(d+Z*.25).normalized()
        coords=[]
        for h in range(9):
            u=h/8
            xyz=p-d*(u*length)+c*sign*(1.38+11*sin(pi*.86*u)*(.7+g*.3))
            xyz+=a*(u*(4*t-3)+sin(u*pi)*2.2)+X*(u*(5*t-4))
            w=(1-.65*u)*(.78+.1*cos(u*2*pi))*(1-.19*t)
            coords.append((*xyz,w,w*.89))
        bone(coords,city=.71,up=.043,tint=3 if sign>0 else 1)
    flush('04  Chamber of echoes / ribs %d'%sign)
# Humpback-like shoulder blades, radius, ulna and digital rays
for sign in (1,-1):
    near=sign==1
    def fin(ctrl,**kw):
        bone([(x if near else 93-x*.82,y if near else 99+(y-99)*.83,sign*z,w if near else w*.84) for x,y,z,w in ctrl],**kw)
    for j in range(4):
        fin([(42,88,12,1.52),(45+.32*j,91,13,1.58),(46+1.35*j,97-.5*j,11,1.52),(48+1.4*j,99-.63*j,8,.64)],city=.76,up=.073)
    fin([(42,87,13,1.93),(40,84,14,1.4),(38,81,15,1.2),(36,79,15,1.89)],city=.93)
    for j in (-1,1):
        fin([(35+j*.59,78,15,1.09),(32+1.15*j,74-.77*j,16,.71),(30+1.5*j,70-.98*j,15,.86),(28+j,68,15,1.02)],city=.72,up=.05)
    for j,count in enumerate([5,7,8,6]):
        for k in range(count):
            def digit(s):
                x=25.83+j*1.22-s*(1.53-.15*j)-.14*s**1.43
                y=68-j*.93-s*(1.16+.15*j)
                return (x,y,15-.52*s)
            rad=.79*(1-.54*k/count)
            fin([(*digit(k),rad),(*digit(k+.45),rad*.69),(*digit(k+.9),rad*.92)],city=.25,up=.05,facets=7)
flush('05  Causeways / two pectoral fins')
# Fanning tail remnants, fragments parting
for j in range(13):
    u=j/12
    g=sin(u*pi)
    bone([(55,28,0,.81),(59+u,28+4*u,0,.74),(65-u,27+8*u,0,.63),(70.5,27+10.5*u,0,.43),(78+4*u,30+10*u,-1,.25),(83+7*u,37+3*u,-4,.08)],city=.61,up=.045)
    bone([(55,28,0,.67),(58+u*2,27-1*u,0,.6),(62+2*u,26-4*u,0,.47),(66+3*u,25-6*u,0,.36),(72,22.5-4.5*u,0,.22),(77+u,19-.9*u,0,.08)],city=.55,up=.03)
flush('06  Plumes / decaying flukes')



# Strata of stellar dust and the last eclipse
def sky(width,height):
    buf=np.ones((height,width,4),dtype=np.float32)
    rng=np.random.default_rng(197808)
    domain=rng.uniform(-1,1,(2048,2048)).astype(np.float32)
    def noise(u,v):
        iu=np.floor(u).astype(np.int32);iv=np.floor(v).astype(np.int32)
        a=(u-iu).astype(np.float32);b=(v-iv).astype(np.float32)
        a=a*a*(3.-2.*a); b=b*b*(3.-2.*b)
        return ((1-a)*domain[iu%2048,iv%2048]+a*domain[(iu+1)%2048,iv%2048])*(1-b)+((1-a)*domain[iu%2048,(iv+1)%2048]+a*domain[(iu+1)%2048,(iv+1)%2048])*b
    def fractal(u,v,n=6):
        result=0.
        for octave in range(n):
            result=result+noise(u,v)*(.56**octave)
            u,v=u*1.74-v*1.05+57,v*1.74+u*1.05+71
        return result
    def rgb(tint):
        return np.array(tint,dtype=np.float32)
    gold=rgb((1.,.455,.137))
    pearl=rgb((1.,.79,.54))
    cold=rgb((.26,.57,.82))
    w=100./width
    x=np.arange(width,dtype=np.float32)[None,:]*w
    for j in range(0,height,160):
        y=np.arange(j,min(j+160,height),dtype=np.float32)[:,None]*w
        n=fractal(x/31.,y/33.)
        dust=fractal(x*.067-n*.31,y*.13+n*.53,7)
        fine=fractal(x*.54,y*.37,5)
        sparks=noise(x*15,y*15)
        swirl=fractal(x*.113+dust*.31,y*.38+dust*.52,5)
        dx=x-58;dy=y-98
        d=np.hypot(dx,dy)
        a=np.arctan2(dy,dx)
        phase=np.clip(.5+.5*np.cos(a-.80),0,1)
        edge=d-38
        ext=(edge>=0)
        rimphase=phase**8
        bounce=.0017*np.exp(.5*dust+.37*n+.22*fine)
        ink=rgb((.0021,.0034,.0051))
        pix=ink+cold*bounce[...,None]
        # Teal nebula in the wake of the ruined tail
        flow=y-(30+.43*x+8*sin(1.2))
        cloud=np.exp(-(flow/18)**2)*np.exp(.56*n+.88*dust+.66*swirl+.14*sparks+.36*fine)
        pix+=cold*(cloud*.014*(1-.7*phase))[...,None]
        # Corona, shadow and halo
        sunlit=np.exp(-np.maximum(edge,0)/(6+14*rimphase))*(.003+rimphase*.89)
        fluctuations=1+.2*np.sin(44*a+2*dust)+.1*np.sin(143*a+.3*swirl)+.07*np.cos(303*a)
        sunlit*=np.exp(.66*dust+.31*swirl+.61*n+.13*fine)*fluctuations
        pix+=gold*(ext*sunlit)[...,None]
        globe=rgb((.0011,.0016,.0023))+cold*(.003*bounce+.0011*np.exp(.55*n+.19*fine+.18*dust))[...,None]
        pix=np.where(ext[...,None],pix,globe)
        rim=np.abs(edge)
        expA=np.exp(-rim/(.8+phase*4))
        pix+=gold*(expA*(.001+1.1*rimphase)*np.exp(.22*dust+.09*swirl))[...,None]
        pix+=gold*(np.exp(-rim/.44)*(.01+2.7*rimphase))[...,None]
        pix+=pearl*(np.exp(-rim/.083)*(.021+rimphase*13.9))[...,None]
        pix+=pearl*(np.exp(-rim/.023)*(.042+phase**6*27))[...,None]
        # very fine positive grain and bottom quiet area
        pix*=np.clip((y+1)/31,.22,1)[...,None]
        pix*=np.maximum(.25,1+.09*rng.standard_normal(y.shape[:-1]+(width,),dtype=np.float32))[...,None]
        buf[j:j+len(y),:,:3]=pix
    # Anisotropic diffraction on sparsely distributed background stars
    for k in range(11400):
        ax=r.uniform(0,100);ay=r.uniform(14,150)
        if math.hypot(ax-58,ay-98)<38 and r.random()<.992: continue
        lum=.014/(.014+r.random())**1.31
        size=max(.37,.017/w)
        area=1
        if lum>1.7:size*=1.8;area=int(max(3,size*8))
        cx=int(ax/w);cy=int(ay/w)
        if cx<=area or cy<=area or cx+area>=width or cy+area>=height:continue
        c=pearl if r.random()<.51 else cold
        if area==1:
            buf[cy,cx,:3]+=c*.6*lum
        else:
            u,v=np.ogrid[-area:area+1,-area:area+1]
            dist=np.hypot(u,v)/size
            value=np.exp(-dist**2*1.9)+.059*np.exp(-dist*.64)
            buf[cy-area:cy+area+1,cx-area:cx+area+1,:3]+=c*(value*lum)[...,None]
    return buf
def backdrop():
    m=bpy.data.materials.new('Time subsides')
    if bpy.app.version < (5,0,0): m.use_nodes=True
    nt=m.node_tree
    nt.nodes.clear()
    tex=nt.nodes.new('ShaderNodeTexImage')
    im=bpy.data.images.new('Eclipse',width=width,height=height,alpha=True,float_buffer=True)
    im.pixels.foreach_set(sky(width,height).ravel())
    im.update()
    tex.image=im
    tex.interpolation='Linear'
    tex.extension='EXTEND'
    uv=nt.nodes.new('ShaderNodeTexCoord')
    emission=nt.nodes.new('ShaderNodeEmission')
    output=nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(uv.outputs['Generated'],tex.inputs[0])
    nt.links.new(tex.outputs[0],emission.inputs[0])
    nt.links.new(emission.outputs[0],output.inputs['Surface'])
    m.cycles.emission_sampling='NONE'
    me=bpy.data.meshes.new('Eclipse')
    me.from_pydata([(0,0,-95),(100,0,-95),(100,150,-95),(0,150,-95)],[],[(0,1,2,3)])
    me.materials.append(m)
    bg=obj('Eclipse',me)
    bg.visible_diffuse=False
    bg.visible_glossy=False
    bg.visible_shadow=False
    bg.visible_transmission=False


# Monument towers above the vault. Dark paired curtain walls and setback spires.
r.seed(172)
def highrise(x,y,z,H,radius,k):
    tint=r.choice([0,2,3,4]);floor=H*.85
    c=V((x,y,z))
    def wall(o,sx,sy,sz,j):block(c+V(o),sx,sy,sz,j)
    wall((0,floor*.5,0),radius,.5*floor,.8*radius,tint)
    for s in (-1,1):
        wall((0,.49*floor,s*radius*.81),radius*.76,floor*.481,.035,10)
        wall((s*radius,.49*floor,0),.03,floor*.477,radius*.68,5)
        for b in (-1,1):
            wall((s*radius*.89,.51*floor,b*radius*.78),radius*.125,.521*floor,radius*.156,tint)
        for j in range(3):
            wall(((j-1)*radius*.41,.5*floor,s*radius*.83),.02,.5*floor,.029,1)
        for j in range(int(floor/.123)):
            if r.random()<.43:
                wall((0,j*.119,s*radius*.88),radius*.79,.008,.012,tint)
            elif r.random()<.16:
                wall((radius*U(-.5,.5),j*.119,s*radius*.84),radius*.22,.014,.014,8)
    for j in range(4):
        rad=radius*(1.08-j*.22)
        wall((0,floor+j*.04*H,0),rad,.024*H,rad*.8,tint)
        wall((0,floor+(j+.5)*.04*H,0),rad*1.08,.026,rad*.91,5)
    if k%3:
        wall((0,H,0),radius*.1,.09*H,radius*.107,4)
        wall((0,H*1.107,0),.012,.033*H,.01,4)
        wall((0,H*1.14,0),.026,.026,.026,8)
    if k%4==2:
        p=c+Y*H*.82+X*radius
        b=p+X*radius*2.65+Y*.51
        rod(p,b,.044,tint)
        rod(p+Y*.41,b,.017,4)
        rod(b,b-Y*1.22,.009,6)
        rod(b+X*.12,b-X*.12,.024,8)
for k,val in enumerate([(10,117,1,4.5,.32),(14,117,1,7.5,.44),(15,116,2.5,5.4,.44),(20,115.5,4,6.3,.38),(22,117,3,7.5,.44),(26,116,1,10,.57),(27.4,116,2,6,.47),(28.9,115,2,6.9,.37),(32,114.5,.5,8.3,.48),(34,112,4,7.2,.37),(37,111,4,4.95,.35),(42,106,-1,7,.38)]):
    highrise(*val,k)
# Bridges between roof remains
for ax,ay,bx,by,z in [(21,120,27,120,2),(26,119,32,119,1),(31,116,38,115,3),(10,118,15,118,3)]:
    n=int((bx-ax)/.31)
    p=V((ax,ay,z));q=V((bx,by,z))
    for s in (-1,1):rod(p+Y*.16*s,q+Y*.16*s,.028,6)
    for j in range(n):
        rod(p.lerp(q,j/n)+Y*.16, p.lerp(q,(j+1)/n)-Y*.16,.012,2)
        rod(p.lerp(q,j/n)-Y*.16, p.lerp(q,(j+1)/n)+Y*.16,.012,2)
flush('07  The last inhabited structures')
# Tidal fragmentation. A concentrated ribbon of flotsam leaves each fin.
r.seed(12)
def debris(x,y,z,g):
    p=V((x,y,z))
    b=V((U(-1,1),U(-1,1),U(-1,1))).normalized()
    a,d=axes(b)
    mid=r.choice((0,1,1,3,4,4,5,5,6,7))
    if r.random()<.028:mid=8
    if g<.11 or r.random()<.48:
        box(p,a*g*.42,d*g*U(.14,.39),b*g*.7,mid)
    else:
        tower(p,b,a,g*.7,g*U(.72,1.36),False)
        for i in range(3):
            h=g*U(.12,.42)
            box(p+d*.25*g+a*U(-.48,.48)*g,a*h,b*h*.83,d*U(.5,1.9)*h,mid)
for l in range(5300):
    # shell sloughing off the back and trailing in the eddies
    t=r.random()
    p,a,b,c=frame(t)
    delta=min(25, r.expovariate(.185))
    s=1 if r.random()>.35 else -1
    p+=b*s*(5.9+delta)*(1.1-.5*t)+a*U(-6,8)+c*U(-10,9)
    if p.y<19:continue
    g=U(.017,.069)*(1+r.expovariate(1.35))
    if r.random()<.029:g*=U(2,5.8)
    debris(*p,g)
for _ in range(4300):
    x0,y0,dx,dy=r.choice([(29,68,-21,-20),(28,68,-24,-23),(61,23,32,0),(78,33,24,19),(64,29,38,17),(54,34,-24,6),(16,107,-17,-9),(29,113,-14,22),(74,66,23,20)])
    u=r.random()
    v=r.gauss(0,1.72+3*u)
    x=x0+u*dx+v
    y=y0+u*dy+sin(u*pi)*1.31+r.gauss(0,1.63+u*2.05)
    if y<19:continue
    g=U(.026,.083)*(1+r.expovariate(1.7))
    if r.random()<.044:g*=U(2.2,4.26)
    debris(x,y,U(-9,12),g)
flush('08  Outflow / shards')
# A single survey vessel, minuscule against the ribs
p=V((72.8,104.35,21))
u=V((.944,-.33,0))
v=V((.33,.944,0))
def ship(x,y,z,w,h,e,k):
    box(p+x*u+y*v+z*Z,u*w,v*h,Z*e,k)
ship(0,0,0,1.18,.123,.14,6)
ship(-.75,.067,.041,.48,.08,.17,3)
ship(-.86,.03,.23,.23,.06,.036,10)
ship(-1.18,0,-.05,.41,.05,.06,1)
ship(-.54,.01,.22,.048,.126,.035,4)
ship(-.7,.067,.27,.083,.03,.03,11)
for s in (-1,1):
    rod(p-.57*u,p+.59*u+s*v*.57,.08,2)
    rod(p+.25*u,p+.61*u+s*v*.57,.059,7)
    ship(.63,.51*s,.12,.31,.085,.12,1)
    ship(.68,.51*s,.24,.18,.03,.03,3)
    ship(.96,.51*s,.12,.06,.07,.09,8)
    ship(1.05,.51*s,.12,.034,.047,.09,11)
    ship(.42,.23*s,.24,.24,.083,.14,3)
    ship(.68,.23*s,.24,.118,.066,.12,10)
    ship(.801,.23*s,.24,.022,.066,.12,11)
    ship(.38,.84*s,.01,.04,.22,.05,3)
    ship(.32,1.05*s,.01,.08,.018,.024,8)
    ship(2.23,.51*s,.12,1.16,.011,.019,11)
ship(1.15,0,0,.12,.115,.11,3)
ship(1.3,0,0,.04,.091,.084,11)
ship(3.68,0,0,2.33,.021,.022,11)
for j in range(170):
    off=r.expovariate(.44)
    ship(1.37+off,r.gauss(0,.065+off*.05),.02,U(.028,.14),U(.004,.014),.01,11 if off<3 else 2)
flush('09  What remains / the observer')
backdrop()
print('Tower count',nblocks,flush=True)
scene.render.filepath=str(root/('whale.png' if width==4000 else 'whale%d.png'%width))
bpy.ops.render.render(write_still=True)
