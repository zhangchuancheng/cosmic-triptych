"""Build the two emissaries as geometry and light each for its own half of Echo.
blender -b -t 10 --factory-startup -P actors.py -- both 960 24
"""
import bpy, math, random, sys
from math import sin,cos,pi,atan2,exp
from mathutils import Matrix,Vector as V, Euler
from pathlib import Path
DEST=Path(__file__).resolve().parents[1]/'work'
DEST.mkdir(exist_ok=True)
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
target=args[0] if args else 'both'
res=int(args[1]) if len(args)>1 else 960
samples=int(args[2]) if len(args)>2 else 24
R=random.Random(922)
I=Matrix.Identity(3)
def axis(theta,a):
    return Matrix.Rotation(math.radians(theta),3,a)
def orient(u):
    return V(u).to_track_quat('Z','Y').to_matrix()
def place(o,x=(0,0,0),axes=I):
    o.matrix_world=M @ Matrix.Translation(x) @ axes.to_4x4()
def setup():
    global scene,M
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    M=Matrix.Identity(4)
    scene.render.engine='CYCLES'
    scene.cycles.samples=samples
    scene.cycles.use_denoising=True
    scene.cycles.max_bounces=3
    scene.cycles.diffuse_bounces=1
    scene.cycles.glossy_bounces=2
    scene.cycles.use_adaptive_sampling=True
    scene.cycles.adaptive_threshold=.035
    scene.render.threads_mode='FIXED'
    scene.render.threads=10
    scene.render.resolution_x=scene.render.resolution_y=res
    scene.render.resolution_percentage=100
    scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Void')
    scene.world.color=(.022,.03,.049)
def mesh(n,v,f,m,smooth=False):
    g=bpy.data.meshes.new(n)
    g.from_pydata(v,[],f)
    g.materials.append(m)
    o=bpy.data.objects.new(n,g)
    scene.collection.objects.link(o)
    if smooth:
        for face in g.polygons:face.use_smooth=True
    place(o)
    return o
def mat(n,col,rough=.47,met=.03,emit=0,tooth=0):
    m=bpy.data.materials.new(n)
    if bpy.app.version < (5, 0, 0):m.use_nodes=True
    t=m.node_tree
    p=t.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=(*col,1)
    p.inputs['Roughness'].default_value=rough
    p.inputs['Metallic'].default_value=met
    if emit:
        p.inputs['Emission Color'].default_value=(*col,1)
        p.inputs['Emission Strength'].default_value=emit
    if tooth:
        noise=t.nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value=tooth
        noise.inputs['Detail'].default_value=3
        bump=t.nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.45
        bump.inputs['Distance'].default_value=.032
        t.links.new(noise.outputs['Fac'],bump.inputs['Height'])
        t.links.new(bump.outputs[0],p.inputs['Normal'])
    return m
