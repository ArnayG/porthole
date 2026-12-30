"""CPU CAD previews and plate thumbnails. Renders CAD triangles with Mitsuba.
The screen is the local 480×320 Willow artwork. Controls, PCB and cable are
simplified reference geometry. Preview colors are illustrative.
"""
import argparse, json, math, time, tempfile
from pathlib import Path
import numpy as np
import trimesh as tm
import mitsuba as mi
mi.set_variant('scalar_rgb')
T=mi.ScalarTransform4f
V=mi.ScalarTransform3f
ROOT=Path(__file__).resolve().parent
X=[1,0,0]; Z=[0,0,1]
def rgb(x):return dict(type='rgb',value=x)
def matte(c):return dict(type='diffuse',reflectance=rgb(c))
def plastic(c,a=.32):
    return dict(type='roughplastic',distribution='ggx',alpha=a,int_ior=1.465,
                diffuse_reflectance=rgb(c),nonlinear=True)
# Pine green and a contrasting gold highlight for the internal instruction views.
PLA=plastic([.010,.105,.064],.33)
GOLD=plastic([.86,.36,.063],.27)
SPEAKER=plastic([.040,.044,.051],.40)
PCB=plastic([.025,.075,.081],.32)
GLASS=plastic([.010,.016,.021],.16)
DARK=matte([.023,.024,.029])
SILVER=plastic([.45,.46,.49],.24)
BASE=dict(pcb=PCB,glass=GLASS,speaker=SPEAKER,components=DARK,
          reset=matte([.40,.31,.21]),boot=matte([.40,.31,.21]),usb=SILVER)
class Studio:
    def __init__(self,out,folder,ground=True,depth=4,ambient=.30):
        self.d=dict(type='scene',integrator=dict(type='path',max_depth=depth,hide_emitters=not ground),
                    fill=dict(type='constant',radiance=rgb([ambient]*3)))
        self.dir=folder
        self.out=out
        if ground:
            self.d['floor']=dict(type='rectangle',to_world=T().translate([0,0,-.03]).scale([11000,11000,1]),bsdf=matte([.72,.645,.54]))
    def panel(self,name,eye,target,size,c):
        up=[0,0,1] if eye[:2]!=target[:2] else [0,1,0]
        self.d[name]=dict(type='rectangle',to_world=T().look_at(origin=eye,target=target,up=up).scale([*size,1]),
                           emitter=dict(type='area',radiance=rgb(c)))
    def light(self,target=[0,15,39],scale=1.):
        def here(v):return list(np.asarray(target)+np.array(v)*scale)
        if 'floor' in self.d:
            self.panel('left_softbox',here([-135,-70,168]),target,[94*scale,79*scale],[6.80,6.60,6.45])
        else:
            self.panel('left_softbox',here([-115,-96,145]),target,[94*scale,93*scale],[5.10,4.95,4.77])
        self.panel('bounce',here([135,-72,62]),target,[52*scale,110*scale],[1.57,1.91,2.05])
        self.panel('rim',here([42,104,101]),target,[93*scale,41*scale],[4.05,3.84,3.43])
    def shape(self,name,mesh,xform,color):
        cache=self.dir/(name+'.ply')
        mesh.export(cache,include_attributes=False)
        self.d[name]=dict(type='ply',filename=str(cache.resolve()),bsdf=color,face_normals=True,to_world=xform)
    def photo(self,fn,eye,target,up,width,height,view,spp,ortho=False):
        xf=T().look_at(origin=eye,target=target,up=up)
        opts=dict(type='orthographic',to_world=xf.scale([view*.5,view*.5,1])) if ortho else dict(type='perspective',to_world=xf,fov=view,fov_axis='x')
        self.d['sensor']={**opts,'sampler':dict(type='independent',sample_count=spp),
            'film':dict(type='hdrfilm',width=width,height=height,pixel_format='rgba',
                        rfilter=dict(type='gaussian',stddev=.50))}
        now=time.monotonic()
        scene=mi.load_dict(self.d)
        a=mi.render(scene,seed=521)
        bmp=mi.Bitmap(a).convert(mi.Bitmap.PixelFormat.RGBA,mi.Struct.Type.UInt8,True)
        bmp.write(str(self.out/fn))
        print(fn,width,height,spp,round(time.monotonic()-now,2),'s',flush=True)

