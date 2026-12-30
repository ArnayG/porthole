"""Generate the three-page US Letter assembly guide with a true-size alignment template.
All drawings use the exported CAD parameters. The diagrams highlight parts in amber.
"""
from pathlib import Path
from argparse import ArgumentParser
import json
from PIL import Image
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import simpleSplit
from pypdf import PdfReader

parser=ArgumentParser(description=__doc__)
parser.add_argument('--root',type=Path,default=Path('build'))
args=parser.parse_args()
root=args.root
q=json.loads((root/'checks/geometry.json').read_text())
p=q['inputs_mm_except_angles']
assert (p['speaker_w'],p['speaker_h'],p['speaker_t'])==(40.5,28.5,10.5),'Update the text for different hardware'
pic=root/'preview'
output=root/'output/pdf'
output.mkdir(exist_ok=True,parents=True)
path=output/'Willow-guide.pdf'
W,H=612,792
c=Canvas(str(path),pagesize=(W,H),pageCompression=1,invariant=True)
c.setAuthor('Willow')
c.setTitle('Willow   /   Print, test and assemble')
c.setSubject('ES3C35P screwless enclosure | X1 Carbon 0.6 mm PLA')
A=Path('/System/Library/Fonts/Avenir Next.ttc')
G=Path('/System/Library/Fonts/Supplemental/Georgia Bold.ttf')
body,bold,heavy,serif='Helvetica','Helvetica-Bold','Helvetica-Bold','Times-Bold'
if A.is_file():
    body,bold,heavy='Body','Demi','Bold'
    for i,name in [(5,body),(2,bold),(0,heavy)]:
        pdfmetrics.registerFont(TTFont(name,str(A),subfontIndex=i))
if G.is_file():
    serif='Display'
    pdfmetrics.registerFont(TTFont(serif,str(G)))
pine=HexColor('#0C4234')
ink=HexColor('#193D34')
muted=HexColor('#475D55')
accent=HexColor('#A23822')
thin=HexColor('#CFD7CC')
paper=HexColor('#FFFDF7')
panel=HexColor('#F0F2E8')
soft=HexColor('#E4EDE4')
white=HexColor('#FFFFFF')
def tx(x,y,s,font=body,size=11,cx=ink,anchor='left',limit=None):
    if limit is not None:assert pdfmetrics.stringWidth(s,font,size)<=limit,(s,pdfmetrics.stringWidth(s,font,size),limit)
    c.setFont(font,size);c.setFillColor(cx)
    {'left':c.drawString,'right':c.drawRightString,'center':c.drawCentredString}[anchor](x,H-y,s)
def para(x,y,w,s,maxy,size=10.5,leading=14.0,face=body,color=ink):
    lines=simpleSplit(s,face,size,w)
    end=y+(len(lines)-1)*leading
    if end>maxy+.1:raise ValueError(('Paragraph exceeds its box',s[:43],len(lines),end-maxy))
    for i,v in enumerate(lines):tx(x,y+i*leading,v,face,size,color,limit=w+.1)
    return end
def rect(x,y,w,h,color,r=9):
    c.setFillColor(color);c.roundRect(x,H-y-h,w,h,r,fill=1,stroke=0)
def rule(y,x=34,w=544):
    c.setLineWidth(.65);c.setStrokeColor(thin);c.line(x,H-y,x+w,H-y)
def label(x,y,s):tx(x,y,s,heavy,8.7,accent)
def art(tag,x,y,w,h,field=None,r=9):
    file=pic/(tag+'.png')
    with Image.open(file) as i:
        a,b=i.size
    scale=min(w/a,h/b)
    u,v=a*scale,b*scale
    if field is not None:rect(x,y,w,h,field,r)
    c.saveState()
    pth=c.beginPath();pth.roundRect(x,H-y-h,w,h,r);c.clipPath(pth,stroke=0)
    c.drawImage(str(file),x+(w-u)/2,H-y-(h+v)/2,u,v,mask='auto')
    c.restoreState()
def begin(i,section,heading,kicker):
    rect(0,0,W,H,paper,0)
    tx(34,31,'W I L L O W     /     E S 3 C 3 5 P',heavy,9.2,pine)
    tx(578,31,section.upper()+'     /     0'+str(i)+'   OF   03',bold,9.1,muted,'right')
    rule(43)
    tx(34,85,heading,serif,29 if i>1 else 38,pine)
    if kicker:tx(35,106,kicker,body,10.6,muted,limit=542)
def finish(left,right=''):
    rule(746);tx(34,765,left,body,9,muted,limit=440)
    if right:tx(578,765,right,bold,9,pine,'right')
    c.showPage()
def step(x,y,num,s):
    c.setFillColor(pine);c.circle(x+8.3,H-y+4.5,8.3,stroke=0,fill=1)
    tx(x+8.3,y-1.1,str(num),heavy,9.4,white,'center')
    tx(x+23,y,s,heavy,13.2,pine)

