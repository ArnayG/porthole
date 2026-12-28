"""Conservative hardware and insertion gauges, in the assembly frame (mm).
These are not printable parts. The board drawing omits the speaker and plug.
"""
from pine import P, box, cylinder, rect, cut, union, fillet


def module(p=P):
    z0,z1=p.pcb_z,p.parts_z
    pcb=cut(rect(p.board_x,0,p.pcb_w,p.pcb_h,3.5,z0,z1),
            *[cylinder(a,b,p.hole,z0-.2,z1+.2) for a,b in p.mounts],
            cylinder(*p.mic,1.9,z0-.1,z1+.1))
    hw=box(p.board_x+.35,0,p.pcb_w-15.8,p.pcb_h,z1,z1+p.chip_height)
    usb=fillet(box(p.left+3.4,0,7.4,9.2,z1,z1+3.25),1.2,"|X")
    inner=fillet(box(p.left+1.9,0,7.,8.4,z1+.33,z1+2.92),1.07,"|X")
    usb=cut(usb,inner)
    keys=[cylinder(a,b,2.7,z1,z1+2.55) for a,b in p.buttons]
    return {"pcb":pcb, "glass":box(p.board_x,0,p.glass_w,p.pcb_h,p.face+p.glass_gap,z0),
            "components":hw, "usb":usb, "boot":keys[0], "reset":keys[1]}


def speaker(p=P):
    return {"speaker":rect(*p.speaker_xy,p.speaker_w,p.speaker_h,5.5,
                           p.mouth-p.speaker_t,p.mouth),
            "pad":rect(*p.speaker_xy,7.4,p.speaker_h-10.,1.,p.seat,p.seat+p.foam)}


def gauges(p=P):
    x,y=p.socket
    probes=[cylinder(a,b,2.,p.parts_z+2.55,p.depth+12.) for a,b in p.buttons]
    def rays(extra):
        return box(p.display,0,*(d+2*extra for d in p.active),-10.,p.face+p.glass_gap)
    return {"pixels":rays(0.),"pixel_shift_0.8":rays(.8),
            "mic":cylinder(*p.mic,1.9,-12.,p.pcb_z),
            "usb_boot":box(p.left-16.,0,32.,15.,p.usb_z-4.5,p.usb_z+4.5),
            "speaker_plug":box(x,y+2.75,8.2,10.5,p.parts_z,p.parts_z+10.5),
            "boot_probe":probes[0],"reset_probe":probes[1]}


def cable(p=P):
    # A loose pair of wires can take the short, open path alongside the box.
    # These four clearance blocks trace a 3 x 3 mm corridor into the plug.
    x,y=p.socket
    a,b=p.speaker_xy
    edge=a-p.speaker_w/2
    path=min(edge-6.,x-3.)
    return {"exit":box((path+edge)/2,b,edge-path,3.,p.mouth-8.,p.mouth-5.),
            "sweep":box(path,b,3.,3.,16.,p.mouth-5.),
            "wire":box(path,(b+y)/2,3.,y-b,16.,19.),
            "bend":box((path+x)/2,y,x-path,3.,16.,19.)}


def screws(p=P):
    # Include the diameter and height of each head and the shank up to the
    # beginning of the intentional thread engagement. Pilot depth is checked
    # independently. Rear screws install from the outside.
    bodies={}
    for name,pts,base,free,flip in [
            ("pcb",p.mounts,p.parts_z,p.pcb_t,False),
            ("case",p.locks,p.depth,p.back+.2,False),
            ("bar",p.bar_mounts,p.seat-p.bar,p.bar,True)]:
        for i,(x,y) in enumerate(pts):
            head=cylinder(x,y,4.9,base,base+2.)
            obj=union(head,cylinder(x,y,2.5,base-free,base))
            if flip:
                obj=obj.rotate((x,y,base),(x+1,y,base),180.)
            bodies["screw_"+name+str(i)]=obj
    return bodies
