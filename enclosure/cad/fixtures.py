"""Simple, non-printing assembly gauges and representative envelope solids.

These intentionally replace small components with conservative keep-outs.
No PCB fabrication data is implied. All values are mm in the model.py frame.
"""
from model import P, X, Y, Z, O, box, cyl, yhole, rr, cut, unite, fillet, cq


def module(p=P):
    x,y=p.board_x,p.screen_y
    z0,z1=p.pcb_z,p.parts_z
    board=rr(x,y,p.pcb_w,p.pcb_h,3.50,z0,z1)
    board=cut(board,*[cyl(a,b,p.pcb_hole,z0-.2,z1+.2) for a,b in p.mount],
              cyl(*p.mic,1.9,z0-.1,z1+.1))
    glass=box(x,y,p.glass_w,p.pcb_h,p.glass_z,z0)
    # Keep the four mounting lands clear. This is a height envelope for the
    # electronics, with the buttons and port represented separately.
    hw=box(x+.35,y,p.pcb_w-15.8,p.pcb_h,z1,z1+p.component_height)
    usb=fillet(box(p.board_left+3.4,y,7.4,9.2,z1,z1+3.25),1.2,'|X')
    buttons=[cyl(a,b,2.7,z1,z1+2.55) for a,b in p.buttons]
    return {'pcb':board, 'lcd_stack':glass, 'components':hw, 'usb_c':usb,
            'boot':buttons[0],'reset':buttons[1]}


def audio_box(p=P):
    z=p.face+p.rim_standoff
    return rr(p.speaker_x,p.speaker_y,p.speaker_w,p.speaker_h,6.,z,z+p.speaker_t)


def audio_pad(p=P):
    return rr(p.speaker_x,p.speaker_y,p.speaker_w-8.,6.,1.,
              p.strap_z-p.pad_compressed,p.strap_z)


def service(p=P):
    x,y=p.socket
    elbow=box(x,y+2.75,8.2,10.5,p.parts_z,p.parts_z+10.5)
    # Model a complete 15 x 9 mm straight boot, including the insertion path.
    # Axis follows the USB receptacle, not the shell joint.
    plug=box(p.board_left-16.,p.screen_y,32.,15.,p.usb_z-4.5,p.usb_z+4.5)
    probe=[cyl(a,b,2.0,p.parts_z+2.55,p.depth+12.) for a,b in p.buttons]
    return {
        'active_window':box(0,p.screen_y,p.aa_w,p.aa_h,-12.,p.glass_z),
        'visible_window':box(0,p.screen_y,p.aa_w+1.,p.aa_h+1.,-12.,p.glass_z),
        'mic_airway':cyl(*p.mic,1.9,-12.,p.pcb_z),
        'usb_boot':plug,'speaker_plug':elbow,
        'boot_probe':probe[0],'reset_probe':probe[1],
    }


def screw_sets(p=P):
    """Screw head and shank envelopes. Shanks stop at the pilots' entrances.

    The intentional thread bite in the pilots is tested separately by depth.
    """
    result={}
    def screw(x,y,z,length,tag,direction=-1):
        # z is under the head. length here is FREE length only.
        head=cyl(x,y,4.9,z,z+2.0)
        shank=cyl(x,y,2.50,z-length,z)
        body=unite(head,shank)
        if direction==1:
            body=body.rotate((x,y,z),(x+1,y,z),180)
        result[tag]=body
    for i,(x,y) in enumerate(p.mount):
        screw(x,y,p.parts_z,p.pcb_t,'pcb_'+str(i))
    for i,(x,y) in enumerate(p.screws):
        screw(x,y,p.depth,p.back+.15,'rear_'+str(i))
    for i,(x,y) in enumerate(p.strap_xy):
        screw(x,y,p.strap_z+3.2,3.2,'clamp_'+str(i))
    for i,(x,y,*_) in enumerate(p.dials):
        screw(x,y,p.face,p.face,'dial_'+str(i))
    for i,x in enumerate(p.feet):
        for j,z in enumerate(p.foot_holes):
            result['foot_%d_%d'%(i,j)]=unite(
                yhole(x,z,4.9,p.bottom+3.2,p.bottom+5.2),
                yhole(x,z,2.5,p.bottom,p.bottom+3.2))
    return result
