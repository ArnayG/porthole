"""Porthole Pine. Dimensions in mm. X points right, Y down, Z rear from the front face.
All solids are in assembly coordinates. The print orientations are set in build.py.
"""
from __future__ import annotations
from dataclasses import dataclass
from math import radians, tan, cos
import cadquery as cq


@dataclass(frozen=True)
class Spec:
    # Mechanical measurements from LCDwiki ES3C35P V1.0. USB-C on the left.
    pcb_w: float = 101.5
    pcb_h: float = 54.5
    pcb_t: float = 1.6
    board_x: float = -3.10
    hole_pitch: tuple = (94.5,47.9)
    hole: float = 3.20
    glass: float = 4.20
    glass_w: float = 83.0
    glass_gap: float = 0.60
    active: tuple = (73.44,48.96)
    display_inset: float = 11.40
    boot_offset: float = -13.70
    reset_offset: float = 13.73
    chip_height: float = 4.70
    # Provisional values to verify with the kit and coupon.
    speaker_w: float = 40.5
    speaker_h: float = 28.5
    speaker_t: float = 10.
    side_gap: float = 0.90
    speaker_xy: tuple = (-3.6,-1.6)
    air_gap: float = 1.44
    foam: float = 1.20
    usb_offset: float = 1.65
    pilot: float = 2.20
    # The outer shells print face down. All front details are recessed.
    width: float = 114.0
    height: float = 76.8
    depth: float = 36.0
    radius: float = 11.5
    wall: float = 2.10
    face: float = 2.64
    back: float = 2.40
    seam: float = 16.80
    clearance: float = 3.20
    grille_width: float = 2.60
    bar: float = 2.64
    lean: float = 4.5
    toe: float = 4.6
    usb_w: float = 18.4
    usb_front_gap: float = 5.95
    window_margin: float = 1.62

    @property
    def left(self): return self.board_x-self.pcb_w/2
    @property
    def right(self): return self.board_x+self.pcb_w/2
    @property
    def display(self): return self.right-self.display_inset-self.active[0]/2
    @property
    def pcb_z(self): return self.face+self.glass_gap+self.glass
    @property
    def parts_z(self): return self.pcb_z+self.pcb_t
    @property
    def usb_z(self): return self.parts_z+self.usb_offset
    @property
    def mic(self): return self.right-3.94,self.pcb_h/2-9.82
    @property
    def socket(self): return self.right-74.39,self.pcb_h/2
    @property
    def buttons(self): return [(self.left+3.26,y) for y in (self.boot_offset,self.reset_offset)]
    @property
    def mounts(self):
        return [(self.board_x+i*self.hole_pitch[0]/2,j*self.hole_pitch[1]/2)
                for i in (-1,1) for j in (-1,1)]
    @property
    def locks(self):
        return [(sx*36.6,sy*32.1) for sx in (-1,1) for sy in (-1,1)]
    @property
    def inner(self): return self.depth-self.back
    @property
    def mouth(self): return self.inner-self.air_gap
    @property
    def bay(self): return self.speaker_w+2*self.side_gap,self.speaker_h+2*self.side_gap
    @property
    def grille_ys(self):
        # Keep at least 1.40 mm between slots when sizing for a shorter speaker.
        span=self.speaker_h-7.50
        n=min(6,1+int(span/(self.grille_width+1.40)))
        pitch=min(4.20,span/(n-1))
        return [self.speaker_xy[1]+(i-(n-1)/2)*pitch for i in range(n)]
    @property
    def seat(self): return self.mouth-self.speaker_t-self.foam
    @property
    def bar_mounts(self):
        x,y=self.speaker_xy
        return [(x,y+i*(self.bay[1]/2+5.2)) for i in (-1,1)]
    @property
    def floor(self): return self.height/2+self.toe


P=Spec()
O=(0,0,0)
X=(1,0,0)
Y=(0,1,0)


def box(x,y,w,h,a,b):
    return cq.Solid.makeBox(w,h,b-a,(x-w/2,y-h/2,a))


def cylinder(x,y,d,a,b):
    return cq.Solid.makeCylinder(d*.5,b-a,(x,y,a))


def cone(x,y,d1,d2,a,b):
    return cq.Solid.makeCone(d1/2,d2/2,b-a,(x,y,a))


def fillet(obj,r,selector):
    return cq.Workplane("XY").newObject([obj]).edges(selector).fillet(r).val()


