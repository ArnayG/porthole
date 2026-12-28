"""Build and verify the three-piece Pine case and the two trial sections.
All dimensions and the two STEP files use mm. No machine G-code is exported.
"""
from __future__ import annotations
from argparse import ArgumentParser
from dataclasses import asdict, replace
from itertools import combinations, product
import json
from math import radians
from pathlib import Path

import cadquery as cq
import manifold3d as mf
import numpy as np
import trimesh as tm
from pine import P, assembly, samples, box, cylinder, grille, print_pose, at_desk
from fixtures import module, speaker, gauges, screws, cable

# Plate coordinates in mm. Reserve the front strip and X1C cutter area.
PACK=[('01_Front',128,78,0), ('02_Back',128,166,0), ('03_Speaker_bar',128,218,90)]
FIT_PACK=[('Test_USB',92,128,0), ('Test_speaker',131,128,0), ('03_Speaker_bar',167,128,0)]


def require(test, why):
    if not test:
        raise ValueError(why)


def vec(values):
    return [round(float(i),4) for i in values]


def export_step(parts,folder,p):
    model=cq.Assembly(name='Porthole_Pine')
    total=0.
    for name,body in parts.items():
        require(body.isValid() and len(body.Solids())==1, f'CAD fault in {name}')
        total+=body.Volume()
        model.add(at_desk(body,p),name=name,color=cq.Color(.00091,.06125,.03955))
    path=folder/'Porthole-Pine.step'
    model.export(str(path),exportType='STEP',unit='MM')
    reopened=cq.importers.importStep(str(path))
    pieces=reopened.solids().vals()
    require(len(pieces)==len(parts) and all(s.isValid() for s in pieces),
            'Invalid, lost or additional STEP bodies')
    volume=sum(s.Volume() for s in pieces)
    require(abs(volume-total)<total*1.e-5,'STEP volume mismatch')
    return {'valid_solids_after_reimport':len(pieces),'volume_mm3':round(volume,3),
            'relative_volume_error':float(f'{abs(volume-total)/total:.5g}')}


def export_mesh(name,solid,path):
    path.parent.mkdir(parents=True,exist_ok=True)
    shape=print_pose(solid,name in ('02_Back','Test_speaker'))
    require(shape.isValid() and len(shape.Solids())==1,'Faulty solid '+name)
    require(shape.exportStl(str(path),tolerance=.02,angularTolerance=.125,relative=False),
            'STL export failed '+name)
    mesh=tm.load_mesh(path,process=True)
    require(mesh.is_volume and mesh.body_count==1 and mesh.is_watertight and
            mesh.is_winding_consistent and np.all(mesh.nondegenerate_faces()) and
            np.all(mesh.unique_faces()),'STL topology failure '+name)
    test=mf.Manifold(mf.Mesh(np.array(mesh.vertices,dtype=np.float32),
                             np.array(mesh.faces,dtype=np.uint32)))
    require(test.status()==mf.Error.NoError and not test.is_empty(),'Manifold failure '+name)
    err=abs(mesh.volume/shape.Volume()-1.)
    require(err<.0025,'Mesh volume tolerance exceeded for '+name)
    require(abs(mesh.bounds[0][2])<.001,'Not on bed '+name)
    return mesh,{'size_mm':vec(mesh.extents),'triangles':len(mesh.faces),
                 'solid_mm3':round(float(mesh.volume),2),'relative_volume_error':round(float(err),7),
                 'components':1,'closed':True,'consistent_winding':True,
                 'degenerate_or_duplicate_faces':0,'manifold3d':'NoError'}


def export_plate(meshes,path,layout,bed):
    scene=tm.Scene()
    rects=[]
    for i,(name,x,y,angle) in enumerate(layout):
        mesh=meshes[name].copy()
        mesh.apply_transform(tm.transformations.rotation_matrix(radians(angle),[0.,0.,1.]))
        mesh.apply_translation([x,y,0])
        a,b=mesh.bounds[:,:2]
        for c,d in rects:
            require(((a>=d+3.0)|(c>=b+3.0)).any(),f'Plate packing gap too small near {name}')
        require(a.min()>5 and b.max()<bed-5,'Check plate margins')
        if bed==256:
            require(a[0]>=21. or a[1]>=31.,'Front-left bed keep-out')
            require(a[1]>=20.,'Front strip clearance')
        rects.append((a,b))
        label=name
        scene.add_geometry(mesh,node_name=label,geom_name=label)
    scene.export(str(path),file_type='3mf')
    check=tm.load_scene(path)
    require(len(check.geometry)==len(layout),'3MF lost a part')
    for m in check.geometry.values():
        require(m.is_volume and m.body_count==1,'3MF topology error')
    require(np.allclose(scene.bounds,check.bounds,atol=.001),'3MF units or pose error')
    result={'objects':len(layout),'extent_mm':vec(check.extents),
            'spacing_mm_minimum_checked':3.0,'layout_reference_bed_mm':[bed,bed]}
    if bed==256:
        result.update(front_left_reserved_mm=[18.,28.],front_strip_reserved_mm=20.)
    return result


