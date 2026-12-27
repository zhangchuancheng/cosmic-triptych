"""Render a pair of suspended point clouds in Cycles. Run in Blender background mode."""
from pathlib import Path
import os,sys,math,bpy,numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent))
import echo
from echo import work
W,D,S=sys.argv[sys.argv.index('--')+1:]
W=int(W)
D=float(D)
S=int(S)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.render.engine='CYCLES'
sc.cycles.samples=S
sc.cycles.use_denoising=False
sc.cycles.use_adaptive_sampling=False
sc.cycles.max_bounces=0
sc.cycles.use_light_tree=False
sc.render.resolution_x=W
sc.render.resolution_y=W*3//2
sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG'
sc.render.image_settings.color_mode='RGB'
sc.render.image_settings.color_depth='8'
sc.render.filepath=str(work/f'echo{W}.png')
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - Medium High Contrast'
sc.view_settings.exposure=0
def gpu():
    c=bpy.context.preferences.addons['cycles'].preferences
    c.compute_device_type='OPTIX'
    c.refresh_devices()
    for d in c.devices:
        d.use=(d.type=='OPTIX')
        if d.use: print('Renderer',d.name,flush=True)
    if any(d.use for d in c.devices):sc.cycles.device='GPU'
gpu()
world=bpy.data.worlds.new('Deep')
sc.world=world
world.use_nodes=True
world.node_tree.nodes['Background'].inputs[0].default_value=(.004,.006,.011,1)
world.node_tree.nodes['Background'].inputs[1].default_value=1.
def obj(name,data):
    o=bpy.data.objects.new(name,data)
    sc.collection.objects.link(o)
    return o
cam=bpy.data.cameras.new('Print')
cam.type='ORTHO'
cam.ortho_scale=1.5
cam.clip_start=.005
cam.clip_end=8
sc.camera=obj('Print',cam)
sc.camera.location=(0,0,2)
def particle_material(side):
    mat=bpy.data.materials.new('Amber' if side>0 else 'Cobalt')
    mat.use_nodes=True
    nt=mat.node_tree
    nt.nodes.clear()
    def new(key,x,y):
        v=nt.nodes.new('ShaderNode'+key)
        v.location=(x,y)
        return v
    def link(a,b):
        nt.links.new(a,b)
    a=new('Attribute',-940,250)
    a.attribute_name='Pressure'
    ramp=new('ValToRGB',-640,300)
    cr=ramp.color_ramp
    cr.interpolation='EASE'
    if side>0:
        c=[(.008,.001,.0004),(.155,.019,.011),(.86,.176,.031),(1.94,.74,.171),(3.,1.92,.86),(6,4.1,2.23)]
    else:
        c=[(.001,.0019,.021),(.005,.044,.167),(.009,.325,.61),(.047,.936,1.42),(.82,2.2,2.65),(3.,5.,6.4)]
    cr.elements[0].color=(*c[0],1)
    cr.elements[1].color=(*c[-1],1)
    for z,cv in zip([.166,.327,.52,.76],c[1:-1]):
        cr.elements.new(z).color=(*cv,1.)
    link(a.outputs['Fac'],ramp.inputs[0])
    geo=new('NewGeometry',-940,-10)
    dot=new('VectorMath',-640,-10)
    dot.operation='DOT_PRODUCT'
    dot.inputs[1].default_value=(-.67,.60,.435)
    link(geo.outputs['Normal'],dot.inputs[0])
    def op(tp,input1,input2,x,y):
        node=new('Math',x,y)
        node.operation=tp
        for i,val in enumerate([input1,input2]):
            if isinstance(val,(float,int)):node.inputs[i].default_value=val
            else:link(val,node.inputs[i])
        return node.outputs[0]
    direct=op('MAXIMUM',dot.outputs['Value'],0.,-460,-210)
    spec=op('POWER',direct,16.,-253,-270)
    shine=op('MULTIPLY',spec,3.85,-64,-271)
    shade=op('ADD',direct,.097,-213,-36)
    glint=op('ADD',shine,shade,162,-34)
    emit=new('Emission',414,150)
    link(ramp.outputs[0],emit.inputs[0])
    link(glint,emit.inputs[1])
    out=new('OutputMaterial',685,150)
    link(emit.outputs[0],out.inputs['Surface'])
    return mat
for sign in (1,-1):
    data=echo.points(sign,D)
    p=bpy.data.pointclouds.new('Voice')
    p.resize(len(data))
    print('Spheres',sign,len(data),flush=True)
    p.attributes['position'].data.foreach_set('vector',np.ascontiguousarray(data[:,:3]).ravel())
    p.attributes.new('radius','FLOAT','POINT').data.foreach_set('value',np.ascontiguousarray(data[:,3]))
    v=data[:,4]
    light=(1.-np.exp(-v*.607)).astype('f')
    p.attributes.new('Pressure','FLOAT','POINT').data.foreach_set('value',light)
    obj('Ripples',p)
    p.materials.append(particle_material(sign))
    del data,light,v
bpy.ops.render.render(write_still=True)