def rect(x,y,w,h,r,a,b):
    return fillet(box(x,y,w,h,a,b),r,"|Z")


def loft(x,y,sections):
    wires=[]
    for z,w,h,r in sections:
        profile=rect(x,y,w,h,r,z,z+1)
        wires.append(cq.Workplane("XY").newObject([profile]).faces("<Z").val().outerWire())
    return cq.Solid.makeLoft(wires,ruled=True)


def slot(x,y,length,width,angle,a,b):
    return cq.Workplane("XY",origin=(x,y,a)).slot2D(length,width,angle).extrude(b-a).val()


def union(root,*others): return root.fuse(*others).clean()
def cut(root,*others): return root.cut(*others).clean()


def at_desk(obj,p=P):
    return obj.rotate(O,X,-90.-p.lean).translate((0,0,p.floor*cos(radians(p.lean))))


def print_pose(body,reverse=False):
    if reverse: body=body.rotate(O,X,180)
    bb=body.BoundingBox()
    return body.translate((-bb.center.x,-bb.center.y,-bb.zmin))


def skate(p,x,front):
    # Built-in skids. The sloping sole lies flat with the cabinet tipped back.
    # The leading face of each foot grows self-supported at less than 45 degrees.
    b=p.height/2
    floor=lambda z:p.floor-z*tan(radians(p.lean))
    if front:
        profile=[(2.5,b-1.90),(2.5,b-.1),(7.15,floor(7.15)),
                 (p.seam,floor(p.seam)),(p.seam,b-1.90)]
    else:
        profile=[(p.seam,b-1.90),(p.seam,floor(p.seam)),
                 (p.depth,floor(p.depth)),(p.depth,b-1.90)]
    s=(cq.Workplane("YZ",origin=(x-6.3,0,0)).polyline([(y,z) for z,y in profile])
       .close().extrude(12.6).val())
    if front:
        s=s.fillet(1.05,[e for e in s.Edges() if e.BoundingBox().xlen>12
                         and abs(e.Center().z-7.15)<.01])
    # Keep the joint flat. Only round the two outer sole edges.
    selection=[e for e in s.Edges() if e.BoundingBox().zlen>7 and e.Center().y>b+1.2]
    return s.fillet(.65,selection)


def case(p,front):
    if front:
        profile=[(0,1.92),(1.32,.60),(2.52,.13),(3.42,0),(p.seam-.42,0),(p.seam,.42)]
        a,b=p.face,p.seam+.3
    else:
        profile=[(p.seam,.42),(p.seam+.42,0),(p.depth-2.64,0),
                 (p.depth-1.2,.35),(p.depth,1.55)]
        a,b=p.seam-.3,p.inner
    body=loft(0,0,[(z,p.width-2*t,p.height-2*t,p.radius-t) for z,t in profile])
    void=rect(0,0,p.width-2*p.wall,p.height-2*p.wall,p.radius-p.wall,a,b)
    return union(cut(body,void),*[skate(p,x,front) for x in (-30.2,30.2)])


def window(p):
    w,h=[v+2*p.window_margin for v in p.active]
    # The flare starts at 45 degrees and eases into the straight throat.
    return loft(p.display,0,[(-.2,w+4.48,h+4.48,4.7),(1.60,w+.88,h+.88,2.90),
                             (2.2,w,h,2.46),(p.face+.22,w,h,2.46)])


def front_shell(p=P):
    s=case(p,True)
    # An unroofed USB-C cut, so neither half requires a long bridge.
    mouth=box(-p.width/2,0,20,p.usb_w,p.usb_z-p.usb_front_gap,p.seam+.35)
    tools=[window(p),fillet(mouth,2.15,"|X and <Z")]
    # One molded dial, no lettering or graduations. The low slot clears the mic.
    x,y=46.92,-14.55
    tools.extend([cut(cylinder(x,y,13.8,-.3,.96),cylinder(x,y,10.1,-.5,1.3)),
                  slot(x,y,7.25,2.10,54,-.3,.96)])
    tools.extend(slot(46.93,p.mic[1]-i*6.35,11.95,3.60,0,-.2,p.face+.3) for i in range(4))
    posts=[]
    for x,y in p.mounts:
        posts.extend([cylinder(x,y,6.65,p.face-.12,p.pcb_z),
                       cone(x,y,7.75,6.65,p.face-.08,p.face+.65)])
        tools.extend([cylinder(x,y,p.pilot,1.92,p.pcb_z+.25),
                      cone(x,y,p.pilot,3.25,p.pcb_z-.55,p.pcb_z+.05)])
    for x,y in p.locks:
        end=p.inner-.20
        posts.extend([cylinder(x,y,6.8,p.face-.12,end-.65),
                      cone(x,y,6.8,5.90,end-.68,end),
                      box(x,y+(3.10 if y>0 else -3.10),3.25,3.7,p.face-.12,p.seam-.5)])
        tools.extend([cylinder(x,y,p.pilot,end-7.,end+.20),
                      cone(x,y,p.pilot,3.15,end-.60,end+.03)])
    return cut(union(s,*posts),*tools)