def export_reference(folder,p):
    # Same origin as the printed assembly. Import as a second component at
    # identity to overlay approximate hardware. Do not print these solids.
    ref=cq.Assembly(name='Reference_only')
    hardware={**module(p),**speaker(p),**screws(p)}
    for key,body in hardware.items():
        color=(.12,.15,.18) if key in ('pcb','speaker') else (
               (.14,.38,.48) if key=='glass' else (.55,.58,.60))
        ref.add(at_desk(body,p),name=key,color=cq.Color(*color))
    path=folder/'Reference-only.step'
    ref.export(str(path),exportType='STEP',unit='MM')
    reopened=cq.importers.importStep(str(path)).solids().vals()
    require(len(reopened)==len(hardware) and all(s.isValid() for s in reopened),
            'Reference STEP import failed')
    return {'valid_solids_after_reimport':len(reopened),'contains':list(hardware)}


def can_overlap(s,t):
    a,b=s.BoundingBox(),t.BoundingBox()
    return all(getattr(a,k+'min')<getattr(b,k+'max') and
               getattr(a,k+'max')>getattr(b,k+'min') for k in 'xyz')


def clash_check(pairs):
    count=0
    for (a,s),(b,t) in pairs:
        count+=1
        if can_overlap(s,t):
            vol=s.intersect(t).Volume()
            require(abs(vol)<.00001,f'Interference {a} / {b}: {vol:.5f} mm³')
    return count



def audit(parts,p):
    face,back,bar=parts.values()
    board=module(p)
    audio=speaker(p)
    routes=cable(p)
    tools=gauges(p)
    bolts=screws(p)
    devices={**board,**audio}
    fixtures={**devices,**tools,**bolts,**routes}
    # Test installation with the halves apart, then the access paths when closed.
    top=p.depth+10.
    drops={
        "board_drop":box(p.board_x,0,p.pcb_w,p.pcb_h,p.pcb_z,top),
        "glass_drop":box(p.board_x,0,p.glass_w+.2,p.pcb_h+.2,p.face+p.glass_gap,top),
        "usb_drop":box(p.left+3.4,0,7.4,9.2,p.parts_z,top)}
    drops.update({f"pcb_driver_{i}":cylinder(x,y,5.8,p.parts_z+2.,top)
                  for i,(x,y) in enumerate(p.mounts)})
    reardrops={
        "speaker_drop":box(*p.speaker_xy,p.speaker_w,p.speaker_h,-12.,p.mouth),
        "bar_drop":box(*p.speaker_xy,8.4,p.bay[1]+18.8,-12.,p.seat)}
    reardrops.update({f"bar_driver_{i}":cylinder(x,y,6.,-10.,p.seat-p.bar-2.)
                      for i,(x,y) in enumerate(p.bar_mounts)})
    pairs={
        "part_pairs":combinations(parts.items(),2),
        "installation_front":product(drops.items(),[("front",face)]),
        "installation_rear":product(reardrops.items(),[("back",back)]),
        "hardware_and_clearance_gauges_against_prints":product(fixtures.items(),parts.items()),
        "fasteners_against_components":product(bolts.items(),devices.items()),
        "speaker_against_board_and_header":product(audio.items(),
                {**board,"plug":tools["speaker_plug"]}.items()),
        "lead_against_components_and_screws":product(routes.items(),{**devices,**bolts}.items()),
        "service_probes_against_board":product(
                [(k,v) for k,v in tools.items() if k.endswith("probe")],board.items())}
    checks={key:clash_check(queries) for key,queries in pairs.items()}
    checks["positive_volume_clashes"]=0

    def gap(obj,*targets):
        return round(min(obj.distance(t) for t in targets),4)

    measured={
        "pixels_to_bezel":gap(tools["pixels"],face),
        "pixels_after_0.8_XY_offset":gap(tools["pixel_shift_0.8"],face),
        "glass_to_front":gap(board["glass"],face),
        "mic_airway_1.9_to_duct":gap(tools["mic"],face),
        "straight_USB_15x9_to_case":gap(tools["usb_boot"],face,back),
        "probe_2_to_boot_guide":gap(tools["boot_probe"],back),
        "probe_2_to_reset_guide":gap(tools["reset_probe"],back),
        "speaker_plug_to_shell":gap(tools["speaker_plug"],face,back),
        "bar_bolts_to_board":min(gap(s,board["components"]) for k,s in bolts.items()
                                 if k.startswith("screw_bar")),
        "pcb_hole_radial_allowance":round((p.hole-2.5)/2,3),
        "speaker_side_gap":p.side_gap,"speaker_rim_lift":p.air_gap,
        "foam_after_compression":p.foam,"rear_socket_radial_allowance":.425,
        "rear_socket_axial_gap":.2}
    require(measured["pixels_to_bezel"]>1. and measured["pixels_after_0.8_XY_offset"]>.1,
            "Check lens centering")
    require(measured["straight_USB_15x9_to_case"]>1. and measured["glass_to_front"]>.35,
            "Check USB-C and LCD stand-off")
    require(measured["bar_bolts_to_board"]>1.,"Insufficient component clearance")
    fasteners={}
    for target,count,length,free,drill in [
            ("pcb",4,6,p.pcb_t,p.pcb_z-1.92),
            ("speaker_bar",2,8,p.bar,6.4),
            ("back",4,8,p.back+.2,7.)]:
        bite=length-free
        require(bite>=4 and drill-bite>.75,"Check screw length "+target)
        fasteners[target]={"count":count,"M2.5_length_mm":length,"bite_mm":round(bite,3),
                           "bottom_clearance_mm":round(drill-bite,3)}

    faces=[f for s in (face,back) for f in at_desk(s,p).Faces()
           if abs(f.Center().z)<1.e-4 and f.Area()>10.]
    require(len(faces)==4,"Check skids")
    ys=[min(f.BoundingBox().ymin for f in faces),max(f.BoundingBox().ymax for f in faces)]
    def group(objs): return cq.Compound.makeCompound([at_desk(s,p) for s in objs])
    printed=group(parts.values())
    cg=printed.Center()
    require(ys[0]+4<cg.y<ys[1]-4 and abs(cg.x)<25.,"Off balance")
    def dims(shapes):
        b=shapes.BoundingBox()
        require(abs(b.zmin)<.01,"Case is not standing on the desk")
        return vec((b.xlen,b.ylen,b.zlen))
    full=group({**parts,**devices,**bolts}.values())
    return {"interference":checks,"minimum_gaps_mm":measured,
            "fasteners":fasteners,"printed_W_D_H_mm":dims(printed),
            "assembled_W_D_H_mm":dims(full),
            "grille_open_area_mm2":round(sum(g.Volume()/(p.back+.6) for g in grille(p)),2),
            "desk_contact":{"flat_patches":4,"fore_aft_limits_mm":vec(ys),
                            "solid_plastic_centroid_mm":vec(cg.toTuple())}}


