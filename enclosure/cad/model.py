"""Porthole 35 / parametric ES3C35P tabletop receiver. Dimensions in mm.

Right-handed build frame, seen from the screen: +X right, +Y down, +Z rear.
The front of the cabinet is Z=0. Printed parts are returned in assembly pose.
Use build.py to export, orient for printing and validate the parts.
"""
from __future__ import annotations

from dataclasses import dataclass
from math import sin, cos, pi, radians, tan, sqrt, atan2, degrees, hypot
import cadquery as cq


@dataclass(frozen=True)
class Spec:
    # LCDwiki V1.0 drawing, rotated 90 degrees clockwise as seen from front.
    pcb_w: float = 101.50
    pcb_h: float = 54.50
    pcb_t: float = 1.60
    mounting_dx: float = 94.50
    mounting_dy: float = 47.90
    pcb_hole: float = 3.20
    glass_w: float = 83.00
    aa_w: float = 73.44
    aa_h: float = 48.96
    aa_from_mic_end: float = 11.40
    glass_stack: float = 4.20        # 1.0 touch + 2.2 LCD + 1.0 adhesive
    component_height: float = 4.70
    mic_end: float = 3.94
    mic_side: float = 9.82
    button_inset: float = 3.26
    boot_offset: float = -13.70
    reset_offset: float = 13.73
    speaker_socket_from_mic_end: float = 74.39
    # Tune on a printed coupon before committing material to the cabinet.
    glass_gap: float = 0.55
    window_extra: float = 1.62      # margin from active pixels on EACH side
    pilot: float = 2.15             # M2.5 thread-forming pilot, check on your printer
    clearance: float = 3.00
    usb_mouth_w: float = 18.0       # transverse to cable (board short direction)
    usb_mouth_h: float = 11.6       # measured front to back
    usb_axis_above_pcb: float = 1.65   # inferred, not dimensioned by vendor
    # Outer size of the acoustic box, not bare diaphragm. Provisional kit size.
    speaker_w: float = 40.5
    speaker_h: float = 28.5
    speaker_t: float = 10.
    speaker_side_gap: float = .9
    rim_standoff: float = 1.4
    pad_compressed: float = 1.4
    # Case styling and print parameters
    width: float = 124.
    height: float = 114.
    radius: float = 14.
    wall: float = 2.4
    face: float = 2.4
    back: float = 2.8
    depth: float = 61.
    seam: float = 16.2
    screen_y: float = -18.5
    speaker_x: float = -23.
    speaker_y: float = 33.5
    foot_x: float = 38.
    lean: float = 6.5
    tape: float = .15               # illustrative assembled thickness under trim
    aerial_z: float = 31.

    @property
    def board_x(self):
        return self.aa_from_mic_end + self.aa_w / 2 - self.pcb_w / 2
    @property
    def glass_z(self):
        return self.face + self.glass_gap
    @property
    def pcb_z(self):
        return self.glass_z + self.glass_stack
    @property
    def parts_z(self):
        return self.pcb_z + self.pcb_t
    @property
    def usb_z(self):
        return self.parts_z + self.usb_axis_above_pcb
    @property
    def board_left(self):
        return self.board_x - self.pcb_w / 2
    @property
    def window(self):
        return self.aa_w + 2*self.window_extra, self.aa_h + 2*self.window_extra
    @property
    def mount(self):
        return [(self.board_x + i*self.mounting_dx/2, self.screen_y + j*self.mounting_dy/2)
                for j in (-1,1) for i in (-1,1)]
    @property
    def mic(self):
        return (self.board_x + self.pcb_w/2 - self.mic_end,
                self.screen_y + self.pcb_h/2 - self.mic_side)
    @property
    def buttons(self):
        return [(self.board_left + self.button_inset, self.screen_y + y)
                for y in (self.boot_offset, self.reset_offset)]
    @property
    def socket(self):
        return (self.board_x + self.pcb_w/2 - self.speaker_socket_from_mic_end,
                self.screen_y + self.pcb_h/2)
    @property
    def screws(self):
        return [(i*(self.width/2-13.5),j*(self.height/2-7.15)) for j in (-1,1) for i in (-1,1)]
    @property
    def speaker_bay(self):
        return (self.speaker_w + 2*self.speaker_side_gap, self.speaker_h + 2*self.speaker_side_gap)
    @property
    def strap_z(self):
        return self.face + self.rim_standoff + self.speaker_t + self.pad_compressed
    @property
    def strap_xy(self):
        return [(self.speaker_x + i*(self.speaker_bay[0]/2+5.35),self.speaker_y) for i in (-1,1)]
    @property
    def dials(self):
        return [(16.45,self.speaker_y,9.35,32,-33.), (43.65,self.speaker_y,7.35,24,32.)]
    @property
    def feet(self):
        return [-self.foot_x,self.foot_x]
    @property
    def foot_holes(self):
        return (23.,49.)
    @property
    def bottom(self):
        return self.height/2
    @property
    def floor0(self):
        return self.bottom + 14.5

