"""Read the actual print sections and follow one key through a complete stroke.

Free-state mid-plane contours give the displacement that the spring regions
must accommodate. The elastic calculation in flex.py treats those regions
separately. This is a kinematic screen, without surface roughness or friction.
"""
from argparse import ArgumentParser
from dataclasses import replace
import json
from pathlib import Path
import numpy as np
import shapely as sh
import trimesh as tm
from pine import P


def section(mesh,along,at,project):
    normal=np.eye(3)[along]
    rings=mesh.section(normal,normal*at).discrete
    area=sh.build_area(sh.GeometryCollection([sh.LinearRing(project(v)) for v in rings]))
    assert sh.is_valid(area) and area.area>0
    return area


def pts_to_gate(pt,ctr,p):
    return pt[:,[1,2]]*[-1,-1]+[ctr[1]-p.rail_y,p.depth]


def check(root):
    geom=json.loads((root/'checks/geometry.json').read_text())
    p=replace(P,**geom['inputs_mm_except_angles'])
    def part(name):
        mesh=tm.load_mesh(root/f'print/{name}.stl')
        xyz=np.array(geom['STL'][name]['native_center_mm'])
        assert mesh.is_volume and mesh.is_winding_consistent
        return mesh,xyz

    m,ctr=part('03_Key')
    key=section(m,2,p.rail_width*.5,lambda pt:pt[:,:2]+ctr[[0,2]])
    m,ctr=part('04_Speaker_spring')
    bow=section(m,2,p.bow_w*.5,lambda pt:pt[:,[1,0]]*[1,-1]+ctr[[1,2]])
    pad=sh.intersection(bow,sh.LineString([(p.speaker_xy[1]-9,p.speaker_rear-.01),(p.speaker_xy[1]+9,p.speaker_rear-.01)]))
    mid=float(m.center_mass[1]+ctr[1])
    edge_gap=min(mid-pad.bounds[0],pad.bounds[2]-mid)
    assert edge_gap>1.5,'Keep the back flat while positioning the spring'
    m,ctr=part('02_Back')
    back=section(m,1,ctr[1]-p.rail_y,lambda pt:pt[:,[0,2]]*[1,-1]+[ctr[0],p.depth])
    gate=section(m,0,52.4-ctr[0],lambda pt:pts_to_gate(pt,ctr,p))
    m,ctr=part('01_Front')
    front=section(m,1,p.rail_y-ctr[1],lambda pt:pt[:,[0,2]]+[ctr[0],0.])
    # The gate has a pitched roof on the front side for printing. Measure
    # its centre, then find the limiting contact on both bevels. The key
    # carries a 0.36 mm break on each edge, included in the projection.
    limits=sh.difference(sh.LineString([(52.4,21),(52.4,32)]),back)
    lower,upper=limits.bounds[1::2]
    wall=sh.intersection(back,sh.LineString([(50,lower-.15),(58,lower-.15)]))
    start=wall.bounds[0]
    end=p.width/2.  # use the outermost shell tangent beyond the roundover
    assert abs(start-51.8)<.01 and abs(upper-lower-7.20)<.01
    def opening(dy):
        half=p.rail_width/2
        y=np.linspace(-half,half,169)
        chamfer=np.maximum(np.abs(y)-half+.36,0.)
        lines=sh.linestrings([[[r+dy,21.],[r+dy,32.]] for r in y])
        cleared=sh.bounds(sh.difference(lines,gate))
        return float(max(cleared[:,1]-chamfer)),float(min(cleared[:,3]+chamfer))
    lower,upper=opening(0)
    # A tilted or reversed key is not admissible. Cams must face the back.
    # Sample from the seated position all the way out to the clear position.
    x=np.arange(0,110.001,.05)
    def contact(a,b,limit,obj=key,low=False):
        windows=sh.box(a-x,15.,b-x,35.)
        bounds=sh.bounds(sh.intersection(windows,obj))
        delta=limit-bounds[:,1] if low else bounds[:,3]-limit
        return np.nan_to_num(np.maximum(delta,0.0))
    def interval(t):
        active=x[t>.0001]
        return [float(np.round(i,3)) for i in (active.min(),active.max())]
    def span(t):
        return {'from_seated_mm':interval(t),'max_deflection_mm':round(float(t.max()),4)}
    fork=sh.intersection(key,sh.box(46.,18.,57.,32.))
    compression=contact(start,end,upper,fork)
    face_side=contact(start,end,lower,fork,low=True)
    throat=sh.intersection(key,sh.box(-53,18,46,32))
    pinch=span(compression)
    pinch['display_side_travel_mm']=round(float(face_side.max()),4)
    pinch['nominal_opening_after_bevels_mm']=[round(lower,3),round(upper,3)]
    pinch['max_both_sides_at_0.24_lateral_offset_mm']=[]
    for shift in (-.24,.24):
        low,high=opening(shift)
        a=contact(start,end,low,fork,low=True)
        b=contact(start,end,high,fork)
        pinch['max_both_sides_at_0.24_lateral_offset_mm'].append([round(float(a.max()),4),round(float(b.max()),4)])
        assert max(a.max(),b.max())<.76
    pinch['lead_to_gate_mm']=round(upper-throat.bounds[3],4)
    pinch['free_travel_before_contact_mm']=pinch['from_seated_mm'][0]
    pinch['limit_from_ramp_mm_per_mm']=round(float(np.abs(np.diff(compression)/.05).max()),3)
    pinch['clear_at_10mm']=bool(np.max(compression[x>=10])<.0001)
    assert pinch['clear_at_10mm'] and pinch['max_deflection_mm']>.1
    assert abs(pinch['max_deflection_mm']-geom['retention']['barb_peak_travel_upper_bound_mm'])<.01
    assert pinch['lead_to_gate_mm']>=-.025 and pinch['limit_from_ramp_mm_per_mm']<1.25
    assert .11<compression.max()-face_side.max()<.13
    # Re-read each front bearing's position from the front extrusion, then
    # measure the free spring intrusion as each bowed region passes below it.
    eyes=[]
    for cx in p.eyes:
        land=sh.intersection(front,sh.box(cx-4,27,cx+4,33))
        a,h,b,_=land.bounds
        assert abs(h-p.stop_z)<.002 and abs(b-a-5.7)<.002
        travel=contact(a,b,h)
        events=[]
        active=np.where(travel>.0001)[0]
        for idx in np.split(active,np.where(np.diff(active)>1)[0]+1):
            if len(idx):
                events.append(span(np.where((x>=x[idx[0]])&(x<=x[idx[-1]]),travel,0.)))
        assert abs(travel.max()-geom['retention']['eye_takeup_mm'])<.002
        eyes.append({'center_X_mm':cx,'events':events})
    assert [len(e['events']) for e in eyes]==[1,2]
    # Check the first key at both spring ends and in either orientation.
    # The spring rests on its hard pad with the cabinet flat on the bench.
    initial=[]
    for y in p.rows:
        endzone=sh.intersection(bow,sh.box(y-p.rail_width/2,14,y+p.rail_width/2,34))
        entry=sh.intersection(key,sh.box(-53,16,-51.999,31)).bounds[3]
        initial.append(round(endzone.bounds[1]-entry,3))
    assert min(initial)>1.5
    leaf=contact(p.speaker_xy[0]-p.bow_w/2,p.speaker_xy[0]+p.bow_w/2,
                 p.bearing-p.bow_preload)
    assert abs(leaf.max()-p.bow_preload-p.spring_rise)<.002
    assert abs(leaf[0]-p.bow_preload)<.002
    assert min(pad.bounds[0]-(p.speaker_xy[1]-p.speaker_h/2),
               p.speaker_xy[1]+p.speaker_h/2-pad.bounds[2])>4.
    info={'method':'Sections of the oriented print STLs. Free parts. 0.05 mm stations from seated to 110 mm out, traversed in reverse during insertion. The shoulder uses the measured gate at its inner face and the outermost cabinet tangent as a conservative exit.',
          'limit':'Kinematic contact displacements. Neither insertion forces nor predictions of cycle life.',
          'fork_grille_side_and_comparison':pinch,'cam_bearings':eyes,
          'speaker_spring':{'centre_of_mass_inside_flat_contact_mm':round(edge_gap,3),
              'flat_first_key_tip_gaps_mm':initial,'end_take_up_mm':round(float(leaf[0]),4),
              'max_travel_under_moving_key_mm':round(float(leaf.max()),4),
              'second_key_entry_mm':geom['retention']['rocking_model']['bottom_first']['nose_to_foot_clearance_mm']}}
    (root/'checks/motion.json').write_text(json.dumps(info,indent=2)+'\n')
    print(info['fork_grille_side_and_comparison'],info['speaker_spring'])


if __name__=='__main__':
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('--root',type=Path,default=Path('build'))
    check(ap.parse_args().root)