def build(p,root,scene):
    for d in ("cad","print","fit","checks"):
        (root/d).mkdir(exist_ok=True,parents=True)
    parts=assembly(p)
    trials=samples(parts,p)
    print("Checking parts and installation paths",flush=True)
    report={"inputs_mm_except_angles":asdict(p),**audit(parts,p)}
    print(report["assembled_W_D_H_mm"],report["minimum_gaps_mm"],flush=True)
    print("Exporting and re-reading STEP and print meshes",flush=True)
    report["STEP"]=export_step(parts,root/"cad",p)
    report["reference_STEP"]=export_reference(root/"cad",p)
    report["STL"]={}
    meshes={}
    for k,solid in {**parts,**trials}.items():
        file=root/("fit" if k in trials else "print")/(k+".stl")
        meshes[k],report["STL"][k]=export_mesh(k,solid,file)
    report["3MF"]=export_plate(meshes,root/"print"/"Pine.3mf",PACK,256)
    report["test_3MF"]=export_plate(meshes,root/"fit"/"Fit-check.3mf",FIT_PACK,256)
    (root/"checks"/"geometry.json").write_text(json.dumps(report,indent=2)+"\n")
    if scene:
        scene.mkdir(parents=True,exist_ok=True)
        for k,obj in {**parts,**module(p),**speaker(p),**screws(p)}.items():
            obj.exportStl(str(scene/(k+".stl")),tolerance=.02,angularTolerance=.125,relative=False)
        (scene/"model.json").write_text(json.dumps({**asdict(p),"display":p.display,
             "glass_z":p.face+p.glass_gap,"floor":p.floor,"socket":p.socket,
             "usb_x":p.left-.3,"usb_z":p.usb_z,"mic":p.mic,"buttons":p.buttons,
             "mounts":p.mounts,"parts_z":p.parts_z,"seat":p.seat},indent=2)+"\n")
    print("Passed",root.resolve(),flush=True)


if __name__=="__main__":
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("--out",type=Path,default=Path("build"))
    parser.add_argument("--scene",type=Path,help="Optional mesh folder for rendering")
    parser.add_argument("--speaker",type=float,nargs=3,metavar=("WIDTH","HEIGHT","DEPTH"),
                        default=(P.speaker_w,P.speaker_h,P.speaker_t))
    parser.add_argument("--pilot",type=float,default=P.pilot)
    parser.add_argument("--glass-stack",type=float,default=P.glass)
    args=parser.parse_args()
    sw,sh,st=args.speaker
    require(32<=sw<=43 and 22<=sh<=31 and 8<=st<=11.3,
            "Check the grille, rear posts and bar spacing before resizing further.")
    require(2.0<=args.pilot<=2.35,"Pilot is for M2.5 hardware")
    require(4.0<=args.glass_stack<=4.55,"Check the standoffs and USB-C height first")
    build(replace(P,speaker_w=sw,speaker_h=sh,speaker_t=st,pilot=args.pilot,
                  glass=args.glass_stack),args.out,args.scene)