def plate(root,i,out,temp,spp):
    report=json.loads((root/'checks/geometry.json').read_text())
    layout=report['test_3MF' if i==1 else '3MF']['layout']
    s=Studio(out,temp,False,3,.62)
    for name,part in layout.items():
        k=part['source']
        mesh=tm.load_mesh(root/('fit'if k.startswith('Test_')else 'print')/(k+'.stl'))
        x,y=np.round(np.mean(part['bounds_xy_mm'],axis=0),3)
        xf=T().translate([x,y,0]).rotate(Z,part['angle'])
        s.shape(name,mesh,xf,PLA)
    t=[128,128,8]
    s.light(t,1.72)
    eye=[128,-47,495]
    for w,tag in [(512,''),(128,'_small')]:
        s.photo(f'plate_{i}{tag}.png',eye,t,[0,1,0],w,w,245,spp,True)

def screen(s,p,frame):
    w,h=p['active']
    xf=frame @ T().translate([p['display'],0,p['glass_z']-.018]).rotate(X,180).scale([w/2,h/2,1])
    tex=dict(type='bitmap',filename=str(ROOT/'art/Willow.png'),filter_type='bilinear',
          to_uv=V().translate([0,1]).scale([1,-1]),wrap_mode='clamp')
    s.d['display']=dict(type='rectangle',to_world=xf,bsdf=matte([.015]*3),
                         emitter=dict(type='area',radiance=tex))

def desk(src,out,temp,view,w,spp):
    p=json.loads((src/'model.json').read_text())
    desk=T().translate([0,0,p['floor']*math.cos(math.radians(p['lean']))]).rotate(X,-90-p['lean'])
    s=Studio(out,temp,ground=True,ambient=.39)
    s.light()
    for path in sorted(src.glob('*.stl')):
        k=path.stem
        s.shape(k,tm.load_mesh(path),desk,BASE.get(k,PLA))
    screen(s,p,desk)
    if view=='Willow':
        s.photo('Willow.png',[-129,-228,124],[0,14,40],[0,0,1],w,round(w*.71),31.8,spp)
    if view=='Back':
        s.photo('Back.png',[130,242,119],[0,19,40],[0,0,1],w,round(w*.71),32,spp)

