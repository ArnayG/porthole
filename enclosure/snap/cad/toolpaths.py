"""Check hole and slot preservation in a Bambu Studio slice.

Measure the nearest extruded bead edge to a test point over a range of Z.
Arcs are chorded to 0.01 mm sag and LINE_WIDTH is the slicer's commanded
width. This is an estimate, without shrinkage, flow error or elephant foot.
"""
import math
import re
import numpy as np
from scipy.spatial import cKDTree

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


def measure(lines,objects,p,geom):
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
    desc=geom["3MF" if full else "test_3MF"]["layout"]
    def pos(part,pt):
        # Convert assembly coordinates to the bed for the saved orientation.
        src=desc[part]["source"]
        a,b,c=geom["STL"][src]["native_center_mm"]
        rot=desc[part]["angle"]
        obj=boxes[part]
        x0,y0=obj["x"]+obj["width"]/2,obj["y"]+obj["depth"]/2
        if part.startswith("03_Key"):
            x,y=pt[0]-a,pt[1]-c
        elif part=="04_Speaker_spring":
            x,y=c-pt[1],pt[0]-b
        else:
            x,y=pt[0]-a,pt[1]-b
            if part in ("02_Back","Test_USB_back","Test_cradle"):y=-y
        theta=math.radians(rot)
        return (x0+math.cos(theta)*x-math.sin(theta)*y,
                y0+math.sin(theta)*x+math.cos(theta)*y)
    face="01_Front" if full else "Test_USB_face"
    back="02_Back" if full else "Test_USB_back"
    body="02_Back" if full else "Test_cradle"
    cups=p.mounts if full else p.mounts[:2]
    test("board_cups",[pos(face,q) for q in cups],p.pin_tip-.5,p.pcb_z-.8,3.18,3.8)
    fx,fy=pos(face,(0,0))
    near=((z>=p.usb_z-4.5)&(z<=p.usb_z+4.5+.24)&
          (np.minimum(x,u)<=fx+p.left+.4)&(np.maximum(x,u)>fx-p.width/2-.6)&
          (np.abs(y-fy)<24.))
    signed_y=np.where((y-fy)*(v-fy)<=0.,0.,np.minimum(abs(y-fy),abs(v-fy)))
    width=float(np.min((signed_y-r)[near]))*2.
    if not 16.5<width<19.: raise ValueError(f"USB cut measures {width:.2f} mm")
    result["USB_width_over_boot_height"]=round(width,3)
    if full:test("front_mic_path",[pos(face,p.mic)],.24,2.65,3.1,4.1)
    if full:test("button_guides",[pos(back,q) for q in p.buttons],1.3,p.depth-p.parts_z-p.chip_height-1.55,4.04,4.7)
    sx,sy=p.speaker_xy
    test("rear_slots",[pos(body,(sx,y)) for y in p.grille_ys],.24,p.back,2.25,2.95)
    for i,key in enumerate(k for k in boxes if k.startswith("03_Key")):
        test(key+"_leaf_slots",[pos(key,(x,p.rail_z+2.88)) for x in p.eyes],
             .25,p.rail_width-.3,1.8,2.78)
        test(key+"_fork",[pos(key,(45.,p.key_ctr))],.25,p.rail_width-.3,1.49,2.20)
    # At the back panel bearing posts the 0.6 mm nozzle must leave intact
    # passages and print the 2.48 mm PCB registration pins.
    def outside(name,pts,height,ref,limit):
        d=[]
        for a,b in pts:
            use=(np.isclose(z,height,atol=.005)&(abs(x-a)<ref*.72)&(abs(y-b)<ref*.72)
                 &(abs(u-a)<ref*.72)&(abs(v-b)<ref*.72))
            trial=(np.hypot(x[use]-a,y[use]-b)+r[use])*2.
            m=max(trial)
            if abs(m-ref)>limit:raise ValueError(f"Unexpected {name} envelope {m:.3f} mm")
            d.append(m)
        result[name]=round(float(max(d)),3)
    outside("registration_pins_OD",[pos(back,q) for q in cups],
            round(((p.depth if full else 18.72)-p.pcb_seat+.96)/.24)*.24,p.pin_d,.22)
    fx=pos(body,(0,0))
    rows=p.rows if full else [p.rows[0]]
    # Service opening and key-entry width sampled through the straight section.
    high=(p.depth if full else p.inner+1.92)
    test("eject_slot",[pos(body,(-53.28,q)) for q in rows],
         high-p.key_ctr+.93,high-p.key_ctr+1.50,2.46,3.10)
    test("key_entry",[pos(body,(53.32,q)) for q in rows],
         high-p.key_ctr-.46,high-p.key_ctr+.46,3.75,4.70)
    return result