def speaker_support(p):
    x,y=p.speaker_xy
    w,h=p.bay
    add=[];tools=[]
    for side in (-1,1):
        # The rim lands at two edges. Leave the centre and the lead exits open.
        add.append(rect(x,y+side*(p.speaker_h/2-.65),w-13.,2.15,.65,p.mouth,p.inner+.15))
        for j in (-1,1):
            add.append(rect(x+side*(w/2+1.08),y+j*(h/2-4.),2.16,8.0,.73,p.inner-7.25,p.inner+.2))
            add.append(rect(x+j*(w/2-5.65),y+side*(h/2+1.08),11.3,2.16,.73,p.inner-7.25,p.inner+.2))
    for x,y in p.bar_mounts:
        add.append(cylinder(x,y,7.65,p.seat,p.inner+.17))
        tools.extend([cylinder(x,y,p.pilot,p.seat-.2,p.seat+6.4),
                      cone(x,y,3.25,p.pilot,p.seat-.02,p.seat+.6)])
    return add,tools


def grille(p):
    ys=p.grille_ys
    return [slot(p.speaker_xy[0],y,min(35.,p.speaker_w-4.)-(2.5 if i in (0,len(ys)-1) else 0.),
                 p.grille_width,0,p.inner-.3,p.depth+.3) for i,y in enumerate(ys)]


def rear_shell(p=P):
    s=case(p,False)
    posts,tools=speaker_support(p)
    tools.extend(grille(p))
    for x,y in p.locks:
        posts.append(cylinder(x,y,10.5,p.inner-3.12,p.inner+.15))
        tools.extend([cylinder(x,y,7.65,p.inner-3.46,p.inner),
                      cone(x,y,9.0,7.65,p.inner-3.18,p.inner-2.52),
                      cylinder(x,y,p.clearance,p.inner-.2,p.depth+.25)])
    for x,y in p.buttons:
        posts.append(cylinder(x,y,7.90,p.parts_z+p.chip_height+1.55,p.inner+.15))
        tools.extend([cylinder(x,y,4.40,p.parts_z+.1,p.depth+.3),
                      cone(x,y,4.40,6.35,p.depth-1.,p.depth+.03)])
    # A second bank of through-slots clears the antenna side. The centre grille
    # opens directly onto the speaker, these vents open into the electronics bay.
    for i in range(4):
        tools.append(slot(26.6+5.*i,0,24.,2.65,90,p.inner-.3,p.depth+.3))
    return cut(union(s,*posts),*tools)


def strap(p=P):
    x,y=p.speaker_xy
    span=p.bar_mounts[1][1]-p.bar_mounts[0][1]
    bar=rect(x,y,8.4,span+8.4,4.0,p.seat-p.bar,p.seat)
    return cut(bar,*[cylinder(a,b,p.clearance,p.seat-p.bar-.2,p.seat+.2) for a,b in p.bar_mounts])


def assembly(p=P):
    return {"01_Front":front_shell(p),"02_Back":rear_shell(p),"03_Speaker_bar":strap(p)}


def samples(parts,p=P):
    # Sections cut from the production parts. The same bar works on both.
    x,y=p.speaker_xy
    w,h=p.bay
    left=p.left+11.6
    usb=box(left-12,0,24,p.pcb_h+4,-1,p.depth+1)
    pocket=box(x,y,w+7.,h+20.,p.inner-14.9,p.depth+1)
    return {"Test_USB":parts["01_Front"].intersect(usb).clean(),
            "Test_speaker":parts["02_Back"].intersect(pocket).clean()}
