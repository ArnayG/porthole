"""Render the actual assembly from build.py --scene. Run with Blender bpy 4.5."""
import json
from pathlib import Path
from math import radians, sin, cos, pi
import sys
import bpy
from mathutils import Vector, Matrix


from paths import BASE, ART
src=BASE/'scene'
cfg=json.loads((src/'model.json').read_text())
out=BASE/'renders'
out.mkdir(exist_ok=True)
view=sys.argv[1] if len(sys.argv)>1 else 'Pine'
size=int(sys.argv[2]) if len(sys.argv)>2 else 840
samples=int(sys.argv[3]) if len(sys.argv)>3 else 16
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=samples
scene.cycles.use_denoising=True
scene.cycles.use_adaptive_sampling=True
scene.cycles.adaptive_threshold=.013
scene.cycles.max_bounces=7
scene.cycles.diffuse_bounces=4
scene.cycles.glossy_bounces=4
scene.cycles.sample_clamp_indirect=4
scene.cycles.seed=17
scene.render.resolution_percentage=100
scene.render.resolution_x=size
scene.render.resolution_y=round(size*.74)
scene.render.image_settings.file_format='PNG'
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.05
scene.render.film_transparent=False
scene.render.threads_mode='FIXED'
scene.render.threads=6
scene.world=bpy.data.worlds.new('Studio')
scene.world.use_nodes=True
world=scene.world.node_tree.nodes['Background']
world.inputs['Color'].default_value=(.77,.84,.96,1)
world.inputs['Strength'].default_value=.28
mm=.01

tilt=cfg["lean"]
rot=Matrix.Rotation(radians(-90.-tilt),4,"X")
frame=Matrix.Translation((0,-cfg["depth"]/200,cfg["floor"]*cos(radians(tilt))*mm))@rot@Matrix.Scale(mm,4)

def make_mat(name,col,rough=.4,metal=.0,grain=False):
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    n=mat.node_tree.nodes
    l=mat.node_tree.links
    bs=n['Principled BSDF']
    bs.inputs['Base Color'].default_value=(*col,1)
    bs.inputs['Roughness'].default_value=rough
    bs.inputs['Metallic'].default_value=metal
    if grain:
        # Subtle pebbled plate texture and layer lines normal to the build axis.
        tc=n.new('ShaderNodeTexCoord')
        xyz=n.new('ShaderNodeSeparateXYZ')
        l.new(tc.outputs['Object'],xyz.inputs[0])
        noise=n.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value=7.0
        noise.inputs['Detail'].default_value=2.
        l.new(tc.outputs['Object'],noise.inputs['Vector'])
        freq=n.new('ShaderNodeMath');freq.operation='MULTIPLY';freq.inputs[1].default_value=2*pi/.24
        l.new(xyz.outputs['Z'],freq.inputs[0])
        wave=n.new('ShaderNodeMath');wave.operation='SINE'
        l.new(freq.outputs[0],wave.inputs[0])
        mix=n.new('ShaderNodeMath');mix.operation='MULTIPLY_ADD';mix.inputs[1].default_value=.15
        l.new(wave.outputs[0],mix.inputs[0]);l.new(noise.outputs[0],mix.inputs[2])
        bump=n.new('ShaderNodeBump')
        bump.inputs['Distance'].default_value=.0004
        bump.inputs['Strength'].default_value= .34
        l.new(mix.outputs[0],bump.inputs['Height'])
        l.new(bump.outputs[0],bs.inputs['Normal'])
        bs.inputs['Coat Weight'].default_value=.15
        bs.inputs['Coat Roughness'].default_value=.32
    return mat


# Convert Pine Green, sRGB #034638, to linear RGB for the shader.
case=make_mat("Pine green PETG",(.00091,.06125,.03955),.39,0,True)
spring=make_mat('Printed spring and keys',(.0013,.073,.046),.42,0.,True)
dark=make_mat('Black oxide',(.018,.022,.027),.3,.5)
glass=make_mat('Gasket',(.003,.007,.014),.195,.06)
board=make_mat('Board',(.008,.011,.016),.4)
speaker=make_mat('Speaker',(.005,.006,.008),.61)
ground=make_mat('Warm paper',(.54,.484,.397),.80)
ivory=make_mat('Socket',(.69,.66,.60),.48)
silver=make_mat('Nickel',(.54,.57,.61),.29,.8)
led=make_mat('Panel',(.004,.005,.006),.215)
bs=led.node_tree.nodes['Principled BSDF']
tex=led.node_tree.nodes.new('ShaderNodeTexImage')
tex.image=bpy.data.images.load(str(ART/('flight.png' if view=='Flying' else 'orbit.png')))
tex.interpolation='Linear'
led.node_tree.links.new(tex.outputs[0],bs.inputs['Emission Color'])
bs.inputs['Emission Strength'].default_value=1.4
bs.inputs['Specular IOR Level'].default_value=.14

