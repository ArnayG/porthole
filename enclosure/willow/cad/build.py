"""Build and verify the screwless Willow case, parts in their print states and fit sections.
All dimensions and the three STEP files use mm. No machine G-code is exported.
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
from pine import (P, assembly, samples, box, cylinder, grille, printable, at_desk,
                  key, leaf, release_pick, passage, O, X, Y, cut, rect)
from fixtures import module, speaker, gauges, cable

# Plate coordinates in mm. Reserve the front strip and X1C cutter area.
PACK=[('01_Front',100.,72.,0), ('02_Back',100.,176.,0),
      ('03_Key',184.,85.,90),('03_Key_B',208.,85.,90),('03_Key_spare',232.,85.,90),
      ('04_Speaker_spring',187.,196.,0),('05_Service_pick',223.,196.,90)]
FIT_PACK=[('Test_USB_face',188.,120.,0),('Test_USB_back',220.,120.,0),
          ('Test_lid',188.,181.,0),('Test_cradle',105.,134.,0),
          ('03_Key',107.,62.,0),('03_Key_B',107.,207.,0),
          ('04_Speaker_spring',24.,134.,0),('05_Service_pick',216.,196.,90)]


def part_name(label):
    return "03_Key" if label.startswith("03_Key") else label


def require(test, why):
    if not test:
        raise ValueError(why)


def vec(values):
    return [round(float(i),4) for i in values]


def export_step(parts,folder,p):
    model=cq.Assembly(name='Willow_PLA')
    total=0.
    for name,body in parts.items():
        require(body.isValid() and len(body.Solids())==1, f'CAD fault in {name}')
        total+=body.Volume()
        model.add(at_desk(body,p),name=name,color=cq.Color(.00091,.06125,.03955))
    path=folder/'Willow-PLA.step'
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
    shape=printable(name,solid)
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
    return mesh,{'native_center_mm':vec(solid.BoundingBox().center.toTuple()),'size_mm':vec(mesh.extents),'triangles':len(mesh.faces),
                 'solid_mm3':round(float(mesh.volume),2),'relative_volume_error':round(float(err),7),
                 'components':1,'closed':True,'consistent_winding':True,
                 'degenerate_or_duplicate_faces':0,'manifold3d':'NoError'}


def export_plate(meshes,path,layout,bed):
    scene=tm.Scene()
    rects=[]
    items={}
    for i,(name,x,y,angle) in enumerate(layout):
        mesh=meshes[part_name(name)].copy()
        mesh.apply_transform(tm.transformations.rotation_matrix(radians(angle),[0.,0.,1.]))
        mesh.apply_translation([x,y,0])
        a,b=mesh.bounds[:,:2]
        for c,d in rects:
            require(((a>=d+16.)|(c>=b+16.)).any(),f'Plate packing gap too small near {name}')
        require(a.min()>9 and b.max()<bed-9,'Check plate margins')
        if bed==256:
            require(a[0]>=21. or a[1]>=31.,'Front-left bed keep-out')
            require(a[1]>=28.,'Front strip clearance')
        rects.append((a,b))
        label=name
        items[label]={'bounds_xy_mm':[vec(a),vec(b)],'angle':angle,'source':part_name(label)}
        scene.add_geometry(mesh,node_name=label,geom_name=label)
    scene.export(str(path),file_type='3mf')
    check=tm.load_scene(path)
    require(len(check.geometry)==len(layout),'3MF lost a part')
    for m in check.geometry.values():
        require(m.is_volume and m.body_count==1,'3MF topology error')
    require(np.allclose(scene.bounds,check.bounds,atol=.001),'3MF units or pose error')
    result={'objects':len(layout),'layout':items,'extent_mm':vec(check.extents),
            'spacing_mm_minimum_checked':16.0,'layout_reference_bed_mm':[bed,bed]}
    if bed==256:
        result.update(front_left_reserved_mm=[18.,28.],front_strip_reserved_mm=20.)
    return result


def export_reference(folder,p):
    # Same origin as the printed assembly. Import as a second component at
    # identity to overlay approximate hardware. Do not print these solids.
    ref=cq.Assembly(name='Reference_only')
    hardware={**module(p),**speaker(p)}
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



def entry_clearance(p):
    # Bound rocking after the first key seats. Use the outer edge of the
    # contact pad as the pivot, ignoring its rounded edge. At the second side
    # test the whole width of the blunt tip, also ignoring its edge break.
    from math import atan2,acos,cos,tan,degrees,hypot
    out={}
    for name,side,extra in (("bottom_first",1,0.),("top_first",-1,0.),
                            ("bottom_first_box_0.3_thicker",1,.3)):
        pivot=side*p.speaker_xy[1]+4.8
        inner=p.rail_y-p.rail_width/2-pivot
        outer=p.rail_y+p.rail_width/2+pivot
        dz=p.bearing-p.bow_preload-p.speaker_rear
        total=p.bearing-p.speaker_rear+extra
        # The free upper flat is rotated about the pad until its nearest
        # point at the first key reaches the key's backing height.
        # total*cos(a) - inner*sin(a) = dz
        angle=acos(dz/hypot(total,inner))-atan2(inner,total)
        z=p.speaker_rear-extra+dz/cos(angle)-outer*tan(angle)
        tip=p.rail_z+p.nose_height
        out[name]={"rock_deg":round(degrees(angle),3),
                   "spring_entry_z_mm":round(z,3),
                   "nose_to_foot_clearance_mm":round(z-tip,3)}
    require(out["bottom_first"]["nose_to_foot_clearance_mm"]>.55,
            "Key may catch the far end of the bow")
    return out


def audit(parts,p,trials):
    face,back,k0,k1,bow=parts.values()
    board=module(p)
    audio=speaker(p)
    routes=cable(p)
    tools=gauges(p)
    rest={n:s.translate((0,0,p.pcb_seat-p.parts_z)) for n,s in board.items()}
    devices={**board,**audio}
    fixtures={**devices,**tools,**routes}
    rails={'top':k0,'bottom':k1}
    open_back={'back':back}
    # The board drops onto the rear pins, then the lid drops over the studs.
    # Keep the holes open throughout the straight insertion sweep.
    plate=box(p.board_x,0,p.pcb_w,p.pcb_h,-8.,p.pcb_seat)
    plate=cut(plate,*[cylinder(x,y,p.hole,-9.,p.pcb_seat+.5) for x,y in p.mounts])
    drops={"board":plate,"glass":box(p.board_x,0,p.glass_w+.2,p.pcb_h+.2,-8.,p.pcb_z+.32),
           "usb":box(p.left+3.4,0,7.4,9.2,-8.,p.pcb_seat+3.25),
           "components":box(p.board_x+.35,0,p.pcb_w-15.8,p.pcb_h,-8.,p.pcb_seat+p.chip_height),
           "speaker_plug":box(p.socket[0],p.socket[1]+2.75,8.2,10.5,-6.,p.pcb_seat+10.5)}
    drops.update({f"button{i}":cylinder(x,y,2.7,-9.,p.pcb_seat+2.55)
                  for i,(x,y) in enumerate(p.buttons)})
    close={f"eye{i}":box(x,y,5.7,8.,-8.,32.20)
           for i,(x,y) in enumerate(product(p.eyes,p.rows))}
    for i,(x,y) in enumerate(p.mounts):
        close[f"cup{i}"]=cut(cylinder(x,y,6.65,-8.,p.pcb_z),
                              cylinder(x,y,p.cup_d,p.pin_tip-.90,p.pcb_z+.12))
    # The only rear projections ahead of the seam are the pins, lands,
    # and button guides. Check the projections throughout the lid travel.
    posts={f"pin{i}":cylinder(x,y,p.pin_d,p.pin_tip,p.depth+10.)
           for i,(x,y) in enumerate(p.mounts)}
    posts.update({f"tube{i}":cylinder(x,y,7.9,p.parts_z+p.chip_height+1.55,p.depth+10.)
                  for i,(x,y) in enumerate(p.buttons)})
    posts.update({f"stand{i}":cylinder(x,y,5.65,p.pcb_seat,p.depth+10.)
                  for i,(x,y) in enumerate(p.mounts)})
    # Verify seating at both limits, including the plug boot and header.
    shifted={n:tools[n].translate((0,0,.32)) for n in ('speaker_plug','usb_boot')}
    pick=release_pick()
    pushers={f"eject{i}":pick.translate((-42.-17.5,y,p.rail_z+1.24-.96))
             for i,y in enumerate(p.rows)}
    picks={f"button{i}":pick.rotate(O,Y,90).translate(
                  (x-.96,y,p.parts_z+2.55+17.5)) for i,(x,y) in enumerate(p.buttons)}
    paddles={f"seat{i}":pick.rotate(O,X,90).translate(
                    (54.9+37.,y+.96,p.key_ctr)) for i,y in enumerate(p.rows)}
    # Every X station of the loaded key fits within the swept octagonal prism.
    # Pads compress only where they cross an eye. The fork never enters an eye.
    strokes={f"bar{i}":passage(4.,y,112.,p.rail_width,p.rail_z,p.stop_z,.36)
             for i,y in enumerate(p.rows)}
    strokes.update({f"tail{i}":passage(55.20,y,10.4,p.rail_width,23.28,29.52,.36)
                    for i,y in enumerate(p.rows)})
    open_bow=leaf(p)
    over_bow=leaf(p,False,p.bow_preload+p.spring_rise)
    loose_parts={'relaxed':open_bow,'peak':over_bow}
    # Moving leaf passes straight through four guide walls. The end stops are
    # taller than the free tips, so these three boxes conservatively bound it.
    sx,sy=p.speaker_xy
    leaf_sweep={"bow_centre":box(sx,0,p.bow_w,52.,-9.,31.78),
                **{f"bow_tip{i}":box(sx,y,p.bow_w,9.70,-9.,p.bearing+p.bow_t+p.spring_rise)
                   for i,y in enumerate((-30.85,30.85))}}
    shell={'front':face,'back':back}
    pairs={
        "printed_pairs":combinations(parts.items(),2),
        "hardware_and_access":product(fixtures.items(),parts.items()),
        "rear_seated_hardware":product({**rest,**shifted}.items(),parts.items()),
        "speaker_and_connector":product(audio.items(),{**rest,**shifted}.items()),
        "lead_against_hardware":product(routes.items(),{**devices,**rest}.items()),
        "speaker_drop":product([("speaker",box(sx,sy,p.speaker_w,p.speaker_h,-8.,p.mouth))],
                               open_back.items()),
        "leaf_insertion":product(leaf_sweep.items(),open_back.items()),
        "spring_limits":product(loose_parts.items(),{**open_back,**audio,**rest,**routes}.items()),
        "pcb_and_plug_insertion":product(drops.items(),{**open_back,**audio,"free_bow":open_bow}.items()),
        "cover_eyes_and_cups":product(close.items(),{**open_back,**devices,**routes,**tools}.items()),
        "cover_over_posts":product(posts.items(),[("front",face)]),
        "rail_insertion":product(strokes.items(),{**shell,**devices,**routes,**shifted}.items()),
        "largest_pad_vs_leaf":product(strokes.items(),[("full_lift",over_bow)]),
        "pick_and_buttons":product(picks.items(),{**parts,**board}.items()),
        "paddle_seating":product(paddles.items(),parts.items()),
        "pick_eject_10mm":product(pushers.items(),{**shell,**devices,**routes}.items())}
    checks={key:clash_check(queries) for key,queries in pairs.items()}
    # Check the compact test fixtures against the exact same hardware. The
    # freestanding lid gauge engages the right eye, just as on the case.
    usb={n:v for n,v in trials.items() if "USB" in n}
    jig={n:v for n,v in trials.items() if "USB" not in n}
    checks.update({
        "USB_gauge":clash_check(product(usb.items(),{**board,**rest,**tools,**shifted}.items())),
        "USB_pair":clash_check(combinations(usb.items(),2)),
        "cradle_pair":clash_check(combinations(jig.items(),2)),
        "cradle_operation":clash_check(product(jig.items(),{**audio,**rails,**strokes,
                        "bow":bow,"peak":over_bow,**paddles,**pushers}.items()))})
    checks["positive_volume_clashes"]=0
    def gap(obj,*targets):return round(min(obj.distance(t) for t in targets),4)
    measured={
        "pixels_to_bezel":gap(tools["pixels"],face),
        "pixels_after_0.8_XY_offset":gap(tools["pixel_shift_0.8"],face),
        "glass_to_front":gap(board["glass"],face),
        "mic_airway_1.9_to_duct":gap(tools["mic"],face),
        "straight_USB_15x9_to_case":min(gap(q["usb_boot"],face,back) for q in (tools,shifted)),
        "probe_2_to_boot_guide":gap(tools["boot_probe"],back),
        "probe_2_to_reset_guide":gap(tools["reset_probe"],back),
        "actual_pick_to_guide":min(gap(q,back) for q in picks.values()),
        "actual_pick_to_eject_port":min(gap(q,back) for q in pushers.values()),
        "speaker_plug_to_shell":min(gap(q["speaker_plug"],face,back) for q in (tools,shifted)),
        "pcb_hole_radial":round((p.hole-p.pin_d)/2,3),
        "peg_to_cup_radial":round((p.cup_d-p.pin_d)/2,3),
        "pcb_axial_freedom":round(p.pcb_seat-p.parts_z,3),
        "component_to_spring":gap(rest["components"],bow,open_bow,over_bow),
        "bow_to_guides":gap(bow,back),
        "speaker_side_gap":p.side_gap,"speaker_rim_lift":p.air_gap,
        "key_lateral":round((p.throat-p.rail_width)/2,3)}
    require(measured["pixels_to_bezel"]>1. and measured["pixels_after_0.8_XY_offset"]>.1,
            "Check lens centering")
    require(measured["straight_USB_15x9_to_case"]>.75 and measured["glass_to_front"]>.35,
            "Check USB-C and LCD stand-off")
    require(measured["component_to_spring"]>1.5 and measured["bow_to_guides"]>=.20,
            "Check speaker height against board components")
    def blocked(s,t):
        r=round(s.intersect(t).Volume(),5)
        require(r>.005,"Missing mechanical engagement")
        return r
    retention={
        "rocking_model":entry_clearance(p),
        "pin_into_cup_mm":round(p.pcb_z-p.pin_tip,3),
        "barb_peak_travel_upper_bound_mm":round((k0.BoundingBox().zlen-6.24)/2,3),
        "eye_takeup_mm":round(p.bearing+p.spring_rise-p.stop_z,3),
        "speaker_takeup_mm":p.bow_preload,
        "blocked_motion_overlap_mm3":{
            "withdraw_without_pinching_2mm":[blocked(k.translate((2.,0,0)),back) for k in rails.values()],
            "push_past_stop_0.65mm":[blocked(k.translate((-.65,0,0)),back) for k in rails.values()],
            "separate_cover_0.3mm":[blocked(k.translate((0,0,.3)),face) for k in rails.values()],
            "lift_spring_0.4mm":[blocked(k,bow.translate((0,0,-.4))) for k in rails.values()],
            "lift_PCB_0.5mm":blocked(board["pcb"].translate((0,0,-.5)),face)},
        "note":"Nonzero overlaps are intentional attempts to move locked parts. The operating checks above require no interference."}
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
    full=group({**parts,**devices}.values())
    return {"interference":checks,"minimum_gaps_mm":measured,
            "retention":retention,"printed_W_D_H_mm":dims(printed),
            "assembled_W_D_H_mm":dims(full),
            "grille_open_area_mm2":round(sum(g.Volume()/(p.back+.6) for g in grille(p)),2),
            "desk_contact":{"flat_patches":4,"fore_aft_limits_mm":vec(ys),
                            "solid_plastic_centroid_mm":vec(cg.toTuple())}}


def build(p,root,scene):
    for d in ("cad","print","fit","checks"):
        (root/d).mkdir(exist_ok=True,parents=True)
    parts=assembly(p)
    trials=samples(parts,p)
    print("Checking fits, service access, retention and assembly paths",flush=True)
    report={"inputs_mm_except_angles":asdict(p),**audit(parts,p,trials)}
    print(report["assembled_W_D_H_mm"],report["minimum_gaps_mm"],flush=True)
    print("Exporting STEP, STLs and neutral 3MF plates",flush=True)
    report["STEP"]=export_step(parts,root/"cad",p)
    report["reference_STEP"]=export_reference(root/"cad",p)
    report["STL"]={}
    report["STEP"]["pose"]="Nominal installed shapes. Relaxed flexures are in Print-parts.step and in the print meshes."
    free={'01_Front':parts['01_Front'],'02_Back':parts['02_Back'],
          '03_Key':key(0,p),'04_Speaker_spring':leaf(p),'05_Service_pick':release_pick()}
    meshes={}
    for k,solid in {**free,**trials}.items():
        file=root/("fit" if k in trials else "print")/(k+".stl")
        meshes[k],report["STL"][k]=export_mesh(k,solid,file)
    report["3MF"]=export_plate(meshes,root/"print"/"Willow-PLA.3mf",PACK,256)
    report["test_3MF"]=export_plate(meshes,root/"fit"/"Fit-check.3mf",FIT_PACK,256)
    print_cad=cq.Assembly(name="Print_parts")
    for name,x,y,angle in PACK:
        kind=part_name(name)
        o=printable(kind,free[kind]).rotate(O,(0,0,1),angle).translate((x,y,0))
        print_cad.add(o,name=name,color=cq.Color(.00091,.06125,.03955))
    path=root/"cad/Print-parts.step"
    print_cad.export(str(path),exportType="STEP",unit="MM")
    check=cq.importers.importStep(str(path)).solids().vals()
    require(len(check)==len(PACK) and all(t.isValid() for t in check),"Print parts STEP")
    report["print_STEP"]={"valid_solids_after_reimport":len(check),"pose":"Unloaded. Same layout as the complete print plate."}
    (root/"checks"/"geometry.json").write_text(json.dumps(report,indent=2)+"\n")
    if scene:
        scene.mkdir(parents=True,exist_ok=True)
        for k,obj in {**parts,**module(p),**speaker(p)}.items():
            obj.exportStl(str(scene/(k+".stl")),tolerance=.02,angularTolerance=.125,relative=False)
        extras=scene.parent/"auxiliary"
        extras.mkdir(exist_ok=True)
        for k,obj in {**trials,"key":key(0,p),"leaf":leaf(p),"pick":release_pick()}.items():
            obj.exportStl(str(extras/(k+".stl")),tolerance=.02,angularTolerance=.125,relative=False)
        (scene/"model.json").write_text(json.dumps({**asdict(p),"display":p.display,
             "glass_z":p.face+p.glass_gap,"floor":p.floor,"socket":p.socket,
             "usb_x":p.left-.3,"usb_z":p.usb_z,"mic":p.mic,"buttons":p.buttons,
             "mounts":p.mounts,"parts_z":p.parts_z,"pcb_seat":p.pcb_seat},indent=2)+"\n")
    print("Passed",root.resolve(),flush=True)


if __name__=="__main__":
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("--out",type=Path,default=Path("build"))
    parser.add_argument("--scene",type=Path,help="Optional mesh folder for rendering")
    parser.add_argument("--speaker",type=float,nargs=3,metavar=("WIDTH","HEIGHT","DEPTH"),
                        default=(P.speaker_w,P.speaker_h,P.speaker_t))
    parser.add_argument("--glass-stack",type=float,default=P.glass)
    parser.add_argument("--rise",type=float,default=P.spring_rise,help="Free cam height on keys")
    parser.add_argument("--tooth",type=float,default=P.tooth,help="Projection of the split catch")
    parser.add_argument("--pin",type=float,default=P.pin_d,help="Registration pin diameter")
    args=parser.parse_args()
    sw,sh,st=args.speaker
    require(32<=sw<=43 and 22<=sh<=31 and 8<=st<=11.3,
            "Check the grille, pocket, guides and board clearance before resizing further.")
    require(4.0<=args.glass_stack<=4.55,"Check glass stack and USB height")
    require(.51<=args.rise<=.74 and 1.12<=args.tooth<=1.34 and 2.32<=args.pin<=2.78,
            "Check the sliding and alignment fits first.")
    build(replace(P,speaker_w=sw,speaker_h=sh,speaker_t=st,glass=args.glass_stack,
                  spring_rise=args.rise,tooth=args.tooth,pin_d=args.pin),args.out,args.scene)
