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
run(compile('engine',engine),[]);
run(compile('audio'),[]);
run(process.env.CC||(useXcode?'xcrun':'cc'),[...(useXcode&&!process.env.CC?['clang']:[]),
  '-std=c99','-O2','-c','firmware/main/qr/qrcodegen.c','-o','.build/qr.o']);
run(compile('qr',['.build/qr.o']),[]);
const preview=readFileSync('Preview.html','utf8');
const src=readFileSync('web/preview.js','utf8');
const b64=expression=>Buffer.from(preview.match(expression)[1],'base64');
const cabinet=b64(/data:image\/webp;base64,([A-Za-z0-9+/=]+)/);
assert(cabinet.equals(readFileSync('web/pine.webp')),'Regenerate Preview.html with the current Pine cabinet');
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
tap(444,21);tap(417,42);tap(360,287);tap(333,152);tap(145,210);tap(300,256);
idle(100);tap(33,287);tap(287,212);tap(17,32);tap(430,23);tap(17,288);tap(430,288);
const native=execFileSync(compile('parity',[...engine,'web/bindings.cpp']),[],{
  input:events.map(row=>row.join(' ')).join('\n')+'\n',maxBuffer:events.length*360000,timeout:20000});
let p=0;
const views=new Set();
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
  for(let key=0;key<=10;key++){
    assert.equal(wasm.read_state(key),native.readInt32LE(p));p+=4;
  }
  views.add(wasm.read_state(0));
}
assert.equal(p,native.length);
assert(views.size>=12,'Expected at least 12 screens, found '+[...views]);
console.log(`Preview · ${events.length} native/WebAssembly frames match byte-for-byte, including sound and control state`);
const html=readFileSync('firmware/main/player.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
const mocks=new Map();
const document={getElementById(id){if(!mocks.has(id))mocks.set(id,{});return mocks.get(id);}};
const scope=vm.createContext({File, document, window:{addEventListener(){}}});
new vm.Script(script).runInContext(scope);
const file=scope.checkFile();
const data=Buffer.from(await file.arrayBuffer());
assert.equal(data.readUInt32LE(24),44100);assert.equal(data.readUInt16LE(22),2);
assert.equal(data.length,44+44100*3*4);
const left=new Float32Array([-1,1,0.5,-0.5,2,0]);
const right=new Float32Array([-1,1,-0.5,0.5,2,0]);
const out=Buffer.from(scope.encode({numberOfChannels:2,getChannelData:i=>i?right:left},0,6));
assert.deepEqual([...new Int16Array(out.buffer,out.byteOffset,6)],[-32768,32767,0,0,32767,0]);
const mono=Buffer.from(scope.encode({numberOfChannels:1,getChannelData:i=>left},2,2));
assert.equal(mono.readInt16LE(0),16384);assert.equal(mono.readInt16LE(2),-16384);
console.log('Wi-Fi · test WAV, channel mixing, clipping and little-endian PCM passed');
const image=readFileSync('install/Porthole.bin');
assert(!image.includes(Buffer.from('RIG PASS')),'Test image must stay out of the installer');
assert(image.includes(atlas),'Repackage firmware with fresh atlas');
assert(image.includes(Buffer.from(html)),'Repackage firmware with fresh player');
const sha=createHash('sha256').update(image).digest('hex');
assert.equal(readFileSync('install/Porthole.sha256','utf8').trim(),sha+'  Porthole.bin');
console.log('Install · app includes atlas and phone player, SHA-256 verified');
const flashPython=process.env.FLASH_PYTHON||'.local/flasher/bin/python';
if(existsSync(flashPython))run(flashPython,['tests/installer.py']);
else console.log('Installer integration omitted. Use Install.command --dry-run first, or set FLASH_PYTHON.');
run(process.env.PYTHON || 'python3',['tests/delivery.py']);