ground.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value=0.
def place(obj,name,mat,move=(0,0,0),local=None):
    obj.name=name
    obj.data.materials.append(mat)
    obj.matrix_world=frame@Matrix.Translation(move)@(local if local is not None else Matrix.Identity(4))
    return obj

def load(path,mat,move=(0,0,0)):
    bpy.ops.wm.stl_import(filepath=str(path),use_mesh_validate=True)
    ob=bpy.context.object
    ob=place(ob,path.stem,mat,move)
    ob.data.set_sharp_from_angle(angle=radians(32))
    ob.data.polygons.foreach_set('use_smooth',[True]*len(ob.data.polygons))
    wn=ob.modifiers.new('Weighted normals','WEIGHTED_NORMAL')
    wn.keep_sharp=True
    wn.weight=60
    return ob

def cube(name,dims,loc,mat,move=(0,0,0),bevel=0):
    bpy.ops.mesh.primitive_cube_add(size=1)
    obj=bpy.context.object
    for v in obj.data.vertices:
        v.co.x*=dims[0];v.co.y*=dims[1];v.co.z*=dims[2]
    if bevel:
        m=obj.modifiers.new('Rounded edges','BEVEL');m.width=bevel;m.segments=4
    return place(obj,name,mat,move,Matrix.Translation(loc))

def panel(move):
    mesh=bpy.data.meshes.new('LCD pixels')
    w,h=[i/2 for i in cfg["active"]]
    mesh.from_pydata([(-w,-h,0),(-w,h,0),(w,h,0),(w,-h,0)],[],[(0,1,2,3)])
    uv=mesh.uv_layers.new()
    for i,pt in enumerate([(0,1),(0,0),(1,0),(1,1)]):uv.data[i].uv=pt
    ob=bpy.data.objects.new('Display',mesh)
    bpy.context.collection.objects.link(ob)
    place(ob,'Porthole',led,move,Matrix.Translation((cfg["display"],0,cfg["glass_z"]-.023)))

red=make_mat('Insulation, red',(.35,.012,.008),.36)
cord=make_mat('Cable',(.028,.035,.043),.52)
pcb=make_mat('Black PCB',(.011,.022,.029),.33)
def wire(name,coords,r,mat):
    arc=bpy.data.curves.new(name,'CURVE')
    arc.dimensions='3D'
    arc.resolution_u=20
    arc.bevel_depth=r
    arc.bevel_resolution=6
    arc.use_fill_caps=True
    spl=arc.splines.new('BEZIER')
    spl.bezier_points.add(len(coords)-1)
    for q,pt in zip(spl.bezier_points,coords):
        q.co=pt;q.handle_left_type='AUTO';q.handle_right_type='AUTO'
    o=bpy.data.objects.new(name,arc)
    bpy.context.collection.objects.link(o)
    place(o,name,mat)

# Front-normal assembly coordinates are X right, Y down, Z toward the rear.
# Flat scenes rest on the back. The wire and SMD detail are illustrative.
aux=src.parent/'auxiliary'
detail=src.parent/'details'
chip=make_mat("Silicon",(.032,.035,.039),.54)
trace=make_mat("Antenna",(.033,.053,.060),.42)
gold=make_mat("Contacts",(.68,.35,.114),.33,.8)
flex=make_mat("Polyimide",(.58,.19,.029),.34,.37)
flat=Matrix.Scale(mm,4)@Matrix.Translation((0,0,cfg["depth"]))@Matrix.Rotation(radians(180),4,"X")
top=0
skin=view=="Cabinet"
if skin:
    # The web overlay uses a 116 x 84 mm grid. Leave its own glass black
    # behind the live pixels and the region outside the case transparent.
    frame=Matrix.Translation((0,-.18,.43))@Matrix.Rotation(radians(-90),4,"X")@Matrix.Scale(mm,4)
    scene.render.resolution_y=round(size*84/116)
    scene.render.film_transparent=True
    scene.render.image_settings.file_format="WEBP"
    scene.render.image_settings.quality=96
    scene.render.image_settings.color_mode="RGBA"

