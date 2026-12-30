// Run after native.sh and tools/preview.py. No web server or network.
const assert=require('node:assert/strict'), fs=require('node:fs');
const read=p=>fs.readFileSync(p), html=read('Preview.html').toString();
const memoryBlobs=[...html.matchAll(/decode\("([A-Za-z0-9+/=]+)"\)/g)].map(m=>Buffer.from(m[1],'base64'));
assert.equal(memoryBlobs.length,4);
assert(!/getUserMedia|navigator\.usb|fetch\(|WebSocket\(/.test(html));
assert(html.includes("default-src 'none'"));
const a=new WebAssembly.Instance(new WebAssembly.Module(memoryBlobs[0])).exports;
a._initialize();
assert.equal(memoryBlobs[1].length,a.artBytes());
assert.equal(memoryBlobs[2].length,a.voiceBytes());
for(const [i,name,pointer] of [[1,"art",a.artwork()],[2,"words",a.voices()]]){
  assert.deepEqual(memoryBlobs[i],read("main/"+name+".bin"));
  new Uint8Array(a.memory.buffer).set(memoryBlobs[i],pointer);
}
assert.equal(memoryBlobs[3].length,a.exampleSize());
assert.deepEqual(memoryBlobs[3],read("main/interrupt.ima"));
new Uint8Array(a.memory.buffer).set(memoryBlobs[3],a.exampleData());
let t=0,ptr=0;
function draw(dt=0){ptr=a.tick(t+=dt,0)||ptr;return Buffer.from(new Uint8Array(a.memory.buffer,ptr,307200))}
function tap(x,y){a.touch(1,x,y);draw(20);a.touch(0,x,y);return draw(55)}
function page(p){assert.equal(a.controls()>>9,p)}
function level(){return (a.controls()>>1)&15}
a.scene(0);
assert(draw().equals(read("checks/Gift-first.raw")));page(26);
draw(2140);let festive=0;
for(let j=0;j<24;++j){
    a.samples();
    for(const v of new Int8Array(a.memory.buffer,a.shapes(),10))if(v>8)festive++;
    draw(100);
}
assert(festive>18&&festive<135);
draw(1800);draw(260);page(26);
a.scene(0);draw();page(26); // still wrapped if unplugged during the tour
draw(6250);draw(260);tap(210,278);draw(265);page(0);
a.tick(0,0);t=0;a.scene(0);
assert(draw().equals(read("checks/First-boot.raw")));
page(0);
tap(192,68);assert.equal(a.story(),1);
const order=new Set([a.story()]);
for(let j=0;j<9;j++){
    tap(192,68);
    order.add(a.story());
}
assert.equal(order.size,10);
a.scene(0);draw();tap(129,124);assert.equal(a.story(),12);
a.scene(0);draw();a.touch(1,168,217);draw(50);a.touch(1,172,100);draw(50);a.touch(0,172,100);draw();
assert.equal(a.story(),5);
a.scene(0);draw();tap(28,28);page(7);assert.equal(level(),5);
tap(200,97);assert.equal(level(),4);
tap(270,97);assert.equal(level(),5);
tap(150,275);page(13);tap(410,30);page(21);
assert(draw(280).equals(read("checks/Stanford-demo.raw")));
tap(110,270);tap(312,277);page(13);draw(2800);
a.scene(0);let start=draw();const begin=tap(295,276);page(19);
const mid=draw(70),finish=draw(180);
assert(!start.equals(begin)&&!begin.equals(mid)&&!mid.equals(finish));
tap(34,25);assert(!draw().equals(draw(240)));
a.scene(0);draw();tap(295,276);page(19);draw(270);
console.log("PASS preview forward and reverse slide.");
for(const y of [95,185,270]){
  tap(218,y);page(20);
  const first=tap(260,278);page(20);
  if(y===95){
    assert(!first.equals(draw(370)));tap(423,25);draw(260);
    // Telly breathes in the pause card. The label and controls stay put.
    const before=draw(70),after=draw(650);
    assert(!before.equals(after));
    for(let row=0;row<320;row++){
      const offset=(480*row+160)*2;
      assert(before.subarray(offset,offset+640).equals(after.subarray(offset,offset+640)));
    }
    tap(212,275);
    a.touch(1,175,230);draw(220);a.touch(0,174,240);
  }else if(y===185) assert(!first.equals(tap(50,118)));
  else assert(!first.equals(tap(362,188)));
  tap(38,22);page(19);
}
function phrase(line){
   const bytes=new Uint8Array(a.memory.buffer,a.timerText(),160);
   bytes.fill(0);bytes.set(Buffer.from(line));
   const result=a.sayTimer();draw();
   return result;
}
assert(html.includes("Try a voice command"));
assert(html.includes("requestAnimationFrame(frame)"));
a.scene(0);draw();
for(const [cmd, expected] of [["breathe with me",24],["stop",0],["play rain",6],["stop rain",6],["go home",0]]){
    assert.equal(phrase(cmd),-6);page(expected);
}
assert.equal(phrase("ninety seconds"),90);assert.equal(phrase("stop timer"),-6);assert.equal(a.timeLeft(),0);
console.log("PASS preview breathing, standalone stop, rain and timer stop commands.");
a.scene(3);draw();page(19);
for(let y of [96,184,271]){
    tap(344,y);page(20);tap(230,274);page(20);
    if(y!==271){assert(!draw().equals(draw(178)));tap(425,25);draw(500);tap(227,275);}
    else tap(352,286);
    tap(42,27);page(19);
}
tap(424,30);page(25);tap(384,275);page(13);
a.scene(0);draw();tap(235,275);page(25);assert.equal(a.simOnline(),0);
a.scene(7);draw();page(25);assert.equal(a.simOnline(),1);tap(385,279);assert.equal(a.playingRadio(),1);
assert.equal(phrase("play rain"),-7);assert.equal(a.playingRadio(),1);
function swipe(x1,x2,y=100){
  a.touch(1,x1,y);draw(30);
  a.touch(1,Math.round((x1+x2)/2),y+6);draw(42);
  a.touch(0,x2,y+10);draw(64);draw(249);
}
swipe(421,100);assert.equal(a.playingRadio(),2);assert(!a.savedStations());
tap(405,205);assert.equal(a.playingRadio(),3);
tap(222,282);draw(901000);assert.equal(a.playingRadio(),0);
tap(385,278);tap(32,28);page(0);tap(240,280);page(25);
assert.equal(phrase("hey telly next station"),-6);assert.equal(a.playingRadio(),4);
assert.equal(phrase("hi telly previous station"),-6);assert.equal(a.playingRadio(),3);
assert.equal(phrase("hey telly stop radio"),-6);assert.equal(a.playingRadio(),0);
tap(385,278);tap(32,28);page(0);tap(331,181);page(0);
assert.equal(a.playingRadio(),0);
console.log("PASS six games, offline station controls, simulated network, radio return and automatic sleep.");
a.scene(7);draw();page(25);assert.equal(a.radioPreset(),3);
tap(420,99);assert.equal(a.savedStations(),1);
tap(149,28);draw(250);assert.equal(a.radioPage(),1);
tap(235,283);draw(250);assert.equal(a.radioPage(),-1);
tap(397,285);draw(250);assert.equal(a.radioPage(),15);
tap(441,221);assert.equal(a.savedStations(),2);
tap(135,221);draw(260);assert.equal(a.radioPreset(),60);
tap(382,280);assert.equal(a.playingRadio(),60);
tap(297,29);draw(280);assert.equal(a.radioPage(),1);
tap(112,79);draw(250);assert.equal(a.playingRadio(),3);
swipe(427,70);assert.equal(a.playingRadio(),60);assert.equal(a.savedStations(),2);
assert.equal(phrase("next station"),-6);assert.equal(a.playingRadio(),3);
a.scene(0);draw();assert.equal(a.savedStations(),2);assert.equal(a.radioPreset(),3);assert(!a.playingRadio());
a.scene(7);draw();tap(420,99);assert.equal(a.savedStations(),1);
swipe(99,400);swipe(99,400);swipe(99,400);
assert.equal(a.radioPreset(),60);tap(422,97);assert.equal(a.savedStations(),0);
swipe(420,80);assert.equal(a.radioPreset(),1);
for(let i=0;i<60;i++){assert.equal(a.radioPreset(),i+1);swipe(420,80)}
assert.equal(a.radioPreset(),1);assert(!a.savedStations());
console.log("PASS guide, genre jump, 60 swipes, offline stars, filtered voice and browsing, restart, and no autoplay.");
a.scene(8);draw();page(0);
let wake=-1,stop=-1,energy=0,tail=0;
assert.equal(a.playingRadio(),1);
for(let i=0;i<48;i++){
    const raw=new Int16Array(a.memory.buffer,a.samples(),3200);
    if(i<14)energy+=raw.reduce((q,v)=>q+Math.abs(v),0);
    if(i>39)tail+=raw.reduce((q,v)=>q+Math.abs(v),0);
    draw(100);
    if(a.exampleState()===1&&wake<0)wake=i;
    if(a.exampleState()===2&&stop<0)stop=i;
}
assert(energy>50000&&wake>15&&stop>wake&&stop<38&&tail===0);
assert.equal(a.playingRadio(),0);page(0);
console.log("PASS local bulletin, offline two-keyword detection, wake then stop, quiet tail.",wake,stop);
a.scene(0);draw();assert.equal(phrase("set a timer"),-1);page(1);
for(let i=0;i<22;i++){a.samples();draw(100)}
assert.equal(phrase("one hour and fifteen minutes"),4500);assert.equal(a.timeLeft(),4500);
assert.equal(phrase("thirty seconds"),-4);
tap(60,275);assert.equal(a.timeLeft(),0);
assert.equal(phrase("two days"),-3);assert.equal(phrase("25 hours"),-2);
for(const [line,secs] of [["seven minutes",420],["ninety seconds",90],["one minute thirty seconds",90],["2h12m9s",7929],["24 hours",86400]]){
    assert.equal(phrase(line),secs);assert.equal(a.timeLeft(),secs);page(1);
    tap(82,279);
}
tap(250,120);tap(391,35);tap(363,80);tap(417,145);tap(240,282);
assert.equal(a.timeLeft(),5);draw(5000);page(2);
console.log("PASS preview timer phrases, no replacement, follow-up, limit and touch keypad.");
a.scene(2);draw(20);page(1);draw(5200);page(2);
for(const id of [1,4]){
  a.scene(id);draw();
  let max=0;
  for(let i=0;i<19;i++){
    const out=new Int16Array(a.memory.buffer,a.samples(),3200);
    for(let j=0;j<3200;j+=2){assert.equal(out[j],out[j+1]);max=Math.max(max,Math.abs(out[j]))}
    draw(100);
  }
  assert(max>450 && max<=30000);
}
a.scene(0);draw();tap(437,186);page(23);tap(78,272);page(23);
tap(391,275);page(24);draw(60600);tap(47,27);page(23);
tap(68,271);draw(1600000);page(23);
tap(68,271);draw(1600000);page(2);tap(343,283);page(23);
assert(html.includes('Restart TV'));
a.scene(0);draw();assert.equal(a.voiceEnabled(),0);
tap(330,187);page(8);tap(365,267);assert.equal(a.voiceEnabled(),1);
for(let i=0;i<3;i++){a.scene(0);draw();page(0);assert.equal(a.voiceEnabled(),1);}
tap(330,187);page(8);tap(365,267);assert.equal(a.voiceEnabled(),0);
a.scene(0);draw();assert.equal(a.voiceEnabled(),0);
tap(330,187);tap(365,267);a.scene(0);draw();assert.equal(a.voiceEnabled(),1);
assert.equal(phrase("turn off the microphone"),-6);
a.scene(0);draw();assert.equal(a.voiceEnabled(),0);
a.scene(8);draw();assert.equal(a.voiceEnabled(),1);
a.scene(0);draw();assert.equal(a.voiceEnabled(),0);
console.log("PASS preview remembers explicit enable, touch and spoken mute over restart. Demo voices never grant permission.");
tap(330,187);page(8);tap(365,267);tap(80,142);
tap(296,208);page(22);
for(let i=0;i<2;i++){tap(240,194);draw(2310);page(22);}
tap(115,269);draw(2370);tap(255,199);draw(490);page(22);
tap(333,269);tap(345,273);draw(500);page(22);
tap(40,26);page(8);tap(333,285);
a.scene(0);draw();tap(23,31);tap(376,89);page(7);
let open=0,closed=0,quiet=0;
for(let j=0;j<45;j++){
    a.samples();const shapes=new Int8Array(a.memory.buffer,a.shapes(),10);
    for(let k=0;k<10;k++){
        const value=shapes[k];assert(value>=-1&&value<=100);
        if(value>45)open++;else if(!value)closed++;else if(value<0)quiet++;
        if(k===0||k===5){a.lips(value);draw(50);}
    }
}
assert(open>25&&closed>10&&quiet>5);
console.log("PASS offline wake demo, talking Biscuit, speech and silence, 25-minute study, break handoff and six breaths.");
console.log("PASS standalone HTML, ten star surprises, boop, flick, identical RGB565 startup and Stanford registration, touchscreen volume, six games, timer, voice and rain.");

// Exercise the actual Morning report in the offline preview. Check the
// paws and the space above them on every sample while the voice drives the mouth.
a.scene(1);draw();
for(let frame=0;frame<180;frame++){
    if(frame%2===0)a.samples();
    const levels=new Int8Array(a.memory.buffer,a.shapes(),10);
    a.lips(levels[(frame%2)*5]);
    const screen=draw(50);
    for(const cx of [78,180]){
        const light=top=>{
            let fur=0;
            for(let y=top;y<top+8;y++)for(let x=cx-8;x<cx+8;x++){
                const pixel=screen.readUInt16LE((y*480+x)*2);
                if((pixel>>11)>=28 && ((pixel>>5)&63)>=51)fur++;
            }
            return fur;
        };
        assert(light(185)<64,"Unexpected arm at x="+cx+" frame "+frame);
        assert(light(205)>=120,"Missing paw at x="+cx+" frame "+frame);
    }
}
console.log("PASS paws only, no visible forearms over 180 morning report and idle frames.");
assert(html.includes('data-id="9">Now playing'));
const credit=p=>Buffer.from(a.memory.buffer,p,97).toString("latin1").split("\0")[0];
a.scene(9);draw();page(25);assert.equal(a.playingRadio(),55);
assert.equal(credit(a.trackTitle()),"Moonlit Postcards");
assert.equal(credit(a.trackArtist()),"Juniper & the Pines");
tap(244,111);draw(260);assert.equal(a.radioPage(),-2);
draw(17000);assert.equal(a.radioPage(),-2);
assert.equal(credit(a.trackTitle()),"Lanterns Along the Midnight Railway");
assert.equal(credit(a.trackArtist()),"Last Ferry & the Northern Lights");
tap(38,30);draw(240);assert.equal(a.radioPage(),0);
tap(38,30);draw(240);page(0);
tap(342,131);draw(280);page(25);assert.equal(a.radioPage(),-2);
swipe(416,76);assert.equal(a.playingRadio(),56);assert.equal(a.radioPage(),0);
assert.equal(credit(a.trackTitle()),"Tundra Lights");assert.equal(credit(a.trackArtist()),"North Ferry");
tap(236,114);draw(265);tap(370,270);draw(300);
assert.equal(a.playingRadio(),0);assert.equal(credit(a.trackTitle()),"");assert.equal(credit(a.trackArtist()),"");
a.scene(0);draw();assert.equal(credit(a.trackTitle()),"");
console.log("PASS sample credits, on-air changes, clock shortcut, enlarge, retune, stop and restart.");
const before=[a.savedStations(),a.radioPreset(),a.voiceEnabled()];
tap(28,28);draw(245);page(7);
const volume=level();tap(200,97);assert.equal(level(),volume-1);
tap(382,209);a.scene(0);draw();page(26);
draw(6200);draw(270);
for(let i=0;i<3;i++){tap(360,279);draw(250);page(26);}
tap(391,276);draw(265);page(0);a.scene(0);draw();page(0);
assert.equal(level(),volume-1);
assert.deepEqual([a.savedStations(),a.radioPreset(),a.voiceEnabled()],before);
a.scene(10);draw();page(26);draw(6220);draw(250);tap(216,280);page(0);
console.log("PASS Christmas speech, interrupted and completed tour, Settings replay, one-shot restart, controls, voice and favorites retained.");
