"""Three-page Letter guide for the supplied hardware dimensions. Draw the hardware references at their exact sizes."""
from pathlib import Path
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import simpleSplit
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import mm
from pine import P
from reportlab.lib.utils import ImageReader
import json
from tempfile import TemporaryDirectory
from subprocess import run


ROOT=Path(__file__).resolve().parents[1]
for key,name in [("body","Arial"),("bold","Arial Bold"),("title","Georgia Bold"),("tag","DIN Alternate Bold")]:
    pdfmetrics.registerFont(TTFont(key,"/System/Library/Fonts/Supplemental/"+name+".ttf"))
c=Canvas(str(ROOT/"Pine-Snap-guide.pdf"),pagesize=letter,invariant=1,pageCompression=1)
c.setTitle("Porthole • Pine Snap")
c.setAuthor("Porthole")
c.setCreator("Porthole 35")
W,H=letter
ink="#102F2A"
pine="#034638"
charcoal="#203E38"
muted="#485F59"
rust="#96411F"
hair="#A8BEB6"
white="#FFFFFF"


def text(x,y,s,font="body",pt=10,color=charcoal,align="left"):
    full=pdfmetrics.stringWidth(s,font,pt)
    a = x-({"left":0,"right":1,"center":.5}[align])*full
    assert 30<a and a+full<582,(x,y,s)
    c.setFont(font,pt)
    c.setFillColor(HexColor(color))
    draw={"left":c.drawString,"right":c.drawRightString,"center":c.drawCentredString}[align]
    draw(x,H-y,s)


def paragraph(x,y,s,width,rows,pt=10.3,lead=13.4,color=charcoal):
    lines=simpleSplit(s,"body",pt,width)
    assert len(lines)<=rows,(y,lines)
    for i,line in enumerate(lines):text(x,y+i*lead,line,"body",pt,color)


def line(x1,y1,x2,y2,col=hair,width=.6):
    c.setStrokeColor(HexColor(col))
    c.setLineWidth(width)
    c.line(x1,H-y1,x2,H-y2)



def photo(name,x,y,w):
    f=ROOT/"preview"/(name+".jpg")
    if not f.exists():
        f=f.with_suffix(".png")
    # Store full-resolution JPEGs for print. Preserve the original PNG files.
    if f.suffix=='.png':
        with TemporaryDirectory() as tmp:
            out=Path(tmp)/(name+".jpg")
            run(["sips","-s","format","jpeg","-s","formatOptions","94",
                 str(f),"--out",str(out)],capture_output=True,check=True)
            pic=ImageReader(str(out))
            c.drawImage(pic,x,H-y-w*pic.getSize()[1]/pic.getSize()[0],
                        width=w,height=w*pic.getSize()[1]/pic.getSize()[0])
            return w*pic.getSize()[1]/pic.getSize()[0]
    pic=ImageReader(str(f))
    a,b=pic.getSize()
    h=w*b/a
    c.drawImage(pic,x,H-y-h,width=w,height=h)
    return h


def arrow(x,y,ex,ey,col=rust,weight=1.9):
    from math import atan2,sin,cos
    a=atan2(ey-y,ex-x)
    line(x,y,ex,ey,col,weight)
    for side in (-1,1):
        line(ex,ey,ex-6.5*cos(a+.57*side),ey-6.5*sin(a+.57*side),col,weight)


def label(x,y,s):
    text(x,y,s,"tag",11,rust)


def header(i,title,note):
    c.bookmarkPage(str(i))
    c.addOutlineEntry(title,str(i))
    text(36,34,"P O R T H O L E     /     P I N E   S N A P","tag",12,pine)
    text(576,34,"HOSYOND ES3C35P     •     X1 CARBON     /     0.6 MM","tag",10.7,muted,"right")
    line(36,45,576,45,pine,.9)
    text(36,80,title,"title",26,ink)
    text(576,78,f"{i}  /  3","tag",13,pine,"right")
    text(36,101,note,"body",10.5,muted)


def foot(left,right,url):
    line(36,744,576,744)
    text(36,761,left,"tag",10.5,muted)
    text(576,761,right,"tag",10.5,pine,"right")
    if url.startswith("https://"):
        c.linkURL(url,(380,H-771,579,H-746),relative=0,thickness=0)
    else:
        c.linkRect("",url,(380,H-771,579,H-746),relative=0,thickness=0)
    c.showPage()


def step(x,y,n,title):
    c.setFillColor(HexColor(pine))
    c.circle(x+8.7,H-y+4,8.7,fill=1,stroke=0)
    text(x+8.7,y-.3,str(n),"bold",10,white,"center")
    text(x+23,y,title,"bold",12,ink)