P = Spec()
Z = (0,0,1)
Y = (0,1,0)
X = (1,0,0)
O = (0,0,0)
eps = .15


def box(x,y,w,h,z0,z1):
    return cq.Solid.makeBox(w,h,z1-z0,(x-w/2,y-h/2,z0))


def cyl(x,y,d,z0,z1):
    return cq.Solid.makeCylinder(d/2,z1-z0,(x,y,z0))


def yhole(x,z,d,y0,y1):
    return cq.Solid.makeCylinder(d/2,y1-y0,(x,y0,z),Y)


def cone(x,y,d1,d2,z0,z1):
    return cq.Solid.makeCone(d1/2,d2/2,z1-z0,(x,y,z0))


def fillet(s,r,selector):
    return cq.Workplane('XY').newObject([s]).edges(selector).fillet(r).val()


def rr(x,y,w,h,r,z0,z1):
    """Rounded rectangle with exact tangent arcs."""
    if r <= 0:
        return box(x,y,w,h,z0,z1)
    return fillet(box(x,y,w,h,z0,z1),r,'|Z')


def rwire(x,y,w,h,r,z):
    return cq.Workplane('XY').newObject([rr(x,y,w,h,r,z,z+1.)]).faces('<Z').val().outerWire()


def loft(x,y,sections):
    return cq.Solid.makeLoft([rwire(x,y,w,h,r,z) for z,w,h,r in sections],ruled=True)


def offset_loft(w,h,r,profile,x=0,y=0):
    return loft(x,y,[(z,w-2*b,h-2*b,r-b) for z,b in profile])


def unite(root,*additions):
    if not additions:
        return root
    return root.fuse(*additions).clean()


def cut(root,*tools):
    if not tools:
        return root
    return root.cut(*tools).clean()


def slot(x,y,length,width,angle,z0,z1):
    """Obround, overall length and diameter, clockwise angle from X in front view."""
    return (cq.Workplane('XY',origin=(x,y,z0)).slot2D(length,width,angle)
            .extrude(z1-z0).val())


def frame(x,y,w,h,r,width,z0,z1):
    a=rr(x,y,w,h,r,z0,z1)
    b=rr(x,y,w-2*width,h-2*width,r-width,z0-eps,z1+eps)
    return a.cut(b)


def window_cut(p):
    w,h=p.window
    # 45-degree lead-in, so even the four corner pixels remain accessible.
    return loft(0,p.screen_y,[
        (-.2,w+4.2,h+4.2,3.65),(1.9,w,h,1.55),(p.face+.3,w,h,1.55)])


def port_cut(p):
    # Upper end breaks out at the tray parting line: no 18 mm bridge to print.
    z0=p.usb_z-p.usb_mouth_h/2
    z1=max(p.seam,p.usb_z+p.usb_mouth_h/2)
    s=box(-p.width/2,p.screen_y,25,p.usb_mouth_w,z0,z1+.01)
    return fillet(s,2.25,'|X and <Z')


