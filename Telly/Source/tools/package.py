"""Build or check a blank Willow distribution using locally compiled files only.
Reads no connected device or backup. Never pack a development rig or a dump.
"""
from pathlib import Path
import hashlib, struct, json, sys

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/"release"
FLASH=1<<24
APP=0x10000
MODEL=0x610000
NOTES=0xd10000
TELLY_MODEL="70034f63101e7d20b0fa9d622bf253e0e5e0eee7534b92faead5f534d6c9cc57"
MODEL_SHA="eab1ceea6688cf2e4904b58163f30b66b570ed348ec7b916bf232e1bc23f5d5d"
SOURCES={0:"bootloader/bootloader.bin",0x8000:"partition_table/partition-table.bin",
         APP:"willow.bin",MODEL:"srmodels/srmodels.bin"}
LAYOUT=[
    (1,2,0x9000,0x6000,b"nvs"),(1,1,0xf000,0x1000,b"phy_init"),
    (0,0,APP,MODEL-APP,b"willow"),(1,130,MODEL,NOTES-MODEL,b"model"),
    (1,64,NOTES,0x200000,b"notes"),(1,2,0xf10000,0x6000,b"connect")]
def require(test,message):
    if not test:raise ValueError(message)
def sha(b):return hashlib.sha256(b).hexdigest()

def image_end(b,start,limit):
    name="bootloader" if start==0 else "application"
    require(b[start]==0xe9 and b[start+2:start+4]==b"\x02\x4f" and
            b[start+12:start+14]==b"\x09\0" and b[start+23]==1 and
            1<=b[start+1]<=16,f"Incorrect ESP32-S3 {name} header")
    pos=start+24
    checksum=0xef
    for _ in range(b[start+1]):
        require(pos+8<=limit,"Segment header outside image")
        length=struct.unpack_from("<I",b,pos+4)[0];pos+=8
        require(length%4==0 and pos+length<=limit,"Bad ESP image segment")
        for v in b[pos:pos+length]:checksum^=v
        pos+=length
    end=(pos+16)&~15
    require(end+32<=limit and b[end-1]==checksum and
            b[end:end+32]==hashlib.sha256(b[start:end]).digest(),f"Damaged {name}")
    require(b[end+32:limit]==b"\xff"*(limit-end-32),f"Unexpected data after {name}")
    return end+32

