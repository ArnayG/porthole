import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {existsSync,readFileSync,mkdirSync} from 'node:fs';
import {inflateSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import {fileURLToPath} from 'node:url';
import vm from 'node:vm';
process.chdir(fileURLToPath(new URL('../',import.meta.url)));
mkdirSync('.build',{recursive:true});
const run=(file,args,opts={})=>execFileSync(file,args,{stdio:'inherit',timeout:120000,...opts});
const developer='/Applications/Xcode.app/Contents/Developer';
const xcode=process.platform==='darwin'&&existsSync(developer);
const compiler=process.env.CXX||(xcode?'xcrun':'c++');
const useXcode=compiler==='xcrun';
if(useXcode)process.env.DEVELOPER_DIR=developer;
const engine=['core/world.cpp','core/paint.cpp','core/render.cpp','core/games.cpp'];
function compile(name,other=[]){
  const out='.build/test-'+name;
  // The Mac's older Command Line Tools ASan runtime can stall on newer dyld.
  const sanitizer=process.env.SANITIZE??((useXcode||process.platform==='linux')?'address,undefined':'undefined');
  const args=[...(useXcode?['clang++']:[]),'-std=c++17','-O1','-g','-pthread','-Wall','-Wextra','-Werror',
    '-Icore','-Ifirmware/main','-fno-omit-frame-pointer',...(sanitizer==='none'?[]:['-fsanitize='+sanitizer,'-fno-sanitize-recover=all']),
    'tests/'+name+'.cpp',...other,'-o',out];
  run(compiler,args);
  return out;
}
run(compile('panel'),[]);
run(compile('touch',engine),[]);
run(compile('engine',engine),[]);
run(compile('audio'),[]);
run(compile('ambience'),[]);
const preview=readFileSync('Preview.html','utf8');
const src=readFileSync('web/preview.js','utf8');
const b64=expression=>Buffer.from(preview.match(expression)[1],'base64');
const cabinet=b64(/data:image\/webp;base64,([A-Za-z0-9+/=]+)/);
assert(cabinet.equals(readFileSync('web/pine.webp')),'Regenerate Preview.html with the current Pine cabinet');
assert(cabinet.equals(readFileSync('enclosure/snap/preview/Cabinet.webp')),'Update the preview with the screwless cabinet render');
const moduleBytes=b64(/instantiate\(binary\('([A-Za-z0-9+/=]+)'\)/);
const atlas=inflateSync(b64(/new Blob\(\[binary\('([A-Za-z0-9+/=]+)'\)/));
const js=preview.split('<script>')[1].split('</script>')[0];
const matchSource=js.replace(/binary\('([A-Za-z0-9+/=]{1024,})'\)/,(str)=>"binary('__WASM__')")
  .replace(/binary\('([A-Za-z0-9+/=]{1024,})'\)/,"binary('__ART__')");
assert.equal(matchSource.trim(),src.trim(),'Regenerate Preview.html to include the latest JS');
new vm.Script(js);
const wasm=(await WebAssembly.instantiate(moduleBytes)).instance.exports;
assert.equal(wasm.asset_bytes(),atlas.length);
assert(atlas.equals(readFileSync('firmware/main/atlas.bin')));
new Uint8Array(wasm.memory.buffer,wasm.assets(),atlas.length).set(atlas);
wasm.setup(0);
const events=[];
const idle=(ms=40)=>events.push([ms,-1,0,0]);
const tap=(x,y)=>events.push([25,1,x,y],[40,0,x,y]);
idle(100);
tap(240,137);for(let i=0;i<18;i++)idle(100);
tap(86,89);tap(102,250);tap(416,47);
tap(449,284);idle();tap(238,121);idle(100);
events.push([55,1,225,136],[110,1,344,58],[110,1,389,164],[75,0,392,161]);
tap(82,87);tap(143,248);tap(421,46);tap(220,288);tap(180,116);tap(331,248);
for(let i=0;i<21;i++)idle(100);
tap(444,21);tap(160,255);tap(180,181);tap(341,252);
for(let i=0;i<21;i++)idle(100);
tap(444,21);tap(160,255);tap(180,225);tap(341,252);
events.push([40,1,201,140],[40,1,260,178],[45,0,260,178]);
for(let i=0;i<9;i++)idle(100);
tap(444,21);tap(417,42);tap(360,287);tap(333,152);tap(145,210);tap(417,42);idle(90);tap(360,287);tap(344,212);tap(300,256);
tap(360,287);tap(344,212);tap(128,245);tap(417,42);
idle(100);tap(33,287);tap(287,212);tap(17,32);tap(430,23);tap(17,288);tap(430,288);
// Board check has a bottom Close button. Its upper-right corner is a
// touch calibration target and must never behave like the paper X.
tap(418,41);
const calibrated=events.length-1;
tap(313,244);
const flightPass=events.length;

for(let i=0;i<146;i++)idle(100);
tap(449,284);
const orbitPass=events.length;
for(let i=0;i<85;i++)idle(100);
const orbitEnd=events.length;
// Complete a whole round after both idle passes. Three low shots miss
// the hoop and bring up the scoreboard in the final scene.
tap(225,285);tap(180,233);tap(341,252);
for(let miss=0;miss<3;miss++){
  tap(220,235);
  for(let frame=0;frame<16;frame++)idle(100);
}
const native=execFileSync(compile('parity',[...engine,'web/bindings.cpp']),[],{
  input:events.map(row=>row.join(' ')).join('\n')+'\n',maxBuffer:events.length*360000,timeout:20000});
let p=0;
const views=new Set();
const ambientFrames=[0,0];
for(let i=0;i<events.length;i++){
  let [ms,held,x,y]=events[i];
  if(held>=0)wasm.pointer(held,x,y);
  let pixels=wasm.frame(ms,25,67,1);
  function compare(offset,n,what){
    let actual=Buffer.from(wasm.memory.buffer,offset,n);
    assert(actual.equals(native.subarray(p,p+n)),what+' diverged at input '+i);
    p+=n;
  }
  compare(pixels,480*320*2,'LCD pixels');
  let n=wasm.cue_samples();
  assert.equal(n,native.readInt32LE(p));p+=4;
  compare(wasm.effects(),n*2,'audio');
  n=wasm.atmosphere_samples();
  assert.equal(n,native.readInt32LE(p));p+=4;
  if(i===calibrated)assert.equal(wasm.read_state(0),13,'Keep Board check open for corner tests');
  if(i>=flightPass && i<orbitEnd && (i<orbitPass-2 || i>=orbitPass)){
    assert.equal(wasm.read_state(0),0,'Compare actual idle scene at '+i);
    assert.equal(wasm.read_state(1),i<orbitPass?1:0,'Wrong scene at '+i);
    assert.equal(wasm.read_state(5),0,'USB input still active at '+i);
    assert.equal(n,2400,'Missing standalone ambience at '+i);
    ambientFrames[wasm.read_state(1)]++;
  }
  compare(wasm.effects(),n*2,'scene ambience');
  for(let key=0;key<=12;key++){
    assert.equal(wasm.read_state(key),native.readInt32LE(p));p+=4;
  }
  views.add(wasm.read_state(0));
}
assert.equal(p,native.length);
assert.deepEqual(ambientFrames,[85,146],'Exercise complete flight and orbit passes');
assert.equal(wasm.read_state(0),9,'Ended on the result screen');
assert.deepEqual([...views].sort((a,b)=>a-b),Array.from({length:14},(_,i)=>i),'Every screen visited');
console.log(`Preview · ${events.length} native/WebAssembly frames match byte-for-byte, including sound and control state`);
// On laptops with reduced motion, the user can start either scene from
// the idle window without navigating settings or restarting the scene.
const snapshot=()=>Buffer.from(new Uint8Array(wasm.memory.buffer,wasm.frame(80,25,0,0),480*320*2));
for(let channel=0;channel<=1;channel++){
  wasm.setup(1);
  if(channel)wasm.switch_channel();
  const frozen=snapshot();
  assert.equal(wasm.read_state(11),1);
  assert(frozen.equals(snapshot()));
  wasm.start_motion();
  assert.equal(wasm.read_state(11),0);
  assert.equal(wasm.read_state(1),channel);
  assert(!frozen.equals(snapshot()));
}
console.log('Preview · both reduced-motion starts stay still until the user enables movement');
const image=readFileSync('install/Porthole.bin');
assert(!image.includes(Buffer.from('RIG PASS')),'Test image must stay out of the installer');
assert(image.includes(atlas),'Repackage firmware with fresh atlas');
for(const retired of ["Porthole %02X%02X","Porthole Link","Bluetooth","ble_gap_adv_start","NimBLE"]){
  assert(!image.includes(Buffer.from(retired)), 'Radio feature in release image: '+retired);
  assert(!preview.includes(retired), 'Radio feature in preview: '+retired);
}
assert(!image.includes(Buffer.from('http://192.168.4.1')));
assert.equal(image.readUInt32LE(0x8004),0x10000); // single factory app
assert.equal(image.readUInt32LE(0x8008),0xc00000);
assert(0x10000+0xc00000<=16*1024*1024);
assert(image.length<=0x10000+0xc00000 && image.length>atlas.length);
assert(atlas.length+480*320*2+24*1024<7*1024*1024);
console.log('Flash · '+(image.length-65536).toLocaleString('en-US')+' app bytes, '+
 (0xc10000-image.length).toLocaleString('en-US')+' bytes free in 12 MiB partition');
// Inspect the actual USB configuration in this install image. A 500 mA
// bus-powered speaker, UAC2 stereo PCM, data OUT and feedback IN only.
const configHeader=Buffer.from('0902980002010080fa080b000201002000','hex');
const at=image.indexOf(configHeader);
assert(at>65536 && image.includes(Buffer.from('Porthole Speaker\0')));
const config=image.subarray(at,at+image.readUInt16LE(at+2));
const descriptors=[];
for(let i=0;i<config.length;i+=config[i]){
  assert(config[i]>=2 && i+config[i]<=config.length);
  descriptors.push(config.subarray(i,i+config[i]));
}
assert.deepEqual(descriptors.filter(d=>d[1]===5).map(d=>d.toString('hex')),
                 ['07050105c40001','07058111040001']);
assert(descriptors.some(d=>d.toString('hex')==='062402010210'));
assert(descriptors.some(d=>d.length===16 && d[1]===0x24 && d[2]===1 && d[10]===2));
console.log('USB · 500 mA configuration, stereo 16-bit audio OUT and feedback only');
const report=readFileSync('docs/development.md','utf8');
const readme=readFileSync('README.md','utf8');
for (const bytes of [image.length, image.length-65536, 0xc00000]) {
  const formatted=bytes.toLocaleString('en-US');
  assert(report.includes(formatted)&&readme.includes(formatted),'Update the published flash sizes');
}
for (const bytes of [0xc10000-image.length, atlas.length])
  assert(report.includes(bytes.toLocaleString('en-US')),'Update the memory table');
const sha=createHash('sha256').update(image).digest('hex');
assert.equal(readFileSync('install/Porthole.sha256','utf8').trim(),sha+'  Porthole.bin');
console.log('Install · standalone app includes both themes, no radio UI, SHA-256 verified');
const flashPython=process.env.FLASH_PYTHON||'.local/flasher/bin/python';
if(existsSync(flashPython))run(flashPython,['tests/installer.py']);
else console.log('Installer integration omitted. Use Install.command --dry-run first, or set FLASH_PYTHON.');
run(process.env.PYTHON || 'python3',['tests/delivery.py']);
