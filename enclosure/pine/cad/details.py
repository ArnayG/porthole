"""Illustrative device details for the open-assembly and port views, in CAD axes."""
from pathlib import Path
from pine import P, X, cylinder, slot, box, fillet, cut, rect, cq

dest=Path(__file__).resolve().parents[3]/".build/pine/details"
dest.mkdir(exist_ok=True,parents=True)


def save(k,things):
    if not isinstance(things,(list,tuple)):things=[things]
    s=cq.Compound.makeCompound(things)
    s.exportStl(str(dest/(k+'.stl')),tolerance=.025,angularTolerance=.15,relative=False)

p=P
save("black_tongue",fillet(box(p.left+2.45,0,4.05,6.55,p.usb_z-.31,p.usb_z+.31),.22,"|X"))
# Cap shapes are for illustration. The verified clearance model uses cylinders.
for typ,positions,z in [("case",p.locks,p.depth),("pcb",p.mounts,p.parts_z),
                        ("bar",p.bar_mounts,p.seat-p.bar)]:
    screws=[]
    for a,b in positions:
        cap=fillet(cylinder(a,b,4.85,z,z+2.),.65,">Z")
        cap=cut(cap,slot(a,b,3.0,.67,28,z+1.18,z+2.2),slot(a,b,3.0,.67,118,z+1.18,z+2.2))
        if typ=="bar":
            cap=cap.rotate((a,b,z),(a+1,b,z),180.)
        screws.append(cap)
    save("iron_"+typ,screws)

z=p.parts_z
def pcb_point(dx,dy):return (p.board_x+p.pcb_w/2-dx,0-p.pcb_h/2+dy)
def chip(dx,dy,w,h,thick):
    a,b=pcb_point(dx,dy);return rect(a,b,w,h,.18,z,z+thick)

chips=[chip(21,24.8,7.0,7.0,1.0),chip(24.,34.,4.,5.8,1.15),chip(32.3,32.,4.2,3.3,1.05),
       chip(74.39,10.3,4.,5.,1.35),chip(77.,28.,3.6,3.6,1.1),chip(80.,35.,2.8,4.,1.5),
       chip(82.,21.,5.0,3.2,1.4),chip(69.,37.,6.,4.,1.5),chip(4.44,44.68,2.6,1.7,1.1)]
save('chip_ICs',chips)
silvers=[chip(31.22,44.55,14.2,14.4,1.75)]
for pos in p.buttons:silvers.append(rect(*pos,3.65,4.5,.38,z,z+1.45))
headers=[]
for dx,width in [(17.76,10.),(37.46,10.),(59.89,7.4),(83.77,10.)]:
    headers.append(chip(dx,3.2,width,4.65,3.5))
    for i in range(-3,4,2):
        if width<9 and abs(i)>1:continue
        silvers.append(chip(dx+i*.625,6.,.40,1.,.48))
save('metal_sd',silvers)
save('ivory_headers',headers+[chip(74.39,51.70,7.45,4.6,4.7),chip(47.5,4.8,4.1,4.8,1.)])
save('plastic_fpc',[chip(45.8,27.25,6.6,26.,2.0)])
save('orange_flex',[chip(54.1,27.25,14.8,20.4,1.6)])
contacts=[]
for j in range(40):
    a,b=pcb_point(46.6,17.5+j*.50)
    contacts.append(box(a,b,2.9,.22,z+2.,z+2.18))
save('gold_contacts',contacts)
antenna_path=[(0.8,16.8),(5.6,16.8),(5.6,19.0),(1.4,19.0),(1.4,21.5),(5.6,21.5),(5.6,24.),(1.4,24.),(1.4,26.5),(5.6,26.5),(5.6,29.),(1.4,29.),(1.4,31.),(5.6,31.)]
blocks=[]
for (x0,y0),(x1,y1) in zip(antenna_path,antenna_path[1:]):
    blocks.append(box(*pcb_point((x0+x1)/2,(y0+y1)/2),abs(x1-x0)+.72,abs(y1-y0)+.72,z,z+.06))
save('graphite_wifi',blocks)
parts=[(6.,12.,4),(9.,13.8,4),(12.,42.,5),(13.,23.,5),(16.5,13.,5),(31.,17.,5),
       (41.,13.,6),(44.,41.9,6),(52.,12.,5),(68.,15.,6),(78.,12.,5),(87.,8.,9),(90.,20.,9),
       (87.,37.,6),(82.,42.,6),(72.,31.,7),(60.,41.,4),(27.,29.,3),(74.,17.,6),(74.,28.,3)]
discretes=[]; caps=[]
for a,b,count in parts:
    for j in range(count):
        d,e=pcb_point(a,b+j*1.28)
        discretes.append(box(d,e,1.85,.78,z,z+.54))
        for i in (-1,1):
            caps.append(box(d+i*.77,e,.32,.79,z+.52,z+.63))
save('dark_smd',discretes);save('metal_contacts',caps)
# Straight cable with a rounded 12.5 x 6.8 body and soft strain relief for the port view.
cx=p.left
plug=fillet(box(cx-8.85,0,17.,12.5,p.usb_z-3.4,p.usb_z+3.4),2.1,'|X')
plug=fillet(plug,.65,'not |X')
save('plug_body',plug)
save('plug_strain',cq.Solid.makeCone(2.00,2.65,7.5,(cx-24.85,0,p.usb_z),X))