def checked(data):
    require(len(data)==FLASH,"Expected one fully initialized 16 MiB image")
    table=b"".join(struct.pack("<HBBII16sI",0x50aa,t,s,o,n,label,0) for t,s,o,n,label in LAYOUT)
    table+=b"\xeb\xeb"+b"\xff"*14+hashlib.md5(table).digest()
    require(data[0x8000:APP]==table+b"\xff"*(0x8000-len(table)),"Wrong partitions or preloaded settings")
    boot=image_end(data,0,0x8000)
    app=image_end(data,APP,MODEL)-APP
    version=data[APP+48:APP+54]
    updated=version in (b"1.3.0\0",b"1.3.1\0",b"1.3.2\0",b"1.3.7\0",b"1.3.8\0",b"1.3.9\0",b"1.4.0\0",b"1.5.0\0",b"1.5.1\0",b"1.6.0\0",b"1.7.0\0",b"1.8.0\0")
    require(data[APP+32:APP+36]==b"\x32\x54\xcd\xab" and (updated or version in (b"1.1.0\0",b"1.2.0\0"))
            and data[APP+80:APP+87]==b"willow\0","Expected Willow app descriptor")
    for text in (b"Willow local start.",b"Built-in synthetic test only",b"geocoding-api.open-meteo.com",
                 (b"hitelly" if updated else b"heywillow"),b"willow-audio",b"willow-net",b"willow-words",b"First frame failed"):
        require(text in data[APP:APP+app],"A required product feature is missing")
    require(b"RIG " not in data[APP:APP+app],"Emulator build cannot be installed")
    if data[APP+48:APP+54]==b"1.1.0\0":
        require(sha(data)=="5d1a07bbc4bf92c9ce6f6b4b20621d29137331903385448e6855a95ce77acf83","Unrecognized previous release")
    elif version==b"1.2.0\0":
        require(sha(data)=="b62c4b1c47ed5eee3d284f073aa09cda776e00966358b5da2af2b5f128aedf20","Unrecognized previous cub release")
    elif version==b"1.3.0\0":
        require(sha(data)=="4c768526019a5694924906c2c75eec8bcbb1e511481dc67da60255af3afaa3ee","Unrecognized previous Telly release")
    elif version==b"1.3.1\0":
        require(sha(data)=="9a087feab8eba37f0bd93c308add6c3c3f839a61231b12c7f59236f0af2559ed","Unrecognized previous Telly update")
    elif version==b"1.3.2\0":
        require(sha(data)=="0a1e2eb79a34f704e277b51ff089217f4f66d3b681fd0196df95618a0b608e33","Unrecognized previous Telly release")
    elif version==b"1.3.7\0":
        require(sha(data)=="ca0e6de43393a9c6fcaf6013873b12bc465091b478cb997d0141264c5c1dd39b","Unrecognized diagnostic build")
    elif version==b"1.3.8\0":
        require(sha(data)=="e742163930ff20bc0e4a30b46b19ab274386f984765d1c703b2433f3502e2338","Unrecognized diagnostic build")
    elif version==b"1.3.9\0":
        require(sha(data)=="93e4ecf327483ea6f53bce59bc9d40659ef0b3f9818ae09a61fe9650df6b5a88","Unrecognized diagnostic build")
    elif version==b"1.4.0\0":
        require(sha(data)=="4339721a1f638f21d436a08c761b961d800f44770996d71f97faabb28ef34b4a","Unrecognized prior Telly image")
    elif version==b"1.5.0\0":
        require(sha(data)=="8c654418e5e3b70e4dd085439d7f569ad7d6f88c7e51df4d253c22da727b3c30","Unrecognized prior Telly image")
    elif version==b"1.5.1\0":
        require(sha(data)=="eda1af55a0e4728b3738dcae940c148cde66cf38a4fe72e5dea810da65739610","Unrecognized prior Telly image")
    elif version==b"1.6.0\0":
        require(sha(data)=="10045ae5d90cad8bc7912acdf7551033cccb4b0c24b364dcec2d60455779c55c","Unrecognized prior Telly image")
    elif version==b"1.7.0\0":
        require(sha(data)=="a3591ffa6ae3432d4a9140b7afffdf79ac3a6ab5a4ce9a492ba4b4b9fa1e6397","Unrecognized prior Telly image")
    else:
        contents=data[APP:APP+app]
        for feature in (b"Gift Mode",b"gift_boot",b"Palo Alto, CA",b"Merry Christmas!",b"Gift on next startup"):
            require(feature in contents,"Missing Telly gift setup")
        for feature in (b"StreamTitle",b"Icy-MetaData",b"StreamArtist",b"https://somafm.com/songs/",b"https://api.radioparadise.com/api/now_playing"):
            require(feature in contents,"Missing Telly now-playing support")
        for feature in (b"radio_stars",b"Browse by genre",b"Swipe to tune",b"Favorites %d",b"KZSU",b"Drone Zone"):
            require(feature in contents,"Missing Telly radio feature")
        for feature in (b"voice_auto",b"Voice resume=",b"Turn mic off"):
            require(feature in contents,"Missing Telly 1.5.1 voice setting")
        for feature in (b"Radio echo ready=",b"STOP RADIO",b"Hey Telly, stop radio",
                        b"PREVIOUS STATION",b"NEXT STATION",b"Synthetic radio echo:"):
            require(feature in contents,"Missing Telly 1.5 feature")
        require(b"Synthetic timer bench" not in contents,"Diagnostic firmware cannot be released")
        for feature in (b"Ice fishing",b"Snow stack",b"Ice trail",b"Browse stations",b"pine-receiver",b"STOP RAIN"):
            require(feature in contents,"Missing Telly 1.4 feature")
        for feature in (b"Hi, Telly",b"Record take 1",b"Study time",b"Breathe in",b"Say a time",b"How long?"):
            require(feature in contents,"Missing Telly interaction")
        for text in (b"Star flight",b"Snow pairs",b"Cabin lights",b"Join Stanford",b"time.stanford.edu"):
            require(text in contents,"Missing 1.1 features")
        for asset in ("art.z","words.bin","test_input.bin","interrupt.ima"):
            require((ROOT/"main"/asset).read_bytes() in contents,"Missing or stale "+asset)
    model=data[MODEL:NOTES]
    require(struct.unpack_from("<I",model)[0]==3,"Missing speech model files")
    at=4;offset=472
    for expected,count in ((b"mn7_en",4),(b"wn9_hitelly_tts" if updated else b"wn9_heywillow_tts",3),(b"fst",2)):
        name,n=struct.unpack_from("<32sI",model,at);at+=36
        require(name.rstrip(b"\0")==expected and n==count,"Unexpected speech model")
        for _ in range(count):
            name,start,size=struct.unpack_from("<32sII",model,at);at+=40
            require(size and start==offset and start+size<=len(model),"Invalid speech model range")
            offset+=size
    require(at==472 and sha(model[:offset])==(TELLY_MODEL if updated else MODEL_SHA) and model[offset:]==b"\xff"*(len(model)-offset),
            "Wrong speech model bytes")
    require(data[NOTES:]==b"\xff"*(FLASH-NOTES),"Private storage areas are not empty")
    return {0:boot,0x8000:0xc00,APP:app,MODEL:offset}

def load(folder):
    b=(folder/"Willow.bin").read_bytes()
    require((folder/"Willow.sha256").read_text().strip()==sha(b)+"  Willow.bin","Release checksum mismatch")
    return b,checked(b)

def pack():
    base=ROOT/"build"
    mapping=json.loads((base/"flasher_args.json").read_text())["flash_files"]
    require({int(k,0):v for k,v in mapping.items()}==SOURCES,"Unexpected IDF mapping")
    data=bytearray(b"\xff"*FLASH)
    for start,path in SOURCES.items():
        item=(base/path).read_bytes()
        data[start:start+len(item)]=item
    sizes=checked(data)
    for start,path in SOURCES.items():
        require((base/path).stat().st_size==sizes[start],"Incorrect image boundary")
    OUT.mkdir(exist_ok=True)
    (OUT/"Willow.bin").write_bytes(data)
    (OUT/"Willow.sha256").write_text(sha(data)+"  Willow.bin\n")
    report={"flash_bytes":FLASH,"used_payload_bytes":sum(sizes.values()),"reserved_two_note_slots":2<<20,
            "sections":[{"file":SOURCES[pos],"address":hex(pos),"bytes":size,
                         "sha256":sha(data[pos:pos+size])} for pos,size in sizes.items()]}
    (OUT/"layout.json").write_text(json.dumps(report,indent=2)+"\n")

if __name__=="__main__":
    if sys.argv[1:]==["build"]:pack()
    elif sys.argv[1:]!=["check"]:raise SystemExit("Use package.py build or package.py check")
    image,lengths=load(OUT)
    print("Verified 16 MiB distribution, ESP images, partition map, models, empty user data.")
    print("Payload",sum(lengths.values()),"bytes. App",lengths[APP],"bytes. Speech",lengths[MODEL],"bytes.")
    print(sha(image))
