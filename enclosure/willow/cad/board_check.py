"""Dimension cross-check against the ruler photograph and the exported STEP.
Photo-derived values are rounded. The original photograph is not distributed.
The camera scale differs between the ruler, LCD, silk screen and PCB planes.
Use the production drawing for feature coordinates. No image is required to run.
"""
from pathlib import Path
from argparse import ArgumentParser
from dataclasses import replace
from itertools import product
from math import radians,cos
import json
import cadquery as cq
from pine import P,box,cylinder,O,X
from fixtures import module,gauges

def check(root):
    report=json.loads((root/'checks/geometry.json').read_text())
    p=replace(P,**report['inputs_mm_except_angles'])
    # Match the board coordinate convention used by build.py to the desk STEP.
    inv=lambda s:s.translate((0,0,-p.floor*cos(radians(p.lean)))).rotate(O,X,90+p.lean)
    shapes=[inv(s) for s in cq.importers.importStep(str(root/'cad/Willow-PLA.step')).solids().vals()]
    assert len(shapes)==5 and all(s.isValid() for s in shapes)
    shells=sorted([s for s in shapes if s.BoundingBox().xlen>110],key=lambda s:s.BoundingBox().zmin)
    front,back=shells
    assert abs(front.BoundingBox().zmin)<.001 and abs(back.BoundingBox().zmax-p.depth)<.001
    gaps={}
    def measure(tag,shape,targets,low):
        d=min(shape.distance(t) for t in targets)
        assert d>=low,(tag,d,low)
        gaps[tag]=round(d,4)
    play=(p.hole-p.pin_d)/2
    cup=(p.cup_d-p.pin_d)/2
    # Chase the lead from the nominal socket up to 8 mm right of its center.
    # The photo shows the exit, not the socket. Include board thickness travel
    # and a conservative rectangular bound on the center play of board and cup.
    x,y=p.socket
    def plug(delta):
        return box(x+4,y+2.75,8.2+8+2*delta,10.5+2*delta,p.parts_z,p.pcb_seat+10.5)
    measure('speaker_connector_extended_against_back_and_keys',plug(play),[s for s in shapes if s!=front],.38)
    measure('speaker_connector_extended_against_front',plug(play+cup),[front],.32)
    # A return alongside the bow can lie inside this 3 mm envelope. The
    # original 3 x 3 mm wire corridor through the pocket is checked in build.py.
    measure('lead_turn_to_offset_exit',box(x+3.0,y,16.,3.,15.4,19.6),shapes,.4)
    # Closest points on a 1.9 mm MIC path, translated toward all four corners.
    for dx,dy in product((-1,1),repeat=2):
        off=(play+cup+.12)
        mic=cylinder(p.mic[0]+dx*off,p.mic[1]+dy*off,1.9,-6,p.pcb_z)
        measure(f'mic_{dx}_{dy}',mic,[front],.12)
    # Deliberately test a larger display shift than the measured one. Use the
    # full nominal lit rectangle and both sets of radial clearance on each axis.
    px=p.display-.30
    py=-.16
    screen=box(px,py,p.active[0]+2*(play+cup),p.active[1]+2*(play+cup),-9,p.face+p.glass_gap)
    measure('lit_screen_with_photo_offset_and_both_joint_clearances',screen,[front],.10)
    gl=module(p)['glass']
    for dx,dy in product((-1,1),repeat=2):
        q=gl.translate((dx*(play+cup),dy*(play+cup+.30),0))
        measure(f'glass_to_front_at_joint_extreme_{dx}_{dy}',q,[front],.36)
    # Fully seated 15 x 9 mm boot plus either end of the allowable PCB motion.
    for dz in [0,p.pcb_seat-p.parts_z]:
        for dy in [-play-cup,play+cup]:
            boot=gauges(p)['usb_boot'].translate((0,dy,dz))
            measure(f'usb_boot_{round(dy,2)}_{round(dz,2)}',boot,shells,.5)
    observations={
     'method':'Metric scale from 94 tick inliers, checked against 53 imperial subdivisions. Robust image gradients at LCD edges. Circle fits on the four printed mounting rings. These rings and a projective mapping to the nominal hole positions provide an approximate PCB plane. The ring-based PCB estimate is not an independent pitch measurement.',
     'scale_pixels_per_mm_full_photo':[37.605,37.693],
     'lit_display_mm':[73.4,48.8],'pcb_rough_mm':[101.2,54.1],
     'ring_based_pitch_rough_mm':[94.4,47.8],
     'apparent_lit_offset_from_nominal_mm_approx':[-.3,-.16],
     'microphone_relative_to_pcb_center_mm_approx':[46.8,17.4],
     'wire_exit_right_of_socket_mm_approx':6.4,
     'visible_usb_boot_width_mm_approx':10.8,
     'limitations':'Gross size and orientation only. A single photo cannot resolve submillimetre press fits, depth, USB body thickness, the back of the PCB or material shrinkage. Keep the nominal mounting pitch and check the hardware on plate 1.',
     'mechanical_drawing':'https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf'}
    result={'observed':observations,'nominal_board_mm':[p.pcb_w,p.pcb_h],'nominal_display_mm':p.active,
        'nominal_pitch_mm':p.hole_pitch,'modeled_routing_extra_width_mm':8,'checked_step_gaps_mm':gaps,
        'joint_play_per_side_mm':[play,cup]}
    (root/'checks/board.json').write_text(json.dumps(result,indent=2)+'\n')
    print('STEP comparison passed',gaps)

if __name__=='__main__':
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('--root',type=Path,default=Path('build'))
    check(ap.parse_args().root)

