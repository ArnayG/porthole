"""Willow PLA • removable slide keys. Dimensions in mm. X points right, Y down, Z rear from the front face.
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
    # Measured speaker enclosure. Verify the cable and the board with the test pieces.
    speaker_w: float = 40.5
    speaker_h: float = 28.5
    speaker_t: float = 10.5
    side_gap: float = 0.25
    speaker_xy: tuple = (-3.6,-1.6)
    air_gap: float = 1.40
    usb_offset: float = 1.65
    # The outer shells print face down. All front details are recessed.
    width: float = 115.2
    height: float = 78.0
    depth: float = 37.2
    radius: float = 12.1
    wall: float = 2.70
    face: float = 2.80
    back: float = 2.80
    seam: float = 16.80
    grille_width: float = 2.60
    # Nominal layer thickness is 0.20 mm. Coordinates below are in mm.
    pin_d: float = 2.72
    cup_d: float = 3.22
    rail_y: float = 31.90
    rail_z: float = 24.
    rail_thick: float = 4.80
    rail_width: float = 3.60
    throat: float = 4.10
    nose_height: float = 1.78
    spring_rise: float = .58
    tooth: float = 1.14
    bow_preload: float = .50
    bow_t: float = 1.90
    bow_w: float = 6.20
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
    def eyes(self): return (-35.5,21.2)
    @property
    def rows(self): return (-self.rail_y,self.rail_y)
    @property
    def keepers(self): return (-49.7,-21.3,-10.1,2.90,35.4)
    @property
    def bearing(self): return self.rail_z+self.rail_thick
    @property
    def stop_z(self): return self.rail_z+5.28
    @property
    def key_ctr(self): return self.rail_z+self.rail_thick/2
    @property
    def pcb_seat(self): return self.parts_z+.32
    @property
    def pin_tip(self): return self.pcb_seat-4.08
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
    def speaker_rear(self): return self.mouth-self.speaker_t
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



# The two slide keys are identical. Local XZ and YZ outlines put every flexible
# member in the plane of the printed strands, including the speaker leaf.
def xz(points,y,w):
    return (cq.Workplane("XZ",origin=(0,y+w/2,0)).polyline(points)
            .close().extrude(w).val())


def yz(points,x,w):
    return (cq.Workplane("YZ",origin=(x-w/2,0,0)).polyline(points)
            .close().extrude(w).val())


def passage(x,y,w,span,z0,z1,c=.49,relief=0.):
    # The clipping of all four inside corners shortens the printed roof.
    a,b=y-span/2,y+span/2
    # Extra relief on the lower face of the side ports forms a pitched
    # roof in their actual print orientation, following the curved corner.
    u=c+relief
    return yz([(a+u,z0-relief),(b-u,z0-relief),(b,z0+c),(b,z1-c),
               (b-c,z1),(a+c,z1),(a,z1-c),(a,z0+c)],x,w)


def round_edges(s,axis,locations,r):
    # Round only the requested profile vertices, never the bearing lands.
    idx={'X':(1,2),'Y':(0,2),'Z':(0,1)}[axis]
    def match(edge):
        pt=edge.Center().toTuple()
        return any(abs(pt[idx[0]]-a)<1.e-4 and abs(pt[idx[1]]-b)<1.e-4
                   for a,b in locations)
    edges=[e for e in cq.Workplane('XY').newObject([s]).edges('|'+axis).vals() if match(e)]
    return s.fillet(r,edges) if edges else s


def key(y,p=P,seated=False,rise=None,tooth=None):
    # The straight edge faces the display. Two bowed pads bear on the
    # front eyes. A split tail snaps into the inside of the right wall.
    h=p.rail_width
    lo=p.rail_z
    hi=p.bearing
    r=p.spring_rise if rise is None else rise
    hump=min(r,p.stop_z-hi) if seated else r
    t=p.tooth if tooth is None else tooth
    lead=[(-52.,lo+.32),(-51.40,lo)]
    latch=[(47.35,lo),(50.27,lo-t-.135),(51.59,lo),
           (52.08,lo),(54.55,lo-.41),(54.9,lo-.07)]
    tip=lead+latch+[(x,hi+lo-z) for x,z in latch[::-1]]
    def land(x,z):
        return [(x-12.75,z),(x-3.3,z+hump),(x+3.3,z+hump),(x+12.75,z)]
    for x in reversed(p.eyes):
        tip+=land(x,hi)[::-1]
    tip+=[(-48.78,hi),(-52.,lo+p.nose_height)]
    s=xz(tip,y,h)
    # A radiused end to the slot keeps a long, continuous return path.
    # Keep at least four nominal extrusion widths of web between slots.
    # The diverging tips keep a gap while the hooks ride through the inlet.
    slot_start=p.eyes[1]+13.30+2.52
    fork=xz([(slot_start,lo+1.44),(51.85,lo+1.44),(55.6,lo+.91),
             (55.6,hi-.91),(51.85,hi-1.44),(slot_start,hi-1.44)],y,h+1.)
    fork=fillet(fork,.93,'|Y and <X')
    s=cut(s,fork)
    for x in p.eyes:
        path=[(x-13.3,lo+1.68),(x+13.3,lo+1.68),
              (x+13.3,hi-1.44),*land(x,hi-1.44)[2:0:-1],(x-13.3,hi-1.44)]
        hole=xz(path,y,h+1.)
        hole=round_edges(hole,'Y',[path[i] for i in [0,1,2,-1]],.73)
        s=cut(s,hole)
    s=round_edges(s,'Y',latch[:3]+[(x,hi+lo-z) for x,z in latch[:3]],.55)
    # Retain a broad flat bearing surface while relieving both bed edges.
    return cq.Workplane('XY').newObject([s]).edges('not |Y').chamfer(.36).val()


def leaf(p=P,seated=False,end_travel=None):
    # A single broad spring supports only the hard back of the speaker.
    # Ends are pressed toward the rear by the flat sections of the two keys.
    x,y=p.speaker_xy
    if end_travel is None: end_travel=p.bow_preload if seated else 0.
    end=p.bearing-p.bow_preload+end_travel
    mid=p.speaker_rear-p.bow_t-1.92
    t=p.bow_t
    a=y-p.speaker_h/2-1.20
    b=y+p.speaker_h/2+1.20
    pts=[(-35.70,end),(-27.25,end),(a,mid),(b,mid),(27.25,end),(35.70,end),
         (35.70,end+t),(26.50,end+t),(b-.80,mid+t),(a+.80,mid+t),
         (-26.50,end+t),(-35.70,end+t)]
    s=yz(pts,x,p.bow_w)
    s=round_edges(s,'X',[pts[i] for i in (1,2,3,4,7,8,9,10)],3.2)
    s=round_edges(s,'X',[pts[i] for i in (0,5,6,11)],.52)
    pad=box(x,y,p.bow_w,9.6,mid+.5,p.speaker_rear)
    pad=fillet(pad,.85,'|X and >Z')
    s=union(s,pad)
    s=round_edges(s,'X',[(y-4.8,mid+t),(y+4.8,mid+t)],1.)
    return cq.Workplane('XY').newObject([s]).edges('not |X').chamfer(.32).val()


def release_pick():
    # One blunt end both ejects the rails and reaches BOOT and RESET.
    a=rect(-.8,0,36.6,1.92,.64,0.,1.92)
    b=rect(-24.5,0,18.,9.6,4.1,0.,1.92)
    paddle=rect(-34.25,0,5.5,5.02,.43,0.,1.92)
    s=cut(union(a,b,paddle),cylinder(-28,0,3.75,-.25,2.4))
    return cq.Workplane("XY").newObject([s]).edges("not |Z").chamfer(.30).val()


def front_shell(p=P):
    s=case(p,True)
    # An unroofed USB-C cut, so neither half requires a long bridge.
    mouth=box(-p.width/2,0,20,p.usb_w,p.usb_z-p.usb_front_gap,p.seam+.35)
    tools=[window(p),fillet(mouth,2.15,"|X and <Z")]
    # One molded dial, no lettering or graduations. The low slot clears the mic.
    x,y=46.92,-14.55
    tools.extend([cut(cylinder(x,y,13.8,-.3,.96),cylinder(x,y,10.1,-.5,1.3)),
                  slot(x,y,7.25,2.10,54,-.3,.96)])
    tools.extend(slot(46.93,p.mic[1]-i*6.35,12.20,3.80,0,-.2,p.face+.3) for i in range(4))
    posts=[]

    for x,y in p.mounts:
        # Four hollow lands support the PCB clear of the glass. The matching
        # pins rise from the back, so assembly is entirely screen-up.
        posts.extend([cylinder(x,y,6.65,p.face-.12,p.pcb_z),
                      cone(x,y,7.75,6.65,p.face-.08,p.face+.65)])
        tools.extend([cylinder(x,y,p.cup_d,p.pin_tip-.90,p.pcb_z+.25),
                      cone(x,y,p.cup_d,4.62,p.pcb_z-.68,p.pcb_z+.05)])
    for y in p.rows:
        v=1 if y>0 else -1
        for x in p.eyes:
            # The eye roof is the bearing surface pulled by the key.
            # Relieve the inner side by 0.60 mm beside the glass and the
            # board. A 45-degree return restores full width below the key.
            edge=p.rail_y-4.
            relief=yz([(v*(edge-1.),p.face-.35),(v*(edge+.6),p.face-.35),
                       (v*(edge+.6),15.),(v*(edge-1.),16.6)],x,6.5)
            post=cut(rect(x,y,5.7,8.,.84,p.face-.15,32.20),relief)
            posts.extend([post,box(x,y+v*3.7,5.25,2.80,p.face-.10,p.seam-.40)])
            tools.append(passage(x,y,6.85,p.throat,22.32,p.stop_z))
    return cut(union(s,*posts),*tools)


def speaker_support(p):
    x,y=p.speaker_xy
    w,h=p.bay
    add=[];tools=[]
    for side in (-1,1):
        # The rim lands at two edges. Leave the centre and the lead exits open.
        add.append(rect(x,y+side*(p.speaker_h/2-.65),w-13.,2.15,.65,p.mouth,p.inner+.15))
        for j in (-1,1):
            add.append(rect(x+side*(w/2+1.30),y+j*(h/2-4.),2.60,8.0,.75,p.inner-7.25,p.inner+.2))
            add.append(rect(x+j*(w/2-5.65),y+side*(h/2+1.30),11.3,2.60,.75,p.inner-7.25,p.inner+.2))

    # Guides either side of the spring keep it centered before the keys go in.
    # The end flats settle between the inner walls at top and bottom.
    for side in (-1,1):
        # Limit free rocking before the first rail takes up the speaker.
        add.append(rect(x,side*p.rail_y,p.bow_w+.50,6.3,.6,31.78,p.inner+.14))
        for i in (-1,1):
            ax=x+i*(p.bow_w/2+.24+1.30)
            add.append(rect(ax,side*23.70,2.60,7.70,.6,20.4,p.inner+.15))
    return add,tools


def grille(p):
    ys=p.grille_ys
    return [slot(p.speaker_xy[0],y,min(35.,p.speaker_w-4.)-(2.5 if i in (0,len(ys)-1) else 0.),
                 p.grille_width,0,p.inner-.3,p.depth+.3) for i,y in enumerate(ys)]



def rear_shell(p=P):
    s=case(p,False)
    posts,tools=speaker_support(p)
    tools.extend(grille(p))
    for x,y in p.mounts:
        posts.extend([cone(x,y,1.52,p.pin_d,p.pin_tip,p.pin_tip+.75),
                      cylinder(x,y,p.pin_d,p.pin_tip+.73,p.pcb_seat+.1),
                      cylinder(x,y,5.65,p.pcb_seat,p.inner+.12),
                      cone(x,y,5.65,7.7,p.inner-1.64,p.inner+.1)])
        # Brace each of the four long PCB supports with a short web
        # into its nearest wall, behind the board and away from the rails.
        outer=(-1 if x<0 else 1)*(p.width/2-p.wall+.45)
        posts.append(box((x+outer)/2,y,abs(outer-x),2.80,p.seam+.4,p.inner+.14))
    for y in p.rows:
        # Smooth, short tunnels support both ends of each sprung land.
        # The second central pair carries the load from the speaker bow.
        for x in p.keepers:
            # Join the far bearing directly into the solid ejection stop.
            if x==p.keepers[0]:
                posts.append(rect(x-.55,y,5.25,8.,.65,21.35,p.inner+.15))
            else:
                posts.append(rect(x,y,4.15,8.,.65,21.35,p.inner+.15))
                # Tie each keeper into the wall. This closes the 0.4 mm
                # sliver behind the tunnel without narrowing its opening.
                outward=1 if y>0 else -1
                posts.append(box(x,y+outward*3.62,2.8,2.70,21.35,p.inner+.1))
        # Far end of the track is stopped. A smaller hole admits the pick.
        # The right wall has a defined inside shoulder for the split tail.
        for v in (-1,1):
            end=box(v*54.44,y,(5.28 if v==1 else 4.48),8.0,20.4,p.inner+.12)
            mask=rect(0,0,p.width-.48,p.height-.48,p.radius-.24,20.,p.inner+.15)
            posts.append(end.intersect(mask))
        # The 0.49 mm bevels leave a 3.12 mm flat across the 4.10 mm tunnel.
        tools.append(passage(-5.1,y,94.2,p.throat,p.rail_z,30.96))
        tools.append(passage(54.86,y,7.30,p.throat,23.28,29.52,relief=.96))
        tools.append(passage(-55.5,y,6.60,2.80,p.rail_z+1.24-1.66,p.rail_z+1.24+1.66,.82,relief=.36))
    for x,y in p.buttons:
        posts.append(cylinder(x,y,7.90,p.parts_z+p.chip_height+1.55,p.inner+.15))
        tools.extend([cylinder(x,y,4.40,p.parts_z+.1,p.depth+.3),
                      cone(x,y,4.40,6.35,p.depth-1.,p.depth+.03)])
    # A second bank of through-slots clears the antenna side. The centre grille
    # opens directly onto the speaker, these vents open into the electronics bay.
    for i in range(4):
        tools.append(slot(26.6+5.*i,0,24.,2.65,90,p.inner-.3,p.depth+.3))
    return cut(union(s,*posts),*tools)



def assembly(p=P):
    return {"01_Front":front_shell(p),"02_Back":rear_shell(p),
            "03_Key_top":key(-p.rail_y,p,True),"03_Key_bottom":key(p.rail_y,p,True),
            "04_Speaker_spring":leaf(p,True)}


def samples(parts,p=P):
    # Miniature test jigs. All load-bearing and sliding surfaces are actual
    # production sections. Thin webs replace the surrounding cabinet panels.
    f,b=parts["01_Front"],parts["02_Back"]
    def prism(x0,x1,y0,y1,z0=-1.,z1=38.):
        return box((x0+x1)/2,(y0+y1)/2,x1-x0,y1-y0,z0,z1)
    def region(*bounds):
        obj=[prism(*q) for q in bounds]
        return union(obj[0],*obj[1:])
    # The USB end carries both pins. Keep the connector lip at the real seam.
    uf=region((-58.,-51.,-27.72,27.72,-1,8.3),
              (-58.,-53.4,-14.,14.),
              (-58.,-43.40,-27.72,-19.7,-1.,8.3),
              (-58.,-43.40,19.7,27.72,-1.,8.3))
    front=f.intersect(uf).clean()
    pins=[b.intersect(prism(x-3.2,x+3.2,y-3.16,y+3.16,-1.,18.72))
          for x,y in p.mounts[:2]]
    bridge=[rect(-54.92,0,5.36,55.44,.56,p.seam,18.72)]
    bridge.extend(rect(x-.89,y,8.22,6.38,.78,p.seam,18.72) for x,y in p.mounts[:2])
    rear=union(*bridge,*pins)
    # Center an actual eye above two bearing surfaces. The extra guides on the
    # trial replace the alignment provided by the other three eyes and pins.
    ex,ey=p.eyes[1],p.rows[0]
    eye=f.intersect(prism(ex-3.1,ex+3.1,ey-4.04,ey+4.04,p.seam-.05,33.))
    lid=union(eye,rect(ex,ey,13.4,12.4,1.25,p.seam-2.40,p.seam))
    x,y=p.speaker_xy
    hw=p.bay[0]/2+2.80
    cap=p.inner+2.00
    clipping=region((x-hw,x+hw,y-p.bay[1]/2-2.80,y+p.bay[1]/2+2.80,20.,cap),
                    (x-8.9,x+8.9,-36.15,36.15,20.,cap),
                    (-44.,45.5,ey-4.25,ey+4.15,20.,cap),
                    (-58.,-42.,ey-4.25,ey+4.15,20.,cap),
                    (44.,58.,ey-4.25,ey+4.15,20.,cap),
                    (ex-6.,ex+6.,ey-6.15,ey+6.15,20.,cap))
    frame=b.intersect(clipping).clean()
    stops=[]
    for v in (-1,1):
        stops.append(box(ex,ey+v*5.28,10.8,1.74,p.seam,p.inner+.12))
        for k in (-1,1):
            stops.append(box(ex+v*4.31,ey+k*3.52,2.16,1.96,p.seam,p.inner+.12))
    frame=union(frame,*stops)
    return {"Test_USB_face":front,"Test_USB_back":rear,"Test_lid":lid,"Test_cradle":frame}


def printable(name,body):
    if name in ("03_Key","04_Speaker_spring"):
        # Both flexible members are laid on their broad sides. The local +Z of
        # the assembled part points up the bed for the key and left for the bow.
        if name=="03_Key":
            body=body.rotate(O,X,-90)
        else:
            body=body.rotate(O,Y,-90)
    return print_pose(body,name in ("02_Back","Test_USB_back","Test_cradle"))