def body(n,offset=(0,0,0)):
    k=n+'.stl'
    obj=src/k if (src/k).exists() else aux/k
    mat=case if n.startswith(('01','02','Test')) else spring
    load(obj,mat,offset)


def module(offset=(0,0,0),screen=True):
    for k,mat in [('pcb',pcb),('usb',silver),('boot',ivory),('reset',ivory),('glass',glass)]:
        load(src/(k+'.stl'),mat,offset)
    for path in sorted(detail.glob("*.stl")):
        name=path.stem.split("_")[0]
        if name=="plug" and view!="Port":continue
        mat={"black":board,"chip":chip,"ivory":ivory,"metal":silver,
             "plastic":board,"graphite":trace,"orange":flex,"gold":gold,
             "dark":dark,"plug":cord}[name]
        load(path,mat,offset)
    if screen and not skin and view not in ("Slide","Access","Board","Inside"): panel(offset)


def audio(show_wire=True):
    load(src/"speaker.stl",speaker)
    if show_wire:
        a,b=cfg["speaker_xy"]
        for sign,mat in [(-1,red),(1,cord)]:
            wire("Speaker wire",[(a-19.,b+sign*.67,26.),(a-24.,b+sign*.62,26.),
                    (a-27.+sign*.6,b+5.,24.),(a-27.+sign*.7,20.,21.),
                    (a-26.+sign*.8,23.,18.),(a-23.+sign*.75,26.,18.)],.48,mat)
        cube("Plug",(5.1,4.,3.3),(a-23.,27.3,16.8),ivory,bevel=.2)


def rails(distance=0.):
    for i,name in enumerate(['03_Key_top','03_Key_bottom']):
        body(name,(distance if i==0 else 0.,0,0))


def prep_back():
    body('02_Back')
    audio()
    body('leaf')


if view=="Inside":
    top=2.60
    scene.render.resolution_y=round(size*.445)
    frame=Matrix.Translation((-.605,0,0))@flat
    prep_back()
    frame=Matrix.Translation((.605,0,0))@flat
    body('02_Back')
    audio()
    body('leaf')
    module((0,0,.32))
elif view in ("Spring","Board"):
    top=1.30
    frame=flat
    prep_back()
    if view=="Board":module((0,0,.32))
elif view=="Keys":
    # True side profiles in the same direction as a screen-up assembly.
    top=1.28
    scene.render.resolution_y=round(size*.50)
    frame=(Matrix.Translation((0,.45,.0168))@Matrix.Scale(mm,4)@
           Matrix.Rotation(radians(90),4,"X"))
    body('key',(-1.45,0,0))
    frame=(Matrix.Translation((0,.151,.0312))@Matrix.Scale(mm,4)@
           Matrix.Rotation(radians(90),4,"X")@Matrix.Rotation(radians(90),4,"Z"))
    body('leaf',(3.6,0,0))
    frame=Matrix.Scale(mm,4)
    body('pick',(10,-23,0))
elif view=="Fit":
    top=1.94
    scene.render.resolution_y=round(size*.635)
    frame=Matrix.Translation((-.24,.054,-.0048))@flat
    body('Test_cradle')
    body('Test_lid')
    audio(False)
    body('04_Speaker_spring')
    rails()
    frame=Matrix.Translation((.965,0.,0))@Matrix.Scale(mm,4)
    body('Test_USB_face')
    frame=Matrix.Translation((1.175,0,.1872))@Matrix.Scale(mm,4)@Matrix.Rotation(radians(180),4,'X')
    body('Test_USB_back')
    frame=Matrix.Scale(mm,4)
    body('pick',(59,-51,0))
elif view in ("Slide","Access"):
    frame=flat
    body('01_Front')
    body('02_Back')
    module()
    audio(False)
    body('04_Speaker_spring')
    if view=="Slide":
        body('key',(31.,-cfg["rail_y"],0))
        body('03_Key_bottom')
    else:
        body("03_Key_top",(5.1,0,0))
        body("03_Key_bottom")
        body('pick',(-64.4,-cfg["rail_y"],cfg["rail_z"]+.28))