def pattern():
    # Landscape board as seen by the user. Target marks are hole centres.
    p=P
    x0,y0=39.,556.
    def x(q):return x0+(q-p.left)*mm
    def y(q):return H-y0-(q+p.pcb_h/2)*mm
    c.setLineWidth(.85)
    c.setStrokeColor(HexColor(pine))
    c.roundRect(x0,y(p.pcb_h/2),p.pcb_w*mm,p.pcb_h*mm,3.5*mm,fill=0)
    c.setStrokeColor(HexColor(hair))
    c.setLineWidth(.5)
    c.rect(x(p.board_x-p.glass_w/2),y(p.pcb_h/2),p.glass_w*mm,p.pcb_h*mm)
    c.setStrokeColor(HexColor(pine))
    c.setDash([2,2])
    c.rect(x(p.display-p.active[0]/2),y(p.active[1]/2),p.active[0]*mm,p.active[1]*mm)
    c.setDash()
    for a,b in p.mounts:
        c.circle(x(a),y(b),p.hole*mm/2)
        c.line(x(a)-7,y(b),x(a)+7,y(b))
        c.line(x(a),y(b)-7,x(a),y(b)+7)
    c.circle(x(p.mic[0]),y(p.mic[1]),.95*mm)
    line(x0,627,x0,640,rust,3.)
    c.saveState()
    c.translate(x0+14,H-633)
    c.rotate(90)
    c.setFillColor(HexColor(rust))
    c.setFont("tag",9)
    c.drawCentredString(0,0,"USB-C")
    c.restoreState()
    text(x(p.display),623,"101.5 × 54.5 mm board","bold",12,pine,"center")
    text(x(p.display),641,"94.5 × 47.9 mm hole spacing","body",10,muted,"center")
    text(x(p.display),658,"Glass facing you  •  USB-C on the left","body",9.3,muted,"center")
    text(x(p.mic[0]),672,"MIC","tag",8.5,rust,"center")
    mid=456.
    # Outside envelope of the assumed speaker housing.
    c.setLineWidth(.85)
    c.setStrokeColor(HexColor(pine))
    c.roundRect(mid-p.speaker_w*mm/2,H-y0-p.speaker_h*mm,p.speaker_w*mm,p.speaker_h*mm,
                5.5*mm,fill=0)
    text(mid,593,"40.5 × 28.5 mm","bold",11,pine,"center")
    text(mid,610,"10 mm thick","body",10,muted,"center")
    text(mid,651,"Assumed speaker housing","body",9.8,rust,"center")
    half=25*mm
    line(mid-half,684,mid+half,684,pine,.9)
    for idx in range(6):
        a=mid-half+idx*10*mm
        line(a,678,a,689 if idx in (0,5) else 684,pine,.8)
    text(mid,705,"50 mm scale check","bold",10,pine,"center")

jobs=json.loads((ROOT/"checks/slicing.json").read_text())["jobs"]


def estimate(name):
    j=jobs[name]
    t=j['total_time'].split()
    mins=int(t[1][:-1])
    duration=t[0][:-1]+" h"+(f" {mins} min" if mins else "")
    return f"{j['filament_g']:.2f} g    /    {duration}"


header(1,"Print the Pine TV","114 mm wide   ×   80.9 mm tall   ×   41.6 mm deep      /      4.5° tilt      /      Pine green PETG")
photo("Pine",36,119,274)
label(331,130,"WHAT GOES INSIDE")
paragraph(331,149,"Use the ES3C35P 3.5-inch touchscreen, its wired speaker and a straight USB-C cable. The two keys hold the case together and trap the spring against the speaker.",244,4)
paragraph(331,217,"The board sits on four printed pins. No screws, inserts, foam or adhesive are needed.",244,3)
label(331,260,"PRINTER SETUP")
paragraph(331,279,"X1 Carbon • 0.6 mm • 0.24 mm layers. Generic PETG on textured PEI. Place both shells exterior down. No supports or brim.",244,4)

line(36,342,576,342,pine,.8)
text(36,364,"01    Fit-X1C-0.6.3mf","bold",12,ink)
text(576,364,estimate("Fit-check"),"tag",12.7,pine,"right")
paragraph(36,381,"Start with the eight test pieces. Page 2 shows how to try the latch, speaker and cable on your hardware.",539,2)
line(36,396,576,396)
text(36,416,"02    Pine-Snap-X1C-0.6.3mf","bold",12,ink)
text(576,416,estimate("Pine"),"tag",12.7,pine,"right")
paragraph(36,433,"Print one front, one back, three identical keys, a speaker spring and a pick. Install two keys and keep one spare. Both projects contain slicer settings. Open each as a project and slice before printing.",538,2)
line(36,466,576,466,pine,.8)

