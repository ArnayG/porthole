"""Two-page Letter guide. Draw the hardware references at their exact sizes."""
from pathlib import Path
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import simpleSplit
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import mm
from pine import P

ROOT=Path(__file__).resolve().parents[1]
for key,name in [("body","Arial"),("bold","Arial Bold"),("title","Georgia Bold"),("tag","DIN Alternate Bold")]:
    pdfmetrics.registerFont(TTFont(key,"/System/Library/Fonts/Supplemental/"+name+".ttf"))
c=Canvas(str(ROOT/"Pine-guide.pdf"),pagesize=letter,invariant=1,pageCompression=1)
c.setTitle("Porthole • Pine TV")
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
    h=w*(.45 if name=="Inside" else .74)
    # A smaller Blender render suffices for 300 dpi on paper.
    file=ROOT.parents[1]/".build/pine/renders"/(name+".jpg")
    if not file.is_file():file=ROOT/"preview"/(name+".png")
    c.drawImage(str(file),x,H-y-h,width=w,height=h)


def header(i,title,note):
    text(36,34,"P O R T H O L E     /     P I N E","tag",12,pine)
    text(576,34,"HOSYOND ES3C35P     •     X1 CARBON     /     0.6 MM","tag",10.7,muted,"right")
    line(36,45,576,45,pine,.9)
    text(36,80,title,"title",26,ink)
    text(576,78,f"{i}  /  2","tag",13,pine,"right")
    text(36,101,note,"body",10.5,muted)


def foot(left,right,url):
    line(36,744,576,744)
    text(36,761,left,"tag",10.5,muted)
    text(576,761,right,"tag",10.5,pine,"right")
    c.linkURL(url,(362,H-771,579,H-746),relative=0,thickness=0)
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
    # Outside envelope of the loose speaker, before adding any foam.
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


header(1,"Print the Pine TV","114 mm wide   ×   81 mm high   ×   43.5 mm deep, including the rear screw heads.")
photo("Pine",36,118,286.)
text(341,133,"Bambu Studio","title",15,pine)
paragraph(341,153,"Open the 3MF as a project. Confirm the 0.6 mm nozzle, textured PEI plate and your PETG preset before slicing.",232,3)
text(341,204,"01    Fit-X1C-0.6.3mf","bold",11,ink)
text(341,222,"14.6 g   /   37 min   /   print first","tag",11,rust)
text(341,245,"02    Pine-X1C-0.6.3mf","bold",11,ink)
text(341,263,"75.8 g   /   2 h 25 min   /   all three parts","tag",11,pine)
paragraph(341,285,"Use the saved orientations. The projects use 0.24 mm layers, three walls, 15% gyroid and no supports or brim.",231,3,10.,13.,muted)
line(36,345,576,345)
text(36,368,"Check the loose parts before printing the case","title",15,ink)
text(36,392,"USB-C and board","bold",11,pine)
paragraph(36,411,"Support the board on the two posts in the narrow sample. Check both holes and the glass gap. Plug the cable in fully. Its shell must clear the open edge where the back will sit.",252,5)
text(313,392,"Speaker and screws","bold",11,pine)
paragraph(313,411,"Rest the speaker rim on the rails. Fit the bar with soft foam against the speaker back. Test a screw by hand. Stop if a post cracks, the bar bends or a rail touches the cone.",261,5)
line(36,480,576,480)
text(36,504,"Actual-size templates","title",15,ink)
text(36,523,"Print on US Letter at 100%. Check the 50 mm line with a ruler before comparing your parts.", "body",10.3,muted)
pattern()
foot("SLICER ESTIMATES   /   GENERIC PETG     •     PHYSICAL FIT UNVERIFIED","LCDWIKI   /   BOARD DIMENSIONS","https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf")

header(2,"Fit the board and speaker","Test the bare board first. Disconnect USB power before assembly. The electronics in the drawing are illustrative.")
photo("Inside",36,117,540)
text(36,375,"BACK     /     SPEAKER AND RETAINING BAR","tag",11,pine)
text(313,375,"FRONT     /     DISPLAY FACE DOWN","tag",11,pine)
text(36,400,"Hardware","bold",11,ink)
paragraph(98,400,"Four M2.5 × 6 mm and six M2.5 × 8 mm thread-forming screws for plastic. Use heads up to 4.9 mm wide and 2 mm tall. Cut a soft foam strip about 7 × 18 mm, 1.5–2 mm thick.",475,2,10.2,13.5)
line(36,430,576,430)
step(36,454,1,"Seat the display")
paragraph(36,473,"Lay the front on a soft cloth. Put the board on its posts with USB-C in the side notch. Center the glass. Use four 6 mm screws and tighten gently by hand.",253,5)
step(313,454,2,"Mount the speaker")
paragraph(313,473,"Point the speaker out through the rear slots. Keep the diaphragm clear. Put the foam under the bar and fit two 8 mm screws. Reuse the trial bar or use the new one.",260,5)
step(36,553,3,"Route the wire")
paragraph(36,572,"Plug the lead into SPEAKER on the board’s lower edge. Lay the slack beside the speaker. Check that the wire clears the posts, screw holes and seam.",253,5)
step(313,553,4,"Close and test")
paragraph(313,572,"Seat the four posts in their sockets. Use the last four 8 mm screws on the back. Reconnect USB, tap the gear and run Board check. Leave the rear grille clear.",260,5)
photo("Rear",36,628,140)
text(192,650,"Rear access","bold",11,pine)
paragraph(192,670,"Viewed from the back, the upper right hole leads to BOOT and the lower one to RESET. Use a blunt 2 mm plastic tool. If the button does not click easily, remove the back and check alignment.",202,5,9.7,12.3)
photo("Port",436,628,140)
foot("PORTHOLE     /     PINE GREEN     •     DIAL IS DECORATIVE","PROJECT   /   CAD AND PRINT FILES","https://github.com/ArnayG/porthole/tree/main/enclosure/pine")
c.save()
