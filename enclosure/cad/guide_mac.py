"""Two-sided, actual-size paper check and visual assembly guide for the receiver."""
from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.lib.pagesizes import letter
from reportlab.lib.colors import HexColor
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import simpleSplit
from math import pi,sin,cos
root=Path(__file__).resolve().parents[1]
rd=root/'preview'
for name,f in [('sans','Arial'),('bold','Arial Bold'),('serif','Georgia Bold'),('din','DIN Alternate Bold')]:
    fm.registerFont(TTFont(name,'/System/Library/Fonts/Supplemental/'+f+'.ttf'))
c=canvas.Canvas(str(root/'Build-guide.pdf'),pagesize=letter,pageCompression=1,invariant=1)
c.setTitle('Porthole 35  /  Fit and assembly')
c.setAuthor('Porthole')
c.setCreator('Porthole 35')
c.setSubject('ES3C35P tabletop enclosure • Gray PETG • Full-size component checks')
W,H=letter[0]/mm,letter[1]/mm
L,R=14.5,W-14.5
ink='#142F39';body='#243F48';dim='#475E66';teal='#006F71';sun='#AF4A20';pale='#EAF5F3';paper='#F5F7F5';rule='#B5C4C3';amber='#FBEEE2'
def text(x,y,s,size=10,font='sans',color=ink,align='left',angle=0):
    c.saveState();c.setFont(font,size);c.setFillColor(HexColor(color))
    c.translate(x*mm,(H-y)*mm);c.rotate(angle)
    {'left':c.drawString,'right':c.drawRightString,'center':c.drawCentredString}[align](0,0,s)
    c.restoreState()
def para(x,y,s,w=85,size=9.5,color=body,font='sans',lead=4.35,check=0):
    lines=simpleSplit(s,font,size,w*mm)
    for i,row in enumerate(lines):text(x,y+i*lead,row,size,font,color)
    if check and len(lines)>check:print('OVER',x,y,len(lines),'/',check,lines)
    return y+len(lines)*lead
def line(x,y,x2,y2,color=rule,t=.25,dash=None):
    c.saveState();c.setLineWidth(t*mm);c.setStrokeColor(HexColor(color))
    if dash:c.setDash(*[q*mm for q in dash])
    c.line(x*mm,(H-y)*mm,x2*mm,(H-y2)*mm);c.restoreState()
def rect(x,y,w,h,r=0,stroke=None,fill=None,t=.25,dash=None):
    c.saveState();c.setLineWidth(t*mm)
    if dash:c.setDash(*[q*mm for q in dash])
    if stroke:c.setStrokeColor(HexColor(stroke))
    if fill:c.setFillColor(HexColor(fill))
    c.roundRect(x*mm,(H-y-h)*mm,w*mm,h*mm,r*mm,stroke=bool(stroke),fill=bool(fill));c.restoreState()
def disk(x,y,r,stroke=None,fill=None,t=.25):
    c.saveState();c.setLineWidth(t*mm)
    if stroke:c.setStrokeColor(HexColor(stroke))
    if fill:c.setFillColor(HexColor(fill))
    c.circle(x*mm,(H-y)*mm,r*mm,stroke=bool(stroke),fill=bool(fill));c.restoreState()
def image(name,x,y,w,h,transparent=False):
    c.drawImage(str(rd/name),x*mm,(H-y-h)*mm,w*mm,h*mm,preserveAspectRatio=True,
                anchor='c',mask='auto' if transparent else None)
def label(x,y,s,color=teal):
    text(x,y,s,10.2,'din',color)
def head(n,title,sub):
    line(L,20,R,20,ink,.35)
    rect(L,11.2,9,6.4,1.45,teal,None,.55)
    rect(L+1.2,12.5,4.85,3.62,.7,teal,None,.35)
    disk(L+7.45,13.4,.5,fill=teal);disk(L+7.45,15.25,.5,fill=teal)
    line(L+3,9.55,L+4.5,11.35,teal,.48);line(L+4.5,11.35,L+6,9.55,teal,.48)
    text(L+12.7,16.8,'PORTHOLE  35',13,'din',ink)
    text(R,16.6,f'ES3C35P     /     GRAY PETG      •      {n}   OF   2',9.6,'din',dim,'right')
    text(L,32.5,title,23,'serif')
    text(L,40.0,sub,10.,'sans',dim)
def foot(n):
    line(L,263.3,R,263.3,rule,.28)
    text(L,269.,'PORTHOLE  35    /    ES3C35P    /    REV  01',9.,'din',dim)
    text(R,269.,'CAD CHECKED   •   PHYSICAL FIT PENDING',9.,'din',sun,'right')
    c.showPage()
def number(x,y,n):
    disk(x,y,3.25,fill=teal);text(x,y+1.18,str(n),9.5,'bold','#FFFFFF','center')
