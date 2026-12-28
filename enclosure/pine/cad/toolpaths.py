"""Check hole and slot preservation in a Bambu Studio slice.

Measure the nearest extruded bead edge to a test point over a range of Z.
Arcs are chorded to 0.01 mm sag and LINE_WIDTH is the slicer's commanded
width. This is an estimate, without shrinkage, flow error or elephant foot.
"""
import math
import re
import numpy as np

NUM=re.compile(r"([XYIJE])(-?[\d.]+)")


def arc(start,end,i,j,clockwise):
    center=start+complex(i,j)
    r=abs(center-start)
    if r<.01:
        yield end
        return
    angle=lambda p:math.atan2((p-center).imag,(p-center).real)
    a=angle(start)
    d=(angle(end)-a)%(2*math.pi)
    if clockwise: d-=2*math.pi
    elif not d: d=2*math.pi
    count=max(1,math.ceil(abs(d)/(2*math.acos(1.-.01/r))))
    for k in range(1,count):
        t=a+d*k/count
        yield center+r*complex(math.cos(t),math.sin(t))
    yield end


def moves(lines):
    pos=0j
    width=.62
    z=None
    live=False
    for line in lines:
        if line.startswith("; Z_HEIGHT:"):
            z=float(line.split(":")[1])
        elif line.startswith("; LINE_WIDTH:"):
            width=float(line.split(":")[1])
        elif line.startswith("; start printing object"):
            live=True
        elif line.startswith("; stop printing object"):
            live=False
        elif z is not None and line.startswith(("G0 ","G1 ","G2 ","G3 ")):
            s=line.split(";")[0]
            if "X" not in s and "Y" not in s: continue
            v={k:float(t) for k,t in NUM.findall(s)}
            dest=complex(v.get("X",pos.real),v.get("Y",pos.imag))
            if live and v.get("E",0)>0:
                path=arc(pos,dest,v["I"],v["J"],s[1]=="2") if "I" in v and "J" in v else (dest,)
                for step in path:
                    if abs(step-pos)>1e-6:
                        yield z,pos.real,pos.imag,step.real,step.imag,width*.5
                    pos=step
            pos=dest


def measure(lines,objects,p):
    z,x,y,u,v,r=np.array(list(moves(lines))).T
    # X1 Carbon's tool offset shifts command coordinates by 2 mm along Y.
    # Restore the object coordinate frame before measuring anything.
    offset=next(line.split(" = ")[1] for line in lines if line.startswith("; extruder_offset = "))
    ex,ey=map(float,offset.split(",")[0].split("x"))
    x+=ex
    u+=ex
    y+=ey
    v+=ey
    boxes={o["name"]:o["bbox"] for o in objects}
    result={}
    def test(name,points,lo,hi,minimum,maximum):
        # Test centerline distances against entire line segments, including ends.
        smallest=1000.
        for a,b in points:
            near=((z>=lo)&(z<=hi)&(np.minimum(x,u)<a+6.)&(np.maximum(x,u)>a-6.)&
                  (np.minimum(y,v)<b+6.)&(np.maximum(y,v)>b-6.))
            px,py=x[near]-a,y[near]-b
            dx,dy=u[near]-x[near],v[near]-y[near]
            t=np.clip(-(px*dx+py*dy)/(dx*dx+dy*dy),0.,1.)
            clear_diameter=2.*float(np.min(np.hypot(px+t*dx,py+t*dy)-r[near]))
            if not minimum<clear_diameter<maximum:
                raise ValueError(f"{name} at ({a:.3f},{b:.3f}) measures {clear_diameter:.3f} mm")
            smallest=min(clear_diameter,smallest)
        result[name]=round(smallest,3)

    full="01_Front" in boxes
    face=boxes["01_Front" if full else "Test_USB"]
    fx=face["x"]+p.width/2
    fy=face["y"]+(p.height/2 if full else face["depth"]/2)
    front=lambda coords:[(fx+a,fy+b) for a,b in coords]
    test("PCB_pilots",front(p.mounts if full else p.mounts[:2]),2.4,p.pcb_z-.63,1.93,2.45)
    # Inspect the wall over the insertion height of the assumed 15 x 9 mm USB boot.
    near=((z>=p.usb_z-4.5)&(z<=p.usb_z+4.5+.24)&
          (np.minimum(x,u)<=fx+p.left+.4))
    signed_y=np.where((y-fy)*(v-fy)<=0.,0.,np.minimum(abs(y-fy),abs(v-fy)))
    width=float(np.min((signed_y-r)[near]))*2.
    if not 16.5<width<19.: raise ValueError(f"USB side clearance {width:.2f} mm")
    result["USB_width_over_boot_height"]=round(width,3)
    if full:
        test("front_lock_pilots",front(p.locks),p.inner-6.8,p.inner-1.,1.93,2.45)
        test("front_mic_path",front([p.mic]),.24,2.65,3.1,4.1)
    back=boxes["02_Back" if full else "Test_speaker"]
    bx=back["x"]+back["width"]/2
    by=back["y"]+back["depth"]-(p.height/2 if full else back["depth"]/2)
    if not full:
        bx-=p.speaker_xy[0]
        by+=p.speaker_xy[1]
    rear=lambda coords:[(bx+a,by-b) for a,b in coords]
    if full:
        test("case_clearance",rear(p.locks),.24,p.back,2.87,3.56)
        test("button_guides",rear(p.buttons),1.3,p.depth-p.parts_z-p.chip_height-1.55,4.05,4.7)
    test("bar_pilots",rear(p.bar_mounts),p.depth-p.seat-6.,p.depth-p.seat-.65,1.93,2.45)
    sx,sy=p.speaker_xy
    test("rear_slots",rear([(sx,y) for y in p.grille_ys]),.24,p.back,2.25,2.95)
    bar=boxes["03_Speaker_bar"]
    a,b=bar["x"]+bar["width"]/2,bar["y"]+bar["depth"]/2
    holes=[(a+dy-sy,b) if full else (a,b+dy-sy) for _,dy in p.bar_mounts]
    test("bar_clearance",holes,.24,p.bar,2.87,3.56)
    return result