text(36,491,"Check the hardware at actual size","title",16.4,ink)
paragraph(36,510,"Print this US Letter page at 100%. Check the scale bar with a ruler. The circles mark the board holes and the dashed line marks the active screen. Measure the speaker housing, including any rigid lip.",539,2)
pattern()
foot("Slicer estimates only   /   Physical fit still needs a test.","Open the LCDwiki dimension drawing",
     "https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf")

header(2,"Try the fit plate","Let the PETG cool. Clear any strings inside the tunnels, fork and key slots before fitting the parts.")
photo("Keys",36,119,256)
label(311,132,"KEY   /   TWO ALIKE")
paragraph(311,148,"Feed the solid tip first. Keep the long straight edge up and both shallow humps down.",264,2,10.1,12.7)
label(311,184,"SPEAKER SPRING")
paragraph(311,200,"The small pad faces down onto the hard speaker back. The flat ends sit beneath the keys.",264,2,10.1,12.7)
label(311,235,"PICK")
paragraph(311,251,"Use the wide end to seat a key and the thin end to push it back out.",264,2,10.1,12.7)

line(36,280,576,280)
photo("Fit",36,297,308)
arrow(229,312,193,312)
arrow(232,450,195,450)
step(355,310,1,"Check the cable")
paragraph(355,328,"Use the two narrow pieces on the right. Stand the narrow strip with both pins up. Support the far end of the board as you lower the USB end onto the pins, glass up.",221,5,10.1,12.8)
paragraph(355,399,"Fit the notched piece over the pins. Hold the strips together. Try a cable with a plug body up to 15 × 9 mm. It must seat fully without pushing the glass or board.",221,5,10.1,12.8)
text(36,508,"The T-shaped cradle is shown with its lid and both keys in place.","body",9.6,muted)
line(36,523,576,523)

step(36,550,2,"Seat the speaker")
paragraph(36,569,"Lay the cradle flat with its long track at the top. Put the speaker face down on the grille with its lead to the left. Set the spring over it, with the pad on the rigid back and the ends between the guides.",253,5,10.1,13.1)
step(314,550,3,"Lock the small lid")
paragraph(314,569,"Slide one key in from the right through the two short lower loops. Center it by hand. Set the small lid in the square bay, loop down. Push the other key in from the right until the fork catches.",262,6,10.1,13.1)
label(36,658,"CHECK THAT IT HOLDS AND RELEASES")
paragraph(36,677,"The lid should stay down and the speaker rim should sit snugly without loading the cone. Use the thin pick in the tiny left hole to push the upper key right, then pull it free. Slide out the loose lower key. Stop if a part binds, cracks or turns white. Check the print and speaker dimensions before printing the case.",538,4,10.3,13.6)
foot("Use the same settings on both plates. Keep the pick.","Next   /   Assemble and reopen the case","3")

header(3,"Assemble and reopen","Work with power disconnected. Lay the back grille down, with the feet toward you and the USB side on the left.")
photo("Inside",51,119,510)
step(36,370,1,"Connect the speaker")
paragraph(36,389,"Fit the speaker and spring as on page 2. Route the lead to the left of the spring and down to the board’s SPEAKER socket. Hold the board just above the back as you plug it in. Leave the microSD slot empty.",255,6,10.1,12.9)
step(315,370,2,"Lower the board and front")
paragraph(315,389,"Fit the board over all four pins, glass up. USB-C goes left and MIC goes at lower right. Keep wires clear of the keys. Lower the front straight onto the pins. Hold the two rims together without pressing the screen.",261,6,10.1,12.9)
photo("Slide",36,464,257)
photo("Access",314,464,262)
arrow(277,571,249,558)
arrow(332,590,365,571)
step(36,673,3,"Lock from the right")
step(314,673,4,"Open from the left")
paragraph(36,690,"Start with the lower key. Slide the solid tip in first, straight edge up. Seat the fork with the wide end of the pick. Repeat above. Check that both keys hold and the seam is even.",256,4,10.0,12.6)
paragraph(314,690,"Unplug the cable. Use the thin pick in the holes above and below USB-C. Push each key 9–10 mm to the right, then pull it free by the fork. Lift the front. The speaker lead is still connected.",261,4,10.,12.6)
foot("Rear buttons   /   BOOT above RESET. Press gently with the thin pick.","Back to the parts and scale check","1")
c.save()