def grille(p):
    # Closest material is a pair of flat speaker ledges beyond the slot ends.
    n=15
    length=min(24.4,p.speaker_h-4.1)
    pitch=min(2.85,(p.speaker_w-1.4)/(n-1))
    a=[]
    for i in range(-7,8):
        excess=max(0.,abs(i)*pitch - (7*pitch - 5.2))
        corner=5.4-sqrt(max(0.,5.4**2-excess**2))
        a.append(slot(p.speaker_x + i*pitch,p.speaker_y,length-2*corner,
                      min(1.64,pitch-.98),90,-.2,p.face+.15))
    return a


def scale_marks(p):
    tools=[]
    for j,(x,y,r,n,a) in enumerate(p.dials):
        tools.append(cyl(x,y,p.clearance,-.2,p.face+.3))
        tools.append(cyl(x,y,r*2+1.8,-.2,.52).cut(cyl(x,y,r*2-.15,-.5,.85)))
        num=13 if j==0 else 7
        for i in range(num):
            theta=radians(-128+256*i/(num-1))
            length=2.9 if i%3==0 else 1.7
            radius=r+1.9+length/2
            tools.append(slot(x+radius*sin(theta),y-radius*cos(theta),length,
                              1.05 if i%3==0 else .88,degrees(theta)-90,-.2,.6))
    return tools


def audio_mount(p):
    """Four side fences, two landing rails and two tapped clamp columns."""
    x,y=p.speaker_x,p.speaker_y
    w,h=p.speaker_bay
    bottom=p.face-.1
    add=[]; remove=[]
    for side in (-1,1):
        # short segments leave side exits for the two-wire lead.
        for j in (-1,1):
            add.append(rr(x+side*(w/2+.95),y+j*(h/2-4.),1.9,8.0,.62,bottom,p.face+8.0))
        # Stop the box on the outer rim so its diaphragm has free space.
        add.append(rr(x,y+side*(p.speaker_h/2-.5),w-7.,2.05,.75,bottom,p.face+p.rim_standoff))
        # Interrupt long fences for cable exit, including toward the PCB socket.
        for i in (-1,1):
            add.append(rr(x+i*(w/2-5.25),y+side*(h/2+.95),10.5,1.9,.6,bottom,p.face+6.8))
    for a,b in p.strap_xy:
        add.append(cyl(a,b,7.30,bottom,p.strap_z))
        remove.append(cyl(a,b,p.pilot,p.strap_z-7.75,p.strap_z+.3))
        remove.append(cone(a,b,p.pilot,3.15,p.strap_z-.5,p.strap_z+.05))
    return add,remove


def tray(p=P):
    w,h,r,t=p.width,p.height,p.radius,p.wall
    # Bed chamfer rolls back onto the case. The last chamfer forms a shadow seam.
    front=offset_loft(w,h,r,[(0,2.5),(1.65,.85),(2.8,.28),(4.3,0),
                               (p.seam-.65,0),(p.seam,.65)])
    shell=front.cut(rr(0,0,w-2*t,h-2*t,r-t,p.face,p.seam+.2))
    add,tools=audio_mount(p)
    for x,y in p.mount:
        add += [cyl(x,y,6.65,p.face-.1,p.pcb_z),
                cone(x,y,7.6,6.65,p.face-.1,p.face+.85)]
        tools += [cyl(x,y,p.pilot,1.0,p.pcb_z+.2),
                  cone(x,y,p.pilot,3.05,p.pcb_z-.48,p.pcb_z+.02)]
    # Independent shell fasteners. The PCB is never a structural spacer.
    for x,y in p.screws:
        add += [cyl(x,y,7.2,p.face-.1,p.depth-p.back-.15),
                box(x,y+(3.85 if y>0 else -3.85),2.8,3.7,p.face-.1,p.seam-.65)]
        tools += [cyl(x,y,p.pilot,p.depth-p.back-8.0,p.depth-p.back+.3),
                  cone(x,y,p.pilot,3.15,p.depth-p.back-.75,p.depth-p.back-.1)]
    # A narrow shadow line around the trim and one around the louvres.
    tools += [window_cut(p),port_cut(p),cyl(*p.mic,3.8,-.2,p.face+.3),
              frame(0,p.screen_y,106.6,71.,14.9,1.0,-.2,.60),
              frame(p.speaker_x,p.speaker_y,47.8,30.1,7.0,.95,-.2,.60)]
    tools += grille(p)+scale_marks(p)
    shell=unite(shell,*add)
    return cut(shell,*tools)