begin(1,'Print','Willow','')
tx(578,81,'A screwless home for your 3.5-inch display',bold,13,pine,'right')
art('Willow',34,109,315,224,r=12)
label(367,128,'WHAT TO HAVE READY')
para(367,150,211,'Your ES3C35P board, its wired speaker, a straight USB-C cable and PLA. The keys, speaker spring and release tool all print on the same plate as the case.',221,size=10.8,leading=14.6)
tx(367,250,'115.2 × 82.1 × 42.9 mm',heavy,15.2,pine)
tx(367,267,'Width × height × depth, including feet',body,9.9,muted)
tx(367,293,'40.5 × 28.5 × 10.5 mm',heavy,15.2,pine)
tx(367,310,'Measured speaker housing',body,9.9,muted)
tx(34,373,'Open the 3MF as a project',serif,20,pine)
para(34,395,542,'Check the loaded PLA and build plate before slicing. Keep the saved layout at 100% scale. Slice the fit checks first. If they pass, select plate 2 for the whole case.',418,11.2,15)
for x,tag,txt,desc in [(34,'plate_1','01   Fit checks','Eight parts test the pins, USB plug, speaker, spring and latch. Keep the release tool.'),
                       (314,'plate_2','02   Full case','Seven parts include both shells, three keys, one spring and a pick. One key is a spare.')]:
    rect(x,440,264,126,panel)
    art(tag,x+2,446,114,114,r=0)
    tx(x+121,466,txt,heavy,13,pine)
    para(x+121,487,132,desc,553,10.1,13.1)
label(34,598,'X1 CARBON     /     0.6 mm NOZZLE     /     GENERIC PLA')
rule(608)
for i,(t,b) in enumerate([('Layer and line','0.20 mm layers, including the first. Standard line width is 0.62 mm.'),
                        ('Strength','Four walls, five top and bottom layers, 15% gyroid infill.'),
                        ('Build surface','Textured PEI, 5 mm outer brim, no supports. Leave both shells face down.')]):
    y=628+i*24
    tx(34,y,t,heavy,10.5,pine)
    tx(147,y,b,body,10.4,ink,limit=432)
rule(689)
para(34,708,539,'The supplied project still needs slicing. The digital checks passed. Use plate 1 to confirm the physical fit before committing to the cabinet.',732,10.3,13.4,body,muted)
finish('No screws, inserts, glue or foam are needed.','Next    /    Check the fit')


begin(2,'Plate 1','Try the fit pieces','Let the PLA cool. Remove the brims and clear strings from the slots, tunnels and split ends.')
art('Gauge',34,125,218,157,panel)
step(270,145,1,'Check both pins and the cable')
para(270,168,307,'Unplug the cable at both ends. Set the narrow strip pins up. Support the far end of the board and lower its USB end onto both pins, glass up.',206)
para(270,222,307,'Place the notched strip over the pins. Hold the strips together. A straight plug up to 15 × 9 mm should seat fully without forcing the board or glass. Remove the cable and strips.',280)
rule(299)
art('Fit',34,319,218,151,panel)
step(270,332,2,'Seat the speaker')
para(270,353,308,'Lay the T-shaped cradle with the long track at the top. Put the speaker face down, lead left. Rest the spring pad on the rigid back with both ends between the guides.',407)
step(270,427,3,'Try both keys')
para(270,448,308,'Aim each solid tip left with the humps down. Center one key through the lower loops. Seat the lid in the square bay, loop down. Slide the upper key in from the right until the fork catches.',503)
tx(34,488,'Amber marks movable parts.',bold,9.5,muted)
rect(34,513,544,54,soft)
para(46,532,520,'The lid should hold and the speaker should sit snugly. Use the thin pick in the left hole to release the upper key. Slide the loose lower key out. Stop if anything binds, turns white or presses on the cone.',559,10.3,13.5,bold)
# A true-size outline with the nominal hole and display positions.
mm=72/25.4
def outline(x,y,w,h,r,color,fill=None,thick=.65):
    c.setStrokeColor(color);c.setLineWidth(thick)
    if fill:c.setFillColor(fill)
    c.roundRect(x-w*mm/2,H-y-h*mm/2,w*mm,h*mm,r*mm,fill=bool(fill),stroke=1)
cx,cy=34+p['pcb_w']*mm/2,657.5
outline(cx,cy,p['pcb_w'],p['pcb_h'],3.50,pine)
outline(cx,cy,p['glass_w'],p['pcb_h'],.1,thin)
dx=p['pcb_w']/2-p['display_inset']-p['active'][0]/2
outline(cx+dx*mm,cy,*p['active'],.15,muted)
for i in (-1,1):
    for j in (-1,1):
        x=cx+i*p['hole_pitch'][0]*mm/2;y=cy+j*p['hole_pitch'][1]*mm/2
        c.setStrokeColor(pine);c.setLineWidth(.65);c.circle(x,H-y,p['hole']*mm/2,fill=0)
        c.setLineWidth(.35);c.line(x-6,H-y,x+6,H-y);c.line(x,H-y-6,x,H-y+6)