def detail(src,out,temp,view,w,spp):
    """Illustrations in the board frame. Amber flags removable components."""
    p=json.loads((src/'model.json').read_text())
    s=Studio(out,temp,False,5,.46)
    aux=src.parent/'auxiliary'
    base=T().translate([0,0,p['depth']]).rotate(X,180)
    def add(k,material=None,pose=None,folder=None,alias=None):
        s.shape(alias or k,tm.load_mesh((folder or src)/(k+'.stl')),pose if pose is not None else base,material or BASE.get(k,PLA))
    def block(k,center,size,color,pose=None):
        s.shape(k,tm.creation.box(size), (pose if pose is not None else base)@T().translate(center),color)
    def tube(k,pts,r,mat):
        from scipy.interpolate import CubicSpline
        l=np.r_[0.,np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))]
        q=CubicSpline(l,np.array(pts))(np.linspace(0,l[-1],70))
        pieces=[tm.creation.cylinder(radius=r,segment=np.array([a,b]),sections=12)for a,b in zip(q,q[1:])]
        pieces.extend(tm.creation.icosphere(subdivisions=1,radius=r).apply_translation(a) for a in q[1:-1:2])
        s.shape(k,tm.util.concatenate(pieces),base,mat)
    def wire(plug):
        x,y=p['speaker_xy'];x-=p['speaker_w']/2
        for off,k,mat in [(-.60,'lead_black',matte([.012,.012,.01])),(.60,'lead_red',plastic([.69,.046,.02]))]:
            route=[[x+.4,y+off,26.3],[x-3.4,y+off,26.3],[x-5.75+off,y+2.65,24.],
                 [x-6.5+off,6,19.8],[x-6.55+off,14,17.8],[x-5.8+off,22,17.4],
                 [x-4.75+off,27.6,17.8],[x-2.65+off,30.1,17.8]]
            if not plug:route=route[:-3]
            tube(k,route,.55,mat)
        if plug:
            block('lead_plug',[-26.4,29.0,15.8],[6.5,4.4,4.4],plastic([.83,.77,.67]))
            block('lead_tab',[-26.4,29.3,13.5],[3.1,2.6,.4],matte([.62,.58,.5]))
    def board():
        for k in ('pcb','glass','usb','components','boot','reset'):add(k)
        block('panel',[p['display'],0,p['glass_z']-.025],[*p['active'],.040],plastic([.038,.049,.054],.21))
        # Annular silkscreen rings identify mounting points in the mock-up.
        for idx,(x,y) in enumerate(p['mounts']):
            ring=tm.creation.annulus(r_min=2.60,r_max=2.85,height=.03)
            s.shape('mount'+str(idx),ring,base@T().translate([x,y,p['parts_z']-p['pcb_t']-.02]),matte([.8,.73,.54]))
        ring=tm.creation.annulus(r_min=.94,r_max=1.18,height=.025)
        s.shape('mic',ring,base@T().translate([*p['mic'],p['parts_z']-p['pcb_t']-.02]),matte([.96,.87,.58]))
    eye=[0,-137,342];aim=[0,0,12];up=[0,0,1];span=137;ratio=.716
    if view=='Fit':
        add('Test_cradle',folder=aux)
        add('Test_lid',plastic([.75,.54,.20]),folder=aux)
        add('03_Key_bottom',GOLD)
        add('03_Key_top',GOLD)
        add('04_Speaker_spring',GOLD)
        add('speaker')
        wire(False)
        eye=[0,-144,312];aim=[0,1,11];span=129;ratio=.67
    elif view=='Gauge':
        add('Test_USB_back',folder=aux);add('Test_USB_face',GOLD,folder=aux)
        board()
        block('plug_body',[-72,0,p['usb_z']],[19,13.5,7.5],plastic([.76,.70,.62]))
        block('plug_stem',[-59,0,p['usb_z']],[7.2,8.2,2.40],SILVER)
        tube('cord',[[-80.4,0,p['usb_z']],[-90.,0,p['usb_z']],[-142.,8,p['usb_z']]],1.75,matte([.14,.13,.13]))
        eye=[-160,-86,165];aim=[-52,0,22];span=108;ratio=.72
    elif view in ('Inside','Board','Slide'):
        add('02_Back');add('speaker');wire(True)
        add('04_Speaker_spring',GOLD)
        if view!='Inside':board()
        if view=='Slide':
            add('01_Front');add('03_Key_bottom',GOLD,T().translate([41,0,0])@base)
            eye=[102,-204,300];aim=[11,-3,15];span=184;ratio=.794
    elif view=='Keys':
        add('key',GOLD,T().rotate(X,-90).translate([0,0,-26.4]),aux)
        add('pick',PLA,T().translate([7,-18,0]),aux)
        eye=[0,-103,317];aim=[0,-8,0];span=121;ratio=.305
    elif view=='Release':
        add('02_Back');add('01_Front');add('03_Key_top',GOLD);add('03_Key_bottom',GOLD)
        board()
        # Blunt tip is against the key. The tool travels 9 to 10 mm farther.
        add('pick',GOLD,base@T().translate([-52.-17.5,-p['rail_y'],p['rail_z']+1.24-.96]),aux)
        eye=[-156,-42,152];aim=[-17,0,19];span=163;ratio=.72;up=[0,1,0]
    elif view=='Cabinet':
        add('01_Front')
        aim=[0,-2,36];eye=[0,-2,350];up=[0,1,0];span=118.4;ratio=85.6/118.4
    else:raise ValueError(view)
    s.light(aim,1.04)
    s.photo(view+'.png',eye,aim,up,w,round(w*ratio),span,spp,True)



def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',default=Path('build'),type=Path)
    parser.add_argument('--scene',default=Path('scene'),type=Path)
    parser.add_argument('--out',default=Path('build/preview'),type=Path)
    parser.add_argument('--spp',default=16,type=int)
    parser.add_argument('--width',default=1120,type=int)
    parser.add_argument('views',nargs='*',default=['Willow','Back','plates'])
    a=parser.parse_args()
    a.out.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        for v in a.views:
            if v=='plates':
                for i in (1,2):plate(a.root,i,a.out,Path(td),a.spp)
            elif v in ('Willow','Back'):desk(a.scene,a.out,Path(td),v,a.width,a.spp)
            else:detail(a.scene,a.out,Path(td),v,a.width,a.spp)

if __name__=='__main__':main()