def hd(x1,x2,y,tag,ref=None):
    if ref!=None:
        for a in (x1,x2):line(a,ref,a,y+(1.1 if y>ref else -1.1),dim,.17)
    d=fm.stringWidth(tag,'din',8.6)/mm/2+1.1
    mid=(x1+x2)/2
    line(x1,y,mid-d,y,dim,.2);line(mid+d,y,x2,y,dim,.2)
    for a in [x1,x2]:line(a-1.,y+1.,a+1.,y-1.,dim,.22)
    text(mid,y+1.,tag,8.6,'din',dim,'center')
def vd(y1,y2,x,tag,ref):
    for a in (y1,y2):line(ref,a,x+(1 if x>ref else -1),a,dim,.17)
    d=fm.stringWidth(tag,'din',8.6)/mm/2+1.
    m=(y1+y2)/2
    line(x,y1,x,m-d,dim,.2);line(x,m+d,x,y2,dim,.2)
    for a in (y1,y2):line(x-1,a+1,x+1,a-1,dim,.22)
    text(x+1.0,m,tag,8.6,'din',dim,'center',90)
def tinytitle(x,y,s):
    text(x,y,s,11,'bold',ink)
def ruleline(y):line(L,y,R,y,rule,.28)

head(1,'Check the fit first','Print this page at actual size. Disable scaling and measure the 50 mm line before using the outlines.')
# Actual size part elevations, viewed through the front.
label(L,51.,'01    FRONT OF BOARD   /   1:1')
text(130.7,51.,'LCDwiki V1.0  ↗'.replace('  ↗',''),8.45,'sans',dim,'right')
c.linkURL('https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf',
          (102*mm,(H-52.)*mm,130.7*mm,(H-47.)*mm),relative=0,thickness=0)
c.linkURL('https://polyzon.org/en/model/thingiverse/tv-7420392?r=6519tYfFzqI-pGT3',
          (139.*mm,(H-104.)*mm,180.*mm,(H-99.)*mm),relative=0,thickness=0)
text(137,51.,'02    SPEAKER   /   1:1',10.2,'din',teal)
x,y=23.,65.;w,h=101.5,54.5
rect(x,y,w,h,3.5,ink,paper,.32)
rect(x+9.25,y,83.,54.5,0,dim,'#E1E9E9',.19)
xc=x+53.38;yc=y+h/2
rect(xc-38.34,yc-26.1,76.68,52.2,1.55,teal,None,.33,[1.4,.8])
rect(xc-36.72,yc-24.48,73.44,48.96,0,ink,'#FFFFFF',.22)
for xx in (x+3.5,x+98.0):
    for yy in (y+3.3,y+h-3.3):
        disk(xx,yy,1.6,ink,'#FFFFFF',.27)
        line(xx,yy-2.4,xx,yy+2.4,dim,.13);line(xx-2.4,yy,xx+2.4,yy,dim,.13)
