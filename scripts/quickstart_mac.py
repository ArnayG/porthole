"""Make the two-page Mac field guide using supplied LCD proofs and ReportLab."""
from pathlib import Path
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import simpleSplit
from reportlab.lib.pagesizes import letter

ROOT=Path(__file__).resolve().parents[1]
for key,name in [('sans','Arial'),('bold','Arial Bold'),('display','Georgia Bold'),('narrow','DIN Alternate Bold')]:
    pdfmetrics.registerFont(TTFont(key,'/System/Library/Fonts/Supplemental/'+name+'.ttf'))
c=Canvas(str(ROOT/'Start Here.pdf'),pagesize=letter,invariant=1,pageCompression=1)
c.setTitle('Porthole • First flight')
c.setAuthor('Porthole')
c.setCreator('Porthole 35')
W,H=letter
ink='#142F39'
teal='#006F71'
rust='#9A401B'
gray='#455D67'
text='#243F48'
line='#B8C8CB'

def label(x,y,s,font='sans',size=11,color=text,right=False):
    c.setFont(font,size)
    c.setFillColor(HexColor(color))
    (c.drawRightString if right else c.drawString)(x,H-y,s)

def rule(y):
    c.setStrokeColor(HexColor(line))
    c.setLineWidth(.65)
    c.line(40,H-y,572,H-y)

def block(x,y,copy,width,lines=4,size=11,space=15,color=text,font='sans'):
    rows=simpleSplit(copy,font,size,width)
    if len(rows)>lines:
        raise RuntimeError(f'Copy exceeds {lines} lines at {x}, {y}. {rows}')
    for i,s in enumerate(rows):
        label(x,y+i*space,s,font,size,color)
    return y+space*len(rows)

def field(i,title,hint):
    label(40,37,'P O R T H O L E   3 5','narrow',13,teal)
    label(572,37,f'ES3C35P   /   FIRST FLIGHT      •      {i}  OF  2','narrow',11,gray,True)
    rule(48)
    label(40,83,title,'display',27,ink)
    label(40,106,hint,'sans',11,gray)

def screen(file,x,y,w):
    c.drawImage(str(ROOT/'docs'/file),x,H-y-w*2/3,width=w,height=w*2/3)

def footer(left,right,url):
    rule(740)
    label(40,761,left,'narrow',10,gray)
    label(572,761,right,'narrow',10,teal,True)
    c.linkURL(url,(355,H-772,575,H-746),relative=0,thickness=0)
    c.showPage()

def step(n,y,title,copy,maxlines=3):
    c.setFillColor(HexColor(teal))
    c.circle(52,H-y+4,10,fill=1,stroke=0)
    label(49,y-0.5,str(n),'bold',10,'#ffffff')
    label(75,y,title,'bold',12,ink)
    block(75,y+17,copy,485,maxlines,11,14.5)

field(1,'From Mac to little TV','Hosyond 3.5-inch capacitive display   /   ESP32-S3   /   16 MB flash   /   8 MB PSRAM')
screen('orbit-lcd.png',40,125,259)
screen('sky-lcd.png',313,125,259)
label(40,317,'01    ROCKY   /   THE SHIP’S WINDOW','narrow',11,teal)
label(313,317,'02    SNOOPY   /   OPEN COCKPIT','narrow',11,teal)
block(40,342,'Open Preview.html in Safari or Chrome. Click or drag a character. Use the lower-right dial to switch worlds. Watch for Snoopy’s loop. The gear controls motion and brightness.',532,2,11.4,15)
rule(375)
label(40,401,'When the board arrives','display',18,ink)
step(1,430,'Check the board before assembly.',
     'Use the black 3.5-inch 320 × 480 model. With power off, plug the supplied speaker into SPEAKER, away from the BAT socket. Leave the SD slot empty. Connect USB-C to the Mac with a data cable.')
step(2,492,'Enter download mode.',
     'Disconnect other ESP boards and close serial monitors. Hold BOOT, tap RESET, then release BOOT. Wait a moment for the Mac to find the board.')
step(3,551,'Double-click Install.command in this folder.',
     'Check the board details in Terminal and type INSTALL. The first run saves the existing 16 MiB image in the hidden .factory folder. Keep that backup with the installer. Leave power connected until verification finishes.')
step(4,624,'Unplug for five seconds once the installer says Done.',
     'Reconnect with no buttons held. Face the screen with USB-C on the left. A brief BOOT press turns the picture 180°. Run the checks on page 2 before fitting the case.')
rule(682)
label(40,702,'RECOVERY','narrow',10,rust)
block(107,702,'If interrupted, return to step 2 and run Install again. To put the saved image back, use Restore.command on the same board and type RESTORE.',459,2,10.4,14,gray)
footer('PORTHOLE   /   MAC QUICK START','LCDWIKI   /   BOARD DOCUMENTATION','https://www.lcdwiki.com/3.5inch_ESP32-S3_Display')

field(2,'Your first five minutes','Test touch, sound and power before you close the cabinet. Scores and controls reset each time it boots.')
screen('options.png',40,127,199)
label(256,142,'Board check','display',16,ink)
block(256,165,'Tap the gear, then Board check. The four corner marks should change color when tapped. Check the red, green and blue bars, 16 MB flash, 8 MB RAM and both OK labels.',314,4,11,14)
block(256,228,'Tap Speaker at a low level. Holding BOOT for just over a second then releasing it also opens or closes this check.',314,3,11,14)
rule(277)
label(40,304,'Play through the included speaker','display',18,ink)
block(40,326,'No Wi-Fi or SD card is needed. The S3 cannot appear in a phone’s Bluetooth speaker menu. Use Porthole Link for local files or a USB cable for audio from other apps.',532,2,11,15)
label(40,373,'BLUETOOTH   /   LOCAL FILES','narrow',12,teal)
label(318,373,'USB   /   DEVICE AUDIO','narrow',12,teal)
block(40,395,'Tap Sound → Bluetooth. Open Porthole Link on the Mac. Click Find TV, choose the matching name and enter the code on the TV when prompted. Try Test speaker, then Choose file. Keep the app open. For iPhone setup, see link/README.md.',248,7,11,14.6)
block(318,395,'Connect the board to a Mac or a phone that can power a USB audio device. Tap USB speaker and select Porthole Speaker as the output if prompted. Play from your usual app. A charge-only cable will only supply power.',253,7,11,14.6)
block(40,502,'Keep on returns to the scene. Reopen the same source and tap Stop to change connections.',532,2,10.6,14,teal,'bold')
rule(522)
label(40,549,'Find the four clues in each Log or try Play','display',17,ink)
for x,file,title,copy in [
        (40,'catch.png','STEER','Collect 12 stars or letters. Dodge the rocks or storms.'),
        (222,'echo.png','LISTEN & REPEAT','Watch the signals. Tap them back in order for five rounds.'),
        (404,'ring.png','AIM','Hold and slide. Lift to fly through four hoops.')]:
    screen(file,x,566,168)
    label(x,697,title,'narrow',11,teal)
    block(x,713,copy,166,2,10,12.5)
footer('SCREWLESS CASE   /   TRY FIT-X1C-0.6.3MF FIRST','PINE SNAP   /   PRINT FILES & GUIDE','https://github.com/ArnayG/porthole/tree/main/enclosure/snap')
c.save()