def strap(p=P):
    (x0,y),(x1,_)=p.strap_xy
    s=rr(p.speaker_x,y,x1-x0+7.3,7.8,3.60,p.strap_z,p.strap_z+3.2)
    holes=[cyl(x,y,p.clearance,p.strap_z-.1,p.strap_z+3.35) for x in (x0,x1)]
    return cut(s,*holes)


# A small single-line drafting alphabet. Explicit strokes keep the CAD portable
# and the 0.8-1.0 mm incisions bridgeable on an ordinary 0.4 mm nozzle.
GLYPH={
    'B':['06004051524303','034354554606'],
    'E':['50000656','0343'],
    'H':['0006','5056','0353'],
    'L':['000656'],
    'O':['104051554616050110'],
    'P':['06004051524303'],
    'R':['06004051524303','2356'],
    'S':['50100102134354554606'],
    'T':['0050','2026'],
    '3':['004051524323','4354554606'],
    '5':['5000034354554606'],
    ' ':[],
}


def lettering(word,x,y,height,stroke,z0,z1,reverse=False):
    scale=height/6.
    advance=8.5*scale
    result=[]
    for i,ch in enumerate(word):
        cx=(i-(len(word)-1)/2)*advance
        tools=[]
        for path in GLYPH[ch]:
            coords=[(x+(cx+(int(a)-2.5)*scale)*(-1 if reverse else 1),
                     y+(int(b)-3)*scale) for a,b in zip(path[::2],path[1::2])]
            for (ax,ay),(bx,by) in zip(coords,coords[1:]):
                angle=degrees(atan2(by-ay,bx-ax))
                tools.append(slot((ax+bx)/2,(ay+by)/2,hypot(by-ay,bx-ax)+stroke,stroke,angle,z0,z1))
        if tools:
            result.append(unite(*tools))
    return result


def shell(p=P):
    w,h,r,t,d=p.width,p.height,p.radius,p.wall,p.depth
    s=offset_loft(w,h,r,[(p.seam,.65),(p.seam+.65,0),(d-5.,0),
                         (d-3.5,.35),(d-2.,1.1),(d,3.1)])
    inner=d-p.back
    s=s.cut(rr(0,0,w-2*t,h-2*t,r-t,p.seam-.3,inner))
    add=[]; tools=[]
    # Sockets register the two halves. Posts stop 0.15 short of the back wall.
    for x,y in p.screws:
        add.append(cyl(x,y,10.8,inner-3.,inner+.15))
        tools += [cyl(x,y,8.20,inner-3.4,inner),
                  cone(x,y,9.40,8.20,inner-3.05,inner-2.45),
                  cyl(x,y,p.clearance,inner-.1,d+.2)]
    for i,(x,y) in enumerate(p.buttons):
        add.append(cyl(x,y,7.6,p.parts_z+p.component_height+.45,inner+.2))
        tools += [cyl(x,y,4.1,p.parts_z,d+.2),cone(x,y,4.1,6.4,d-1.05,d+.1)]
        tools += lettering(('BOOT','RESET')[i],x+3.,y-6.55,3.,.79,d-.6,d+.2,True)
    # Feet screw up into the rear case only. Thickening is continuous to the bed.
    for x in p.feet:
        add.append(rr(x,p.bottom-4.75,8.8,7.7,1.0,p.seam+.6,inner+.2))
        for z in p.foot_holes:
            tools.append(yhole(x,z,p.pilot,p.bottom-7.,p.bottom+.1))
    # Two keys under the removable decorative aerial, not a long roof bridge.
    for i in (-1,1):
        x=i*5.75
        add.append(rr(x,-p.bottom+3.95,8.4,6.3,1.,p.aerial_z-4.6,inner+.15))
        tools.append(box(x,-p.bottom+3.3,5.1,8.,p.aerial_z-2.12,p.aerial_z+2.12))
    # Slots run in the build direction on both sides, with a small arched end.
    for i in range(-5,6):
        length=25.-1.5*max(0,abs(i)-3)**2
        slit=slot(0,i*4.35,length,2.1,0,-w/2-1,w/2+1)
        tools.append(slit.rotate(O,Y,90).translate((0,0,37.3)))
    # Twin ventilation banks and identification on the outer back.
    for i in range(-7,8):
        for j in (-1,1):
            y=29.*j
            tools.append(slot(i*4.35,y,22.-1.6*max(0,abs(i)-5)**2,2.0,90,inner-.25,d+.25))
    tools += lettering('PORTHOLE 35',0,0,4.2,.95,d-.6,d+.2,True)
    tools += [frame(0,0,77.,15.,5.,.9,d-.6,d+.2)]
    # Keep the side vents off the internal guide and fastener tubes.
    vents=[v for v in tools if v.BoundingBox().xlen>w]
    tools=[v for v in tools if v.BoundingBox().xlen<=w]
    s=cut(s,*vents)
    s=unite(s,*add)
    return cut(s,*tools)