def box(c,d,m,b=.04,rot=I):
    v=[(x*d[0]/2,y*d[1]/2,z*d[2]/2) for z in (-1,1) for y in (-1,1) for x in (-1,1)]
    f=[(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]
    o=mesh(m.name,v,f,m)
    place(o,c,rot)
    if b:
        mod=o.modifiers.new("Soft chamfers","BEVEL")
        mod.width=min(b,min(d)*.48)
        mod.segments=4
        mod.harden_normals=True
    return o
def connect(L,N):
    return [(k*N+j,k*N+(j+1)%N,(k+1)*N+(j+1)%N,(k+1)*N+j) for k in range(L-1) for j in range(N)]
def ellipse(c,d,m,rot=I):
    N,L=40,22
    v=[]
    for i in range(L):
        e=pi*(i+.002)/(L-1+.004)-pi/2
        for j in range(N):
            t=2*pi*j/N
            v.append((d[0]*cos(e)*cos(t),d[1]*cos(e)*sin(t),d[2]*sin(e)))
    o=mesh(m.name,v,connect(L,N),m,True)
    place(o,c,rot)
    return o
def pipe(pts,r,m,swung=True):
    g=bpy.data.curves.new('Flex','CURVE')
    g.dimensions='3D'
    g.resolution_u=12
    g.bevel_depth=r
    g.bevel_resolution=3
    spl=g.splines.new('BEZIER' if swung else 'POLY')
    if swung:
        spl.bezier_points.add(len(pts)-1)
        for k,p in enumerate(pts):
            b=spl.bezier_points[k]
            b.co=p
            b.handle_left_type=b.handle_right_type='AUTO'
    else:
        spl.points.add(len(pts)-1)
        for k,p in enumerate(pts):spl.points[k].co=(*p,1)
    g.materials.append(m)
    o=bpy.data.objects.new("Flex",g)
    scene.collection.objects.link(o)
    place(o)
def tube(a,b,r,m,r2=None,fold=0,aspect=1,n=36):
    a,b=V(a),V(b)
    l=(b-a).length
    if r2 is None:r2=r
    L=max(4,int(17*fold)) if fold else 4
    v=[]
    phase=R.uniform(-pi,pi)
    for k in range(L):
        t=k/(L-1)
        z=l*t
        if not fold:z=(0,min(.03,.18*l),l-min(.03,.18*l),l)[k]
        for j in range(n):
            phi=j*2*pi/n
            radius=(r+(r2-r)*t)
            if fold:
                q=t*2*pi*fold+phase+1.03*sin(phi+5*t)+.5*cos(2*phi+8*t)+.48*sin(8*t)
                radius*=1+.03*sin(4*phi+t*3)+.07*cos(q)-.03*cos(q*2+1.0)+.017*cos(2*phi+q*2.52)
            else:
                radius-=min(.025,.13*l,.05*r) if k in (0,3) else 0
            v.append((radius*cos(phi),radius*sin(phi)*aspect,z))
    f=connect(L,n)+[tuple(reversed(range(n))),tuple(range((L-1)*n,L*n))]
    o=mesh(m.name,v,f,m,True)
    o.data.polygons[-1].use_smooth=False
    o.data.polygons[-2].use_smooth=False
    place(o,a,orient(b-a))
    return o
def runlight(pos,energy,col,size,ext=None):
    l=bpy.data.lights.new('Silk','AREA')
    l.energy=energy
    l.color=col
    l.size=size
    if ext:
        l.shape='RECTANGLE'
        l.size_y=ext
    o=bpy.data.objects.new('Silk',l)
    scene.collection.objects.link(o)
    o.location=pos
    o.rotation_euler=(-V(pos)).to_track_quat('-Z','Y').to_euler()
def render(name):
    bpy.context.view_layer.update()
    models=[o for o in scene.objects if o.type in ('MESH','CURVE')]
    limits=[o.matrix_world @ V(b) for o in models for b in o.bound_box]
    lowx=min(b.x for b in limits); highx=max(b.x for b in limits)
    lowz=min(b.z for b in limits); highz=max(b.z for b in limits)
    d=bpy.data.cameras.new('Portrait')
    d.type='ORTHO'
    d.ortho_scale=max(highx-lowx,highz-lowz)*1.07
    o=bpy.data.objects.new('Portrait',d)
    scene.collection.objects.link(o)
    scene.camera=o
    o.location=((lowx+highx)/2,-60,(lowz+highz)/2)
    o.rotation_euler=(pi/2,0,0)
    scene.render.filepath=str(DEST/(name+'.png'))
    print('Rendering',name,len(models),'elements',flush=True)
    bpy.ops.render.render(write_still=True)


def spaceman():
    global M
    setup()
    white=mat('Insulated nylon',(.76,.735,.67),.56,tooth=70)
    plate=mat('Ceramic',(.8,.84,.83),.29,.36)
    edge=mat('Silicone',(.074,.115,.159),.42,.2)
    dark=mat('Rubber',(.014,.018,.021),.43,.18)
    red=mat('Rescue orange',(.96,.042,.006),.3,.12)
    inox=mat('Titanium',(.35,.4,.43),.25,.77)
    glass=mat('Visor',( .007,.029,.055),.115,.72)
    gold=mat('Shielding',(.49,.21,.042),.21,.8)
    led=mat('Indicators',(.09,.65,1),.25,.2,3)
    suit=axis(21,'Y') @ axis(22,'Z')
    M=suit.to_4x4()
    box((0,0,1.15),(2.87,4.1,4.57),white,.95)
    ellipse((0,0,-.88),(1.29,1.92,1.5),white)
    box((0,0,-.85),(2.76,3.88,.44),edge,.19)
    for h,c in [(-.8,plate),(-.98,dark)]:
        box((0,0,h),(2.83,3.96,.12),c,.05)
    for x in (-1,-.37,.48,1.16):
        box((x,-1.95,-.85),(.37,.27,.5),plate,.074)
    # Life support box, plenum, ribbed bumpers, cooling fins and service lines.
    box((-1.69,0,1.15),(1.06,3.78,5.08),dark,.3)
    box((-2.21,0,1.22),(1.70,3.7,5.11),plate,.33)
    box((-2.47,0,3.03),(1.56,3.81,1.32),white,.17)
    box((-2.54,0,2.64),(1.55,3.84,.30),red)
    box((-2.57,0,2.28),(1.43,3.81,.09),dark)
    box((-2.43,0,.53),(1.58,3.78,2.46),white,.28)
    box((-2.47,0,-1.13),(1.44,3.7,.68),edge,.12)
    for y in (-1.59,1.59):
        pipe([(-1.84,y,3.65),(-2.84,y,3.8),(-3.34,y,3.51),(-3.34,y,-.84),(-2.80,y,-1.38)],.092,plate)
    box((-3.2,0,.62),(.13,2.27,1.83),edge)
    for i in range(8):
        box((-3.29,0,-.08+.19*i),(.16,2.16,.09),inox)
    for k in range(3):
        box((-2.94+k*.35,-1.89,.78),(.23,.09,1.85),plate)
    for x in (-2.72,-2.23):
        tube((x,-1.44,3.47),(x,-1.44,4.4+(x+2.23)),.056,inox)
        ellipse((x,-1.44,4.4+(x+2.23)),(.09,.09,.09),red)
    for s in (-1,1):
        pipe([(-2.54,s*1.27,-1.29),(-1.97,s*2.02,-1.85),(-.4,s*2.18,-1.4),(.92,s*2,-.98),(1.53,s*1.51,.79)],.139,dark)
        pipe([(-2.54,s*1.55,-1.29),(-1.97,s*2.32,-1.69),(-.4,s*2.42,-1.32),(.92,s*2.18,-.88),(1.66,s*1.51,.66)],.067,white)
    box((1.4,0,1.81),(.71,2.82,2.14),plate,.21)
    box((1.69,0,2.28),(.19,2.54,.71),edge,.052)
    for k in (-1,-.55,0,.55,1):
        tube((1.8,k,2.27),(1.99,k,2.27),.124,red if k else led)
    # Neck and helmet with a separately machined sealing ring around the tinted bowl.
    for z,r,m in [(3.17,1.65,dark),(3.32,1.7,inox),(3.46,1.61,white),(3.56,1.64,red),(3.67,1.59,dark)]:
        tube((0,0,z),(0,0,z+.15),r,m)
    M=M @ Matrix.Translation((.02,0,5.13)) @ axis(-38,'Z').to_4x4() @ axis(-33,'Y').to_4x4()
    ellipse((0,0,0),(1.91,1.86,1.95),plate)
    for x,d,m in [(.36,1.043,edge),(.48,1.034,dark),(.58,1.023,gold),(.703,1.013,glass)]:
        ellipse((x,0,0),(1.85*d,1.76*d,1.65*d),m)
    for s in (-1,1):
        for y,r,m in [(1.77,.67,edge),(1.88,.56,plate),(1.96,.39,inox),(2.06,.3,white)]:
            tube((-.29,s*y,0),(-.29,s*(y+.16),0),r,m)
        box((-.27,s*1.46,1.08),(1.38,.72,.67),plate,.16)
        tube((.36,1.48*s,1.13),(.56,1.48*s,1.13),.265,dark)
        tube((.56,1.48*s,1.13),(.61,1.48*s,1.13),.188,led)
        pipe([(-.41,s*1.95,-.4),(-.67,s*1.67,-1),(-.93,s*.87,-1.53)],.07,dark)
    M=suit.to_4x4()
    # Pressurized suit. Each textile shell has local pleats; rings follow the joints.
    def seg(a,b,r,r1,parts):
        a,b=V(a),V(b)
        tube(a,b,r,white,r1,fold=5)
        for t,w,dr,m in parts:
            rad=r+(r1-r)*t+dr
            tube(a.lerp(b,t-w*.5),a.lerp(b,t+w*.5),rad,m)
    for side in (-1,1):
        s=side
        shoulder=(0,2.01*s,2.48)
        elbow,hand=((2.10,-3.24,.24),(5.02,-3.51,1.89)) if s<0 else ((1.43,3.51,-.21),(4.96,3.87,-.63))
        ellipse(shoulder,(1.12,1,1.05),white)
        seg(shoulder,elbow,.96,.79,[(.25,.18,.11,edge),(.24,.12,.14,plate),(.58,.17,.1,red),(.68,.03,.115,red)])
        ellipse(elbow,(.89,.83,.92),white)
        seg(elbow,hand,.8,.63,[(.55,.25,.11,plate),(.79,.12,.085,dark),(.91,.11,.09,red),(.97,.055,.115,inox)])
        if s<0:
            box((.285,-3.33,1.44),(.72,.13,.73),edge,.06,axis(-35,'Y'))
            for i in range(3):
                box((.18+.105*i,-3.407,1.57-.153*i),(.46,.042,.11),[led,white,red][i],.02,axis(-35,'Y'))
        M=suit.to_4x4() @ Matrix.Translation(hand) @ axis(-31 if s<0 else 16,'Y').to_4x4()
        ellipse((.41,0,0),(.73,.47,.535),white)
        ellipse((.48,.06,.41),(.44,.22,.22),white,axis(-44,'Y'))
        tube((.66,.02,.64),(.96,.07,.79),.172,edge)
        for i in range(4):
            p=V((.81,0,.365-i*.221))
            q=V((1.49-i*.122,.01,.41-i*.26))
            e=V((q.x+.41-.092*i,.07,q.z-.035-.101*i))
            tube(p,q,.156,white,.133)
            ellipse(q,(.142,.142,.142),inox)
            tube(q,e,.135,white,.109)
            ellipse(e,(.114,.115,.115),edge)
        M=suit.to_4x4()
        hip=(0,s*1.06,-1.37)
        knee,ankle=((.97,-1.62,-5.22),(-1.22,-1.67,-9.07)) if s<0 else ((3.83,1.26,-3.68),(4.74,1.36,-7.7))
        seg(hip,knee,.97,.89,[(.16,.1,.118,inox),(.25,.08,.09,white),(.73,.075,.092,edge)])
        mid=V(hip).lerp(V(knee),.47)
        rot=axis(-19 if s<0 else -43,'Y')
        box(mid+V((0,.92*s,0)),(1.32,.53,1.41),white,.156,rot)
        box(mid+V((0,1.24*s,0)),(1.22,.10,.72),plate,.05,rot)
        ellipse(knee,(.952,.899,1.017),edge)
        ellipse(V(knee)+V((.29,0,0)),(.98,1.004,1.016),plate)
        seg(knee,ankle,.9,.735,[(.17,.075,.1,white),(.62,.126,.115,red),(.73,.065,.1,edge),(.79,.08,.11,plate)])
        M=suit.to_4x4() @ Matrix.Translation(ankle) @ axis(23 if s<0 else 8,'Y').to_4x4()
        box((.28,0,-.32),(2.18,1.48,1.36),white,.42)
        box((.58,0,-.53),(2.23,1.5,.9),edge,.3)
        box((.54,0,-.92),(2.48,1.54,.36),dark,.124)
        for j in range(9):
            box((-.53+j*.262,0,-1.10),(.163,1.45,.108),edge)
        M=suit.to_4x4()
    runlight((-9,7,10),10500,(.28,.63,1),6)
    runlight((8,4,7),8200,(.75,.92,1),5,11)
    runlight((4,-8,12),920,(1,.93,.82),7)
    runlight((-7,-7,-7),630,(.28,.45,.75),8)
    runlight((10,-10,-2),390,(.35,.58,1),5,1)
    render('astro')
if target in ('both','astro'):spaceman()


def erratic():
    global M
    R.seed(9151)
    setup()
    basalt=mat('Volcanic glass',(.045,.027,.021),.31,.41,tooth=12)
    silicate=mat('Iron oxide',(.106,.058,.026),.39,.48,tooth=15)
    pyrite=mat('Pyrite',(.45,.205,.06),.26,.71,tooth=10)
    seam=mat('Resin',(.033,.012,.006),.46,.59,tooth=17)
    coal=mat('Auriferous schist',(.042,.039,.031),.52,.35,tooth=15)
    opal=mat('Amber',(.75,.20,.012),.26,.31,.53,tooth=6)
    cooled=mat('Quartz',(.45,.31,.21),.36,.35,tooth=12)
    vein=mat('Thermal seam',(1,.39,.046),.32,.34,3.65)
    stones=[basalt,silicate,pyrite,seam,coal,opal,cooled]
    def mineral():
        return R.choices(stones,[31,26,7,11,20,2,3])[0]
    def crag(a,b,r,base=None,w=1,s=1,count=8,chip=.14,uniform=False):
        a,b=V(a),V(b)
        d=b-a
        if not base:base=mineral()
        twist=R.uniform(-pi,pi)
        v=[]
        rings=[(0,.57*w),(.19,w),(.74,s),(1,.62*s)]
        for t,rw in rings:
            twist+=R.uniform(-.3,.3)
            for i in range(count):
                phi=i*2*pi/count+twist+R.uniform(-.125,.125)
                rad=r*rw*R.uniform(.85,1.13)
                v.append((rad*cos(phi),rad*sin(phi)*.925,(t+R.uniform(-chip,chip))*d.length))
        f=[]
        for i in range(3):
            for j in range(count):
                l=i*count+j;k=i*count+(j+1)%count
                f.extend([(l,k,l+count),(k,k+count,l+count)])
        f.extend([tuple(reversed(range(count))),tuple(range(3*count,4*count))])
        o=mesh('Basalt plates',v,f,base)
        if not uniform:
            for m in (coal,silicate,pyrite,seam):o.data.materials.append(m)
            for p in o.data.polygons:
                p.material_index=R.choices([0,1,2,3,4],[76,8,6,5,5])[0]
        place(o,a,orient(d))
        return o
    def knot(center,r):
        c=V(center)
        v=V((R.uniform(-.4,.4),R.uniform(-.3,.3),1)).normalized()
        crag(c-v*r,c+v*r,r,basalt,.91,.94,10)
        for i in range(12):
            u=V((R.uniform(-1,1),R.uniform(-1,1),R.uniform(-1,1))).normalized()
            crag(c+u*.52*r,c+u*R.uniform(1.04,1.27)*r,r*R.uniform(.17,.4),mineral(),1,.8,6)
    def exo(a,b,r1,r2):
        a,b=V(a),V(b)
        f=(b-a).normalized()
        U=orient(f)
        tube(a,b,.49*r1,opal,.45*r2,n=10)
        # Interlocking angled plates over a dark central tendon.
        for i in range(4):
            t0=i*.25;t1=t0+.25
            rr=r1+(r2-r1)*t0
            crag(a.lerp(b,t0),a.lerp(b,t1),rr*.93,coal,.93,.91,7,.13)
        for j in range(6):
            phi=pi*j/3+R.uniform(-.35,.35)
            u=U@V((cos(phi),sin(phi),0))
            for k in range(2):
                t0=.04+k*.46+R.uniform(-.065,.051)
                t1=t0+R.uniform(.34,.545)
                r=r1+(r2-r1)*t0
                aa=a.lerp(b,t0)+u*.64*r
                bb=a.lerp(b,t1)+u*(r1+(r2-r1)*t1)*.86
                crag(aa,bb,r*R.uniform(.27,.52),mineral(),.94,.72,6)
        for j in range(4):
            phi=pi*j/2
            u=U@V((cos(phi),sin(phi),0))
            c=a.lerp(b,.76)+u*r2*.71
            crag(c,c+u*r2*.67-f*r1*.71,r2*.21,pyrite,1,.16,5)
    # Five offset knees. One claw reaches toward the approaching traveller.
    paths=[
        [(-1.85,-.2,-.03),(-4.87,-.66,.35),(-7.75,-1.52,-1.43),(-9.51,-1.21,-1.44)],
        [(-.84,.6,1.55),(-2.14,1.34,4.10),(-4.71,.79,5.67),(-5.58,-.03,4.30)],
        [(1.27,.24,1.37),(3.28,.09,3.91),(5.72,-1.09,3.18),(6.40,-2.03,1.53)],
        [(1.76,-.45,-.57),(4.62,-1.13,-1.12),(5.98,-.33,-3.72),(5.04,.12,-5.26)],
        [(-.45,-.42,-1.58),(-1.30,-1.58,-4.72),(-3.82,-1.29,-6.31),(-5.43,-1.09,-5.74)]
    ]
    for k,path in enumerate(paths):
        a,b,c,d=(V(x) for x in path)
        u=(d-c).normalized()
        knot(a,.89)
        exo(a,b,.80,.53)
        knot(b,.70)
        exo(b,c,.55,.41)
        knot(c,.54)
        exo(c,d,.41,.34)
        knot(d,.47)
        # Three opposable, tapered talons.
        for j in range(3):
            t=2*pi*j/3+.56*k
            normal=orient(u)@V((cos(t),sin(t),0))
            p=d+normal*.22
            q=d+u*(.74 if j==1 and k==0 else .59)+normal*.56
            e=q+u*(.76 if k==0 else .53)-normal*.195
            crag(p,q,.19,silicate,1,.84,7)
            crag(q-u*.086,e,.145,pyrite,1,.49,6)
            crag(e-u*.15,e+u*.22-normal*.16,.11,cooled,.97,.059,5)
    crag((0,1.8,.18),(0,-1.95,.16),2.14,seam,.91,1,13,.083)
    # Crust, radial flakes and translucent seams. A ring of luminous pits draws the eye.
    for tier in range(5):
        count=[19,20,19,16,12][tier]
        phi0=tier*1.421
        for j in range(count):
            phi=phi0+(j+R.uniform(-.17,.17))*2*pi/count
            angle=2.04-.381*tier+R.uniform(-.14,.14)
            u=V((cos(phi)*sin(angle),cos(angle)*-1,sin(phi)*sin(angle)))
            tangent=V((-sin(phi),0,cos(phi)))
            dist=R.uniform(2.27,2.70)
            v=V((.08,-.03,.11))
            crag(v+u*1.40,v+u*dist+tangent*R.uniform(0,.53),R.uniform(.39,.76),mineral(),1,.87,7,.142)
            for m in range(3):
                k=tangent*R.uniform(-.41,.41)+V((R.uniform(-.18,.18),0,R.uniform(-.26,.26)))
                typ=R.choice([pyrite,basalt,coal,silicate,opal])
                crag(v+u*1.87+k,v+u*(dist+R.uniform(.04,.39))+k+tangent*.29,R.uniform(.07,.23),typ,1,.71,5,.11)
    for j in range(5):
        phi=j*2*pi/5+.71
        u=V((cos(phi),0,sin(phi)))
        pos=V((-.35,-2.716,-.06))
        crag(pos+u*.115,pos+u*1.27,.155,vein,.7,.41,6,.025,True)
        crag(pos+u*.21+V((.13,-.062,.125)),pos+u*1.32+V((0,-.05,0)),.179,basalt,1,.64,8)
    runlight((9,6,8),21700,(1,.51,.129),5,7)
    runlight((-8,6,-2),17300,(1,.42,.072),4,7)
    runlight((-6,-8,8),2410,(1,.76,.47),4)
    runlight((-8,-4,-8),1070,(.69,.47,.26),6)
    runlight((7,-6,-6),1030,(1,.29,.063),5,3)
    render('rock')
if target in ('both','rock'):erratic()