disk(x+101.5-3.94,y+54.5-9.82,.95,teal,'#FFFFFF',.25)
text(x+97.6,y+41.3,'MIC',6.1,'bold',teal,'center')
rect(x-.35,yc-4.6,6.85,9.2,.4,dim,None,.2,[.8,.65])
text(x+4.22,yc,'USB-C',6.75,'din',ink,'center',90)
text(xc,yc-4.5,'480 × 320',15,'serif',ink,'center')
text(xc,yc+2,'73.44 × 48.96 mm active',9.1,'sans',body,'center')
line(xc-26.,yc+9.,xc-20,yc+9.,teal,.5,[1.3,.8])
text(xc-17.7,yc+10.0,'76.68 × 52.20 mm opening',8.5,'sans',teal)
hd(x,x+w,y-6.8,'101.50',y-.35)
hd(x+3.5,x+98.,y+h+7.2,'94.50',y+h-1.)
vd(y,y+h,16.9,'54.50',x-.35);vd(y+3.3,y+51.2,130.7,'47.90',x+w-.7)
sx,sy=146.,65.
rect(sx-.90,sy-.90,42.3,30.3,1.2,teal,pale,.25,[1.5,.75])
rect(sx,sy,40.5,28.5,5.8,ink,'#FFFFFF',.3)
rect(sx+2.5,sy+2.4,35.5,23.7,10.8,rule,paper,.3)
text(sx+20.25,sy+13.0,'40.5 × 28.5',10,'bold',ink,'center')
text(sx+20.25,sy+18.0,'10 mm deep',8.4,'sans',dim,'center')
hd(sx,sx+40.5,58.2,'40.50',sy-1.1);vd(sy,sy+28.5,193.25,'28.50',sx+41.6)
text(140,103,'ASSUMED KIT SIZE',9.75,'din',sun)
para(140,109.,'Measure the rigid box, rim and lead exit. The dashed bay allows 0.9 mm on each side.',60.,9.2,lead=4.1,check=4)
ruleline(134.)
label(L,142.5,'03    TRY THE TWO SAMPLES')
label(115,142.5,'04    PRINT THE PARTS')
tinytitle(L,151.,'USB end')
para(L,157.,'Print Fit-check.3mf. Try the two left screws in test_USBC. Support the far end of the PCB. Check the glass clears the plastic and your cable boot fits inside the rim.',89.,check=4)
tinytitle(L,178.,'Speaker pocket')
para(L,184.,'Place the cone toward the slots in test_speaker. Add a foam strip on the back and fit clamp 06. Check the cone is free, the leads can exit and the box stays still.',89.,check=4)
tinytitle(115.,151.,'Gray PETG, 0.4 mm nozzle')
para(115.,157.,'Use 0.20 mm layers, four walls, five top and bottom layers, 15% gyroid and no supports. Keep the exported orientations and original scale.',85.5,check=4)
tinytitle(115.,178.,'Plate or individual STLs')
para(115.,184.,'Use the 256 mm 3MF or print 01–06 once each, foot 07 twice, aerial 08 if wanted and two optional keys 09. The clamp from the test can be reused.',85.5,check=4)
ruleline(203.)
label(L,211.,'05    HARDWARE')
for xx,yy,tag,ds in [(L,219.,'4 × M2.5 × 6 mm','PCB posts only'),(L,226.2,'12 × M2.5 × 8 mm','2 dials, 2 clamp, 4 feet, 4 rear'),
                       (L,233.4,'Soft foam','About 32 × 6 × 2 mm for the speaker'),(L,240.6,'Thin mounting tape','Visor only, about 0.15 mm thick')]:
    text(xx,yy,tag,9.3,'bold');text(xx+36.,yy,ds,9.2,'sans',body)
para(121.,218.7,'Use blunt pan-head screws with heads no larger than Ø4.9 × 2 mm. Test the 2.15 mm pilot in a sample. Start threads by hand or pre-tap M2.5 × 0.45. Stop if the plastic bulges.',79.,9.0,lead=4.12,check=6)
line(L,254.,L+50.,254.,ink,.34)
for i in range(11):line(L+i*5,254.,L+i*5,254.-(3 if i%2==0 else 1.6),ink,.32)
text(L+53.,255.,'50 mm',9.55,'din',ink)
text(R,255.,'All dimensions in mm   /   Outlines on this page only are full size.',9.2,'sans',dim,'right')
foot(1)

head(2,'Assemble the cabinet','Keep power disconnected during assembly. Protect the visor and dials on a folded cloth.')
image('Inside.png',8.3,44.,111.,111.,True)
text(63.8,154.4,'INSIDE THE FACE   /   USB-C ON YOUR RIGHT',9.25,'din',teal,'center')
def step(n,x,y,title,copy,w,rows):
    number(x+3.25,y-.9,n)
    text(x+9.2,y+.22,title,10.5,'bold')
    para(x+9.2,y+6.,copy,w-9.35,9.3,lead=4.2,check=rows)
step(1,118.,54.,'Trim and dials','Fit the two dials with 8 mm screws from inside. Tape on the visor with its wordmark at the bottom. Align the small mic holes.',83.,5)
step(2,118.,86.,'Display board','Porthole runs without an SD card. Connect the speaker. Put the PCB on the four posts with USB at the notch. Snug four 6 mm screws evenly. The glass must not carry the load.',83.,6)
step(3,118.,122.,'Speaker','Seat the speaker as tested. Route wires through the fence gap. Add foam under the clamp and fasten with two 8 mm screws. Keep the cone clear.',83.,5)
ruleline(160.)
step(4,L,170.,'Stand and cover','Use two 8 mm screws per foot. The tall ends face forward. Guide the back over the four posts, keep wiring clear and close with four 8 mm screws. Drop the aerial into the two top slots.',91.,5)
step(5,111.,170.,'Power and access','Connect USB-C on the left when facing the glass. Check sound and touch at all four corners. Press BOOT and RESET gently with keys 09 through the labeled tubes. Remove the keys afterward.',90.,5)
image('USB-C.jpg',L,198.,72.36,54.27)
image('Rear.jpg',89.86,198.,54.27,54.27)
image('Without-aerial.jpg',147.13,198.,54.27,54.27)
text(L,257.2,'USB-C    /    LEFT SIDE',8.6,'din',dim)
text(89.86,257.2,'REAR SERVICE PORTS',8.6,'din',dim)
text(147.13,257.2,'WITHOUT AERIAL',8.6,'din',dim)
foot(2)
c.save()