def foot(p=P):
    """One of two identical raked skids. Print on its broad side."""
    a=p.bottom
    floor=lambda z:p.floor0-z*tan(radians(p.lean))
    # (rearward station, downward ordinate), correcting for the cabinet lean.
    outline=[(7.5,a+.38),(p.seam+.6,a+.38),(p.seam+1.4,a),(54.8,a),
             (64.5,a+1.9),(76.,floor(76.)),(50.,floor(50.)),(43.,floor(43.)-2.6),
             (20.,floor(20.)-2.6),(13.,floor(13.)),(-4.,floor(-4.))]
    f=(cq.Workplane('YZ',origin=(-5.25,0,0)).polyline([(y,z) for z,y in outline])
       .close().extrude(10.5).val())
    # Round the exposed toe and rear corners but preserve the seating shoulder.
    es=[e for e in f.Edges() if abs(e.BoundingBox().xlen-10.5)<1e-4
        and abs(e.Center().z-p.seam)>2.0]
    f=f.fillet(1.00,es)
    f=fillet(f,.56,'not |X')
    for z in p.foot_holes:
        f=cut(f,yhole(0,z,p.clearance,a-.2,a+22.),yhole(0,z,5.85,a+3.2,a+22.))
    return f


def aerial(p=P):
    """A purely decorative lift-out V with broad round tips and twin keys."""
    top=-p.bottom
    z0=p.aerial_z-1.8
    z1=p.aerial_z+1.8
    s=rr(0,top-3.05,24.,6.1,2.8,z0,z1)
    add=[rr(0,top-1.25,27.,2.50,1.16,z0,z1)]
    for i in (-1,1):
        a,b=i*3.8,top-4.5
        c,d=i*38.8,top-43.0
        angle=degrees(atan2(d-b,c-a))
        add += [slot((a+c)/2,(b+d)/2,hypot(c-a,d-b)+3.0,3.0,angle,z0,z1),
                cyl(c,d,5.8,z0,z1),cyl(a,b-.45,6.9,z0,z1),
                rr(i*5.75,top+2.,4.4,7.,.55,z0,z1)]
    s=unite(s,*add)
    return cq.Workplane('XY').newObject([s]).edges('not |Z').chamfer(.44).val()


def visor(p=P):
    """Stepped CRT surround, printed with the tape face on the build plate."""
    x,y=0,p.screen_y
    # Work rear to front in local +Z. Mirror Y on transfer to the assembly.
    base=offset_loft(104.,68.6,13.6,[(0,.32),(.32,0),(1.1,0),(1.4,.3)])
    crown=offset_loft(101.8,66.9,12.4,[(1.25,0),(2.25,0),(3.1,.32),(3.65,.98)])
    frame_body=unite(base,crown)
    w,h=p.window
    throat=loft(0,0,[
        (-.2,w+4.3,h+4.3,3.85),(.55,w+4.3,h+4.3,3.85),
        (2.9,w+5.9,h+5.9,5.5),(3.65,w+7.0,h+7.0,6.35),
        (3.9,w+7.5,h+7.5,6.6)])
    # Leave the flat central fascia uninterrupted for the raised maker's mark.
    frame_body=cut(frame_body,throat)
    s=frame_body.rotate(O,X,180).translate((x,y,-p.tape))
    mx,my=p.mic
    s=cut(s,cyl(mx,my,2.80,-5.,.5),cone(mx,my,3.35,2.80,-p.tape-3.7,-p.tape-3.35))
    letters=lettering('PORTHOLE',0,y+30.95,2.35,.66,-p.tape-4.25,-p.tape-3.55)
    return unite(s,*letters)


