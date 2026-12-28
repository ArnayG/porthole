"""Regenerate the STEP, STL, 3MF and verification report for Porthole 35.

    python build.py --out ../rebuild
    python build.py --speaker 40.5 28.5 10 --pilot 2.15 --out ../variant

The default output is a new build/ folder in the working directory. Units mm.
"""
from __future__ import annotations
from argparse import ArgumentParser
from dataclasses import asdict, replace
from itertools import combinations, product
import json
from math import cos, radians
from pathlib import Path

import cadquery as cq
import manifold3d as mf
import numpy as np
import trimesh as tm
from model import (P, O, X, assembly, button_key, trial_usb, trial_speaker, print_pose,
                   grille, box, cyl)
from fixtures import module, audio_box, audio_pad, service, screw_sets


def require(test, why):
    if not test:
        raise ValueError(why)


def vec(values):
    return [round(float(i),4) for i in values]


def at_desk(s,p):
    return s.rotate(O,X,-90.-p.lean).translate((0,0,p.floor0*cos(radians(p.lean))))


def export_step(parts,folder,p):
    model=cq.Assembly(name='Porthole_35')
    total=0.
    for name,body in parts.items():
        require(body.isValid() and len(body.Solids())==1, f'CAD fault in {name}')
        total+=body.Volume()
        model.add(at_desk(body,p),name=name,color=cq.Color(.57,.59,.61))
    path=folder/'Porthole-35.step'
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
    shape=print_pose(name,solid)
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


# This is a geometry-only plate. Slicers supply the user's own machine/material profiles.
# Leave the 18 x 28 mm P1S / X1C front-left exclusion and a clear strip at the front.
PACK=[
    ('01_face',66,106,90),('02_back',190,106,90),('03_visor',61,211,0),
    ('04_tuning',211,30,0),('05_volume',236,30,0),('06_clamp',162,239,0),
    ('07_foot',68,30,0),('07_foot',152.5,30,0),('08_aerial',166,201,0),
    ('09_service_key',221,211,90),('09_service_key',237,211,90)]


FIT_PACK=[('test_USBC',55.,90.,0),('test_speaker',108.,84.,0),('06_clamp',108.,111.,0)]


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
        label=name+'_'+str(i+1)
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
    hardware={**module(p),'speaker_box':audio_box(p),'pad':audio_pad(p)}
    for key,body in hardware.items():
        color=(.12,.15,.18) if key in ('pcb','speaker_box') else (
               (.14,.38,.48) if key=='lcd_stack' else (.55,.58,.60))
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
    face,back,trim=[parts[label] for label in ('01_face','02_back','03_visor')]
    board=module(p)
    audio={'speaker_box':audio_box(p),'compressed_pad':audio_pad(p)}
    gauges=service(p)
    # Check the actual chamfered square service keys, inserted simultaneously.
    # The tips touch the model pushbutton caps, without their grips hitting the case.
    key=button_key().rotate(O,(0,1,0),90)
    for i,(x,y) in enumerate(p.buttons):
        gauges['key_'+str(i)]=key.translate((x-1.2,y,p.parts_z+2.55+56.5))
    hardware=screw_sets(p)
    fixtures={**board,**audio,**gauges,**hardware}
    # Conservative rectangular insertion sweeps and straight driver access.
    # Each gauge extends beyond the highest post on the face. The screw heads
    # and the two-rail speaker support are checked separately at their seats.
    top=p.depth+8.
    sweeps={
        'board_drop':box(p.board_x,p.screen_y,p.pcb_w,p.pcb_h,p.pcb_z,top),
        'glass_drop':box(p.board_x,p.screen_y,p.glass_w+.2,p.pcb_h+.2,p.glass_z,top),
        'speaker_drop':box(p.speaker_x,p.speaker_y,p.speaker_w,p.speaker_h,p.face+p.rim_standoff,top),
        'pixels_after_shift':box(0,p.screen_y,p.aa_w+1.6,p.aa_h+1.6,-12.,p.glass_z)}
    for name,pts,z in [('board',p.mount,p.parts_z+1.6),
                       ('knob',p.dials,p.face+1.6),('clamp',p.strap_xy,p.strap_z+4.8)]:
        for i,(x,y,*_) in enumerate(pts):
            sweeps[name+'_driver_'+str(i)]=cyl(x,y,6.,z,top)
    tally={'printed_pairs':clash_check(combinations(parts.items(),2)),
           'gauges_and_hardware_vs_prints':clash_check(product(fixtures.items(),parts.items())),
           'fasteners_vs_devices':clash_check(product(hardware.items(),{**board,**audio}.items())),
           'speaker_vs_board_and_plug':clash_check(product(audio.items(),
                     {**board,'plug':gauges['speaker_plug']}.items())),
           'tools_vs_board':clash_check(product(
               [(n,k) for n,k in gauges.items() if n.startswith('key_')],board.items())),
           'rear_insertion_and_driver_access':clash_check(product(
               sweeps.items(),[('face',face),('visor',trim)])),
           'positive_volume_clashes':0}
    # The cap of the mic opening is part of the trim. Verify independent air path.
    def gap(which,targets):
        return round(min(gauges[which].distance(t) for t in targets),4)
    measured={
        'active_after_0.8_XY_offset':round(sweeps['pixels_after_shift'].distance(face),4),
        'printed_key_to_guide':min(gap('key_0',[back]),gap('key_1',[back])),
        'active_pixels_to_aperture':gap('active_window',[face,trim]),
        'visible_window_to_aperture':gap('visible_window',[face,trim]),
        'glass_to_face':round(face.distance(board['lcd_stack']),4),
        'mic_1.9_to_duct':gap('mic_airway',[face,trim]),
        'straight_usb_15x9_to_case':gap('usb_boot',[face,back]),
        'probe_2_to_boot_guide':gap('boot_probe',[back]),
        'probe_2_to_reset_guide':gap('reset_probe',[back]),
        'pcb_hole_radial_allowance':round((p.pcb_hole-2.5)/2,3),
        'speaker_side_gap':p.speaker_side_gap,
        'speaker_rim_lift':p.rim_standoff,
        'foam_after_compression':p.pad_compressed,
        'rear_socket_radial_allowance':.50,
        'aerial_key_allowance_per_side':[.35,.32]}
    require(min(measured['active_pixels_to_aperture'],measured['straight_usb_15x9_to_case'])>1.,
            'Insufficient pixel or USB boot margin')
    require(measured['visible_window_to_aperture']>.7 and measured['glass_to_face']>.25,
            'Check display centering and stand-off height')
    # Nominal thread bite = screw length minus free length. Five mounting groups.
    screw_data={}
    for role,n,length,free,drill in [
          ('board',4,6,p.pcb_t,p.pcb_z-1.),('back',4,8,p.back+.15,7.85),
          ('knobs',2,8,p.face,6.65),('feet',4,8,3.2,7.),('strap',2,8,3.2,7.75)]:
        bite=length-free
        require(bite>=4 and drill-bite>.75,'Check screw length '+role)
        screw_data[role]={'count':n,'M2.5_length_mm':length,'nominal_insertion_mm':round(bite,3),
                          'pilot_bottom_margin_mm':round(drill-bite,3)}
    open_area=sum(g.Volume()/(p.face+.35) for g in grille(p))
    group=cq.Compound.makeCompound([at_desk(s,p) for s in parts.values()])
    b=group.BoundingBox()
    print_cg=group.Center()
    foot=at_desk(parts['07_foot_R'],p)
    touching=[f for f in foot.Faces() if abs(f.Center().z)<1e-4 and f.Area()>10]
    require(len(touching)==2,'Check toe and heel support surfaces')
    y_support=(min(f.BoundingBox().ymin for f in touching),max(f.BoundingBox().ymax for f in touching))
    require(y_support[0]<print_cg.y<y_support[1] and abs(print_cg.x)<p.foot_x,'Balance check')
    return {'interference':tally,'minimum_gaps_mm':measured,
            'nominal_fastener_check':screw_data,
            'standing_width_depth_height_mm':vec((b.xlen,b.ylen,b.zlen)),
            'grille_open_area_mm2':round(open_area,2),
            'desk_contact':{'flat_pads':4,'fore_aft_limits_mm':vec(y_support),
                'uniform_solid_prints_only_centroid_mm':vec(print_cg.toTuple())}}


