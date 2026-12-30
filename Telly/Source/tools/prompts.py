"""Render the stock English voice locally. Run once with Python 3.12 and espeakng-loader 0.2.4."""
from pathlib import Path
import ctypes as c
import audioop
import espeakng_loader as espeak
import struct

root=Path(__file__).resolve().parents[1]/"main"
say=espeak.load_library()
rate=say.espeak_Initialize(2,0,str(Path(espeak.get_data_path()).parent).encode(),0x8000)
assert rate>0,rate
data=bytearray()
@c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_int,c.c_void_p)
def capture(ptr,n,events):
    if ptr and n>0:data.extend(c.string_at(ptr,2*n))
    return 0
say.espeak_SetSynthCallback(capture)
assert say.espeak_SetVoiceByName(b'en-us+f3')==0
for k,v in ((1,154),(3,54),(4,45)):
    assert say.espeak_SetParameter(k,v,0)==0

def voice(text):
    data.clear()
    msg=text.encode()
    assert say.espeak_Synth(msg,len(msg)+1,0,1,0,1,None,None)==0
    assert len(data)>100
    pcm=audioop.ratecv(bytes(data),2,1,rate,16000,None)[0]
    i,j=0,len(pcm)
    while i+320<j and audioop.max(pcm[i:i+320],2)<85:i+=320
    while j>i+320 and audioop.max(pcm[j-320:j],2)<85:j-=320
    pcm=pcm[max(i-640,0):min(j+1200,len(pcm))]
    peak=audioop.max(pcm,2)
    assert peak>250
    pcm=audioop.mul(pcm,2,min(3.,24500/peak))
    return audioop.lin2ulaw(pcm,2)+bytes([255])*480

clips=[('n'+str(i),str(i)) for i in range(100)]
clips += [('oh','Oh'),('am','A M'),('pm','P M'),('hour','o clock'),('its',"It's"),('degrees','degrees.'),('minus','minus'),('hundred','one hundred'),('more','More than a hundred degrees.'),('clear','Clear skies.'),('cloudy','Cloudy.'),('wet','Rain.'),('snow','Snow.'),('fog','Foggy.'),('thunder','Thunderstorms.'),('weather','Check the weather screen.'),('offline','Set up the weather on the screen.'),('clock','Set the time on the screen.'),('done',"Time's up!"),('started','Timer started.'),('minutes','minutes.'),('minute','minute.'),('cancel','Timer cancelled.'),('waiting','The timer is paused.'),('already','A timer is already set.'),('none','There is no timer.'),('hello','Good morning!'),('dream','Good night!'),('noNote','Record a greeting on the gift screen.'),('unheard','Try again.'),('muted','Microphone off.'),('ready','Hi, I am Willow.'),('welcome','Merry Christmas! This little station is yours.'),('louder','Volume up.'),('softer','Volume down.'),('seconds','seconds.'),('end','That was your message.')]
rows=[];blob=bytearray()
for ident,words in clips:
    samples=voice(words);rows.append((len(blob),len(samples)));blob.extend(samples)
(root/'words.bin').write_bytes(blob)
dec=struct.unpack('<256h',audioop.ulaw2lin(bytes(range(256)),2))
(root/'words.hpp').write_text('#pragma once\n#include <stdint.h>\nnamespace words {\n'
    +'enum Word : uint8_t { '+','.join(i for i,t in clips)+',count };\n'
    +'struct Span {uint32_t offset,length;};\ninline constexpr Span table[]={\n'
    +',\n'.join('{%s,%s}'%r for r in rows)+'};\n'
    +'inline constexpr int16_t decode[]={'+','.join(map(str,dec))+'};\n'
    +'inline constexpr unsigned bytes='+str(len(blob))+';\n}\n')
print(len(clips),'voice prompts,',len(blob),'bytes at 16 kHz')


# Synthetic speech for the built-in, silent self-test, generated offline.
# All probes bypass microphone capture and the UI command dispatcher.
probe=[]
ids=[]
for index,(voice_name,speed,ident,script) in enumerate([
    ('en-us+f3',154,0,'Hey Willow!'),
    ('en-us',148,103,'Three minute timer.'),
    ('en-us+m3',145,103,'Set a timer for three minutes.'),
    ('en-us+f3',154,103,'Set a three minute timer.'),
    ('en',162,103,'Set a three minute timer.'),
    ('en-us',153,1,'What time is it?'),
    ('en-us+f3',165,2,'Show the weather.'),
    ('en-us',145,7,'Cancel the timer.'),
    ('en-us',146,12,'Play rain sounds.'),
    ('en-us+f2',175,103,'Set a timer for three minutes.'),
]):
    assert say.espeak_SetVoiceByName(voice_name.encode())==0
    for k,v in ((1,speed),(3,54),(4,45)):
        assert say.espeak_SetParameter(k,v,0)==0
    raw=voice(script)
    # Preserve the synthesis sequence for repeatability. Only include
    # one positive wake and one positive duration probe in the product.
    if index not in (0,4):continue
    start=sum(len(p) for p in probe)
    probe.append(raw)
    ids.append((start,len(raw),ident))
(root/'test_input.bin').write_bytes(b''.join(probe))
(root/'test_input.hpp').write_text('#pragma once\nstruct Prompt {int start,bytes,command;};\n'
    +'inline constexpr Prompt probes[]={\n'
    +','.join('{%s,%s,%s}'%row for row in ids)+'};\n')