x=cx+(p['pcb_w']/2-3.94)*mm;y=cy+(p['pcb_h']/2-9.82)*mm
c.setStrokeColor(accent);c.setLineWidth(.7);c.circle(x,H-y,.95*mm,fill=0)
c.saveState();c.translate(50,H-cy);c.rotate(90);c.setFont(heavy,8.6);c.setFillColor(pine);c.drawCentredString(0,0,'USB-C');c.restoreState()
tx(cx+dx*mm,cy-14,'101.5 × 54.5 mm board',heavy,10.2,pine,'center')
tx(cx+dx*mm,cy+3,'94.5 × 47.9 mm hole spacing',body,9.1,muted,'center')
tx(cx+dx*mm,cy+19,'73.44 × 48.96 mm lit area',body,9.1,muted,'center')
label(345,604,'OPTIONAL SIZE CHECK')
para(345,626,229,'Print this page at actual size. Verify the line below with a ruler, then compare the four mounting holes. View the board from the front, USB-C left and MIC at lower right.',691,10.5,14.2)
x=345;y=H-711
c.setStrokeColor(pine);c.setLineWidth(.85)
c.line(x,y,x+50*mm,y)
for i in range(6):c.line(x+10*i*mm,y-3,x+10*i*mm,y+(5 if i in (0,5)else 1))
tx(x+50*mm+10,714,'50 mm',heavy,10,pine)
c.linkURL('https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf',(34,H-774,317,H-751),relative=0)
finish('Reference    /    LCDwiki ES3C35P dimension drawing, revision 1.0','Next    /    Assemble')

begin(3,'Plate 2','Assemble and reopen','Keep power disconnected. Work with the rear grille down and both feet toward you.')
rect(34,122,544,93,panel)
art('Keys',40,125,246,81)
label(297,143,'KEY ABOVE   /   RELEASE PICK BELOW')
para(297,161,269,'Insert the solid tip first. The long straight edge faces the screen and the two humps face the grille. Keep the split fork at the right.',206,10.4,13.7,bold)
for x,tag in [(34,'Inside'),(314,'Board')]:art(tag,x,228,264,157)
step(34,407,1,'Speaker and spring')
step(314,407,2,'Board and front')
para(34,427,262,'Place the speaker face down, lead left. Rest the spring pad on its hard back. Tuck the lead beside the spring and plug it into SPEAKER as you hold the board above the case.',487,10.2,13.3)
para(314,427,264,'Lower the board glass up over all four pins. USB-C goes left and MIC at lower right. Leave the microSD slot empty. Fit the front straight down, keeping the wires clear.',487,10.2,13.3)
for x,tag in [(34,'Slide'),(314,'Release')]:art(tag,x,491,264,151)
step(34,659,3,'Lock from the right')
step(314,659,4,'Open from the left')
para(34,679,262,'Hold the rims together. Slide in the lower key, then the upper. Nudge each fork home with the wide end of the pick. Press only on the frame. When both keys hold, plug in USB-C.',738,10.2,13.3)
para(314,679,264,'Unplug. In the small holes above and below USB-C, push each key 9 to 10 mm right with the thin pick. Pull the forks free. Lift the front gently. The speaker is still connected.',738,10.2,13.3)
finish('Viewed from the back, BOOT is above RESET on the right. Press gently with the thin pick.','Dial is decorative')
c.save()
reader=PdfReader(path)
assert len(reader.pages)==3
text=' '.join(' '.join(page.extract_text().split())for page in reader.pages)
assert 'Leave the microSD slot empty.' in text and 'PETG' not in text
for page in reader.pages:
    assert float(page.mediabox.width)==W and float(page.mediabox.height)==H
print(path,len(text),'characters, three US Letter pages')


# Check vector positions from the saved PDF, independent of the drawing calls.
segments=[]
origin=None
for val,op in reader.pages[1].get_contents().operations:
    if op==b'm':origin=tuple(float(a) for a in val)
    if op==b'l' and origin is not None:
        to=tuple(float(a) for a in val)
        if abs(origin[1]-to[1])<.001:segments.append((origin[0],to[0],to[1]))
        origin=to
bars=[(x1-x0)*25.4/72 for x0,x1,y in segments if abs(x0-345)<.002 and abs(y-81)<.002]
assert len(bars)==1 and abs(bars[0]-50)<.001
marks=[((x0+x1)*.5,y) for x0,x1,y in segments if abs(x1-x0-12.)<.001]
assert len(marks)==4
def extent(j):
    v=[t[j]for t in marks]
    return (max(v)-min(v))*25.4/72
assert abs(extent(0)-94.5)<.001 and abs(extent(1)-47.9)<.001
print('Verified page 2 coordinates',round(bars[0],3),round(extent(0),3),round(extent(1),3))