def sample_tracks(rows,step=.06):
    p=rows[:,:2]
    delta=rows[:,2:4]-p
    lengths=np.linalg.norm(delta,axis=1)
    n=np.maximum(1,np.ceil(lengths/step).astype(int))
    idx=np.repeat(np.arange(len(n)),n)
    factors=((np.arange(n.sum())-np.repeat(n.cumsum()-n,n))+.5)/n[idx]
    xy=p[idx]+delta[idx]*factors[:,None]
    start=np.flatnonzero(np.r_[True,np.linalg.norm(p[1:]-rows[:-1,2:4],axis=1)>.02])
    return xy,rows[idx,4],lengths[idx]/n[idx],np.repeat(np.isin(np.arange(len(n)),start).cumsum(),n)


def assess(rows,Z,box,step=.06):
    xm,ym,w,h=box
    rows=rows[(rows[:,1]>=xm-.2)&(rows[:,1]<=xm+w+.2)&(rows[:,2]>=ym-.2)&(rows[:,2]<=ym+h+.2)]
    prev=sample_tracks(rows[np.isclose(rows[:,0],Z-.24),1:],step)
    now=sample_tracks(rows[np.isclose(rows[:,0],Z),1:],step)
    a,r,ds,track=now
    d,n=cKDTree(prev[0]).query(a,k=6)
    dist=np.min(d-prev[1][n],axis=1)
    airy=dist>r-.04
    starts=np.flatnonzero(np.r_[True,(track[1:]!=track[:-1])|(airy[1:]!=airy[:-1])])
    ends=np.r_[starts[1:],len(airy)]
    spans=[]
    for j,k in zip(starts,ends):
        if not airy[j] or sum(ds[j:k])<.25:continue
        anchored=int(j>0 and track[j-1]==track[j])+int(k<len(track) and track[k-1]==track[j])
        spans.append((round(float(sum(ds[j:k])),2),anchored,(a[j]-[xm,ym]).round(2).tolist(),(a[k-1]-[xm,ym]).round(2).tolist()))
    return sorted(spans,reverse=True)


def roof_spans(lines,objects,geom):
    # At most 0.06 mm between samples, including curves. Compare each
    # extruded path to its preceding layer, taking both line widths into
    # account. Report consecutive spans with under 0.04 mm bead overlap.
    rows=np.asarray(list(moves(lines)))
    offset=next(line.split(" = ")[1] for line in lines if line.startswith("; extruder_offset = "))
    ex,ey=map(float,offset.split(",")[0].split("x"))
    rows+=np.array([0,ex,ey,ex,ey,0])
    results={}
    heights={"01_Front":{"dial":1.20,"eyes":29.52},
             "Test_lid":{"eye":14.88},
             "02_Back":{"keepers":12.24,"release":12.96,"entry":13.92},
             "Test_cradle":{"keepers":11.76,"release":12.48,"entry":13.44}}
    for o in objects:
        label=o["name"]
        if label not in heights:continue
        box=[o["bbox"][i] for i in ('x','y','width','depth')]
        for name,z in heights[label].items():
            spans=assess(rows,z,box)
            peak=max((x[0] for x in spans),default=0.)
            tail=max((x[0] for x in spans if x[1]<2),default=0.)
            results[label+"."+name]={"layer_z_mm":z,"max_free_run_mm":peak,
                                     "max_run_with_fewer_than_two_anchors_mm":tail}
            assert peak<=(8.5 if name=="dial" else 5.) and tail<.85,(label,z,peak,tail)
    return results