def dial(which=0,p=P):
    """Fluted dummy knobs. They carry no electrical control or switch load."""
    x,y,r,n,heading=p.dials[which]
    height=8.4 if which==0 else 7.6
    s=unite(cone(0,0,2*r-1.4,2*r,0,.7),cyl(0,0,2*r,.7,height-1.),
            cone(0,0,2*r,2*r-2.,height-1.,height))
    tools=[]
    for i in range(n):
        angle=2*pi*i/n
        tools.append(cyl((r+.26)*cos(angle),(r+.26)*sin(angle),1.62,.05,height+.2))
    s=cut(s,*tools)
    s=cut(s,cyl(0,0,p.pilot,-.3,6.65),cone(0,0,3.3,p.pilot,-.05,.55))
    rim=r-1.85
    s=cut(s,cyl(0,0,2*rim,height-.8,height+.2).cut(
        cyl(0,0,2*rim-1.7,height-1.0,height+.4)))
    # A small raised paddle and radial notch give the pointer a readable shadow.
    paddle=rr(0,.35,2.65,2*(r-3.1),1.25,height-.1,height+1.7)
    paddle=fillet(paddle,.55,'>Z')
    s=unite(s,paddle)
    s=cut(s,slot(0,r-4.65,2.15,.90,90,height+1.05,height+1.95))
    return s.rotate(O,X,180).rotate(O,Z,heading).translate((x,y,0))


def assembly(p=P):
    """Named parts, intentionally excluding electronics, foam and hardware."""
    sk=foot(p)
    return {
        '01_face':tray(p), '02_back':shell(p), '03_visor':visor(p),
        '04_tuning':dial(0,p), '05_volume':dial(1,p), '06_clamp':strap(p),
        '07_foot_L':sk.translate((p.feet[0],0,0)),'07_foot_R':sk.translate((p.feet[1],0,0)),
        '08_aerial':aerial(p)
    }


def trial_usb(face,p=P):
    """Trim a literal cross-section of the tray with both left mounting lands."""
    top=p.screen_y-27.62
    width=p.width/2-34.
    keep=box(-p.width/2+width/2-.1,top+27.62,width+.4,55.24,-1,p.seam+.2)
    # Clip the ends short of the window lead-in. A direct rectangular crop
    # otherwise leaves a projecting sliver at the top and bottom of the coupon.
    corners=[box(-35.,p.screen_y+j*27.,11.2,7.2,-1.,p.seam+.3) for j in (-1,1)]
    return cut(face.intersect(keep),*corners)


def trial_speaker(p=P):
    """A cheap pad for testing the speaker and the production clamp."""
    x,y=p.speaker_x,p.speaker_y
    pad=rr(x,y,p.speaker_bay[0]+21.,p.speaker_bay[1]+7.,4.,0.,p.face)
    add,tools=audio_mount(p)
    return cut(unite(pad,*add),*(tools+grille(p)))


def button_key():
    """Two optional non-metallic keys let BOOT and RESET be pressed together."""
    shaft=rr(28.,0,57.,2.4,.95,0.,2.4)
    handle=rr(-7.1,0,16.,7.5,3.4,0.,2.4)
    s=unite(shaft,handle)
    s=cq.Workplane('XY').newObject([s]).edges('not |Z').chamfer(.37).val()
    return cut(s,cyl(-10.,0.,3.1,-.2,2.6))


def print_pose(name,s):
    """Orient a part with the intended bed face at Z=0, centered in XY."""
    if name.startswith(('02','03','04','05')):
        s=s.rotate(O,X,180)
    if name.startswith('07'):
        s=s.rotate(O,Y,-90)
    b=s.BoundingBox()
    return s.translate((-b.center.x,-b.center.y,-b.zmin))