elif view=="Exploded":
    scene.render.resolution_y=round(size*1.22)
    frame=flat
    body('02_Back')
    load(src/'speaker.stl',speaker,(0,0,-19))
    body('leaf',(0,0,-53.))
    module((0,0,-76.))
    body('01_Front',(0,0,-129.))
    for y in cfg['rail_y'],-cfg['rail_y']:
        body('key',(0,y*2.04,-28.))
else:
    body('01_Front')
    body('02_Back')
    rails()
    body('04_Speaker_spring')
    module()
    audio(False)
    if view=="Port":
        ux=cfg["usb_x"]-24.4
        uz=cfg["usb_z"]
        wire("USB lead",[(ux,0,uz),(ux-9.,0,uz),(ux-30.,1.,uz+6.),
                         (ux-41.,4.,uz+16.),(ux-85.,8.,uz+53.)],1.84,cord)

bpy.ops.mesh.primitive_plane_add(size=160,location=(0,0,-.00001))
bpy.context.object.data.materials.append(ground)
if top: bpy.context.object.location.z=-.002
if skin: bpy.context.object.hide_render=True
def light(name,loc,power,size,col,target=(0,0,.37),width=None):
    lamp=bpy.data.lights.new(name,'AREA')
    lamp.energy=power
    lamp.color=col
    lamp.shape='RECTANGLE' if width is not None else 'DISK'
    lamp.size=size
    if width is not None:lamp.size_y=width
    ob=bpy.data.objects.new(name,lamp);bpy.context.collection.objects.link(ob)
    ob.location=loc;ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()
    return ob
light('Window',(-2.3,-2.15,3.6),178,2.3,(1.,.88,.76),width=1.35)
light('Rim',(1.2,.95,3.2),157,1.9,(.81,.90,1),width=.8)
if view=='Rear':
    light('Soft fill',(2.75,-2.7,3.8),73,1.75,(.83,.92,1),width=2.3)
else:
    light('Soft fill',(2.75,-2.7,1.3),70,1.5,(.83,.92,1),width=2.7)
light('Edge',(-2.35,1.3,2.55),93,1.45,(1,.80,.60),width=.39)
camera=bpy.data.cameras.new('Product camera')
eye=bpy.data.objects.new('Camera',camera);bpy.context.collection.objects.link(eye)
scene.camera=eye
views={
    "Cabinet":((0,-3.7,.41),(0,0,.41),85),
    "Pine":((-1.6,-3.48,1.56),(0,-.025,.399),86),
    "Flying":((1.15,-3.61,1.27),(0,-.035,.40),88),
    "Rear":((-2.05,3.35,1.57),(0,.02,.402),86),
    "Inside":((0,-.003,3.9),(0,0,.13),85),
    "Port":((-2.57,-1.09,1.21),(-.57,-.048,.43),91),
    "Keys":((0,-.001,4),(0,0,.1),80),
    "Spring":((0,-.001,4),(0,0,.1),80),
    "Board":((0,-.001,4),(0,0,.1),80),
    "Fit":((0,-.001,4),(0,0,.1),80),
    "Slide":((2.1,-2.75,3.4),(.135,0,.22),78),
    "Access":((-2.,-2.35,3.4),(-.15,.04,.21),80),
    "Exploded":((2.25,-3.1,3.3),(0,0,.85),70),
}
pos,tgt,foc=views[view]
eye.location=pos
eye.rotation_euler=(Vector(tgt)-eye.location).to_track_quat('-Z','Y').to_euler()
camera.lens=foc
if skin:
    camera.type='ORTHO'
    camera.ortho_scale=1.16
elif top:
    camera.type='ORTHO'
    camera.ortho_scale=top
elif view in ('Access','Slide'):
    camera.type='ORTHO'
    camera.ortho_scale=1.87
scene.render.filepath=str(out/(view+('.webp' if skin else '.png')))
if "guide" in sys.argv[4:]:
    scene.render.image_settings.file_format="JPEG"
    scene.render.image_settings.quality=96
    scene.render.filepath=str(out/(view+".jpg"))
bpy.ops.render.render(write_still=True)