def build(p,root):
    root=Path(root)
    for d in ['cad','print','checks','test-fit']:
        (root/d).mkdir(exist_ok=True,parents=True)
    print('Building exact solids',flush=True)
    parts=assembly(p)
    report={'inputs_mm_except_angles':asdict(p)}
    print('Writing and re-reading STEP',flush=True)
    report['STEP']=export_step(parts,root/'cad',p)
    report['reference_STEP']=export_reference(root/'cad',p)
    print('Checking printable meshes',flush=True)
    production={k:v for k,v in parts.items() if k[:2]!='07'}
    production.update({'07_foot':parts['07_foot_L'],'09_service_key':button_key()})
    coupons={'test_USBC':trial_usb(parts['01_face'],p),'test_speaker':trial_speaker(p)}
    meshes={}
    report['STL']={}
    for name,solid in {**production,**coupons}.items():
        path=root/('test-fit' if name in coupons else 'print')/(name+'.stl')
        meshes[name],report['STL'][name]=export_mesh(name,solid,path)
    print('Packing the plate',flush=True)
    report['3MF']=export_plate(meshes,root/'print'/'Porthole-35_256mm.3mf',PACK,256)
    report['test_3MF']=export_plate(meshes,root/'test-fit'/'Fit-check.3mf',FIT_PACK,180)
    print('Checking assembly, operating clearances and joints',flush=True)
    report.update(audit(parts,p))
    (root/'checks'/'geometry.json').write_text(json.dumps(report,indent=2)+'\n')
    print('Passed. Files in',root.resolve(),flush=True)


if __name__=='__main__':
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('--out',type=Path,default=Path('build'))
    ap.add_argument('--speaker',type=float,nargs=3,metavar=('WIDTH','HEIGHT','DEPTH'),
                    default=(P.speaker_w,P.speaker_h,P.speaker_t))
    ap.add_argument('--pilot',type=float,default=P.pilot)
    ap.add_argument('--glass-stack',type=float,default=P.glass_stack)
    args=ap.parse_args()
    sw,sh,st=args.speaker
    require(28<=sw<=41.5 and 18<=sh<=29.5 and 7<=st<=15,
            'Outside supported speaker range. Edit the grille and fences in model.py.')
    require(2.0<=args.pilot<=2.3,'Pilot is for M2.5 hardware')
    build(replace(P,speaker_w=sw,speaker_h=sh,speaker_t=st,pilot=args.pilot,
                  glass_stack=args.glass_stack,
                  seam=P.seam+args.glass_stack-P.glass_stack),args.out)
