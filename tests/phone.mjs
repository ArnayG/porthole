// Encode a synthetic stereo sweep with the shipping Apple app, then decode
// the actual BLE writes with the ESP32 audio implementation. No radio needed.
import {execFileSync} from 'node:child_process';
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {resolve} from 'node:path';
import assert from 'node:assert/strict';
const RATE=44100, N=8*RATE;
const wav=Buffer.alloc(44+N*4);
wav.write('RIFF',0);wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);
wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(2,22);
wav.writeUInt32LE(RATE,24);wav.writeUInt32LE(RATE*4,28);
wav.writeUInt16LE(4,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(N*4,40);
for(let i=0;i<N;i++){
    // A low-level sweeping test tone with equal but opposite DC offsets.
    const t=i/RATE,x=Math.round(1400*Math.sin(2*Math.PI*(172*t+43*t*t)));
    wav.writeInt16LE(x+55,44+4*i);
    wav.writeInt16LE(x-55,46+4*i);
}
mkdirSync('.build',{recursive:true});
writeFileSync('.build/speaker-check.wav',wav);
process.env.DEVELOPER_DIR ||= '/Applications/Xcode.app/Contents/Developer';
const run=(binary,args)=>execFileSync(binary,args,{stdio:'inherit',timeout:120000});
run('xcrun',['clang++','-std=c++17','-O2','-c','-Ifirmware/main','tests/LinkBridge.cpp','-o','.build/Bridge.o']);
run('xcrun',['swiftc','-import-objc-header','tests/LinkBridge.h','.build/Bridge.o','-lc++','-O','-swift-version','5','-module-cache-path',resolve('.build/module-cache'),
  'link/Sources/Codec.swift','link/Sources/Transfer.swift','tests/Phone.swift','tests/Transport.swift','-o','.build/phone']);
run('xcrun',['clang++','-std=c++17','-O2','-Ifirmware/main','tests/link.cpp','-o','.build/apple-decode']);
const cases=[20,64,182,244].map(mtu=>({mtu,input:'.build/speaker-check.wav'}));
if(process.env.EXTENDED_AUDIO==='1'){
  for(const extension of ['aiff','m4a','mp3','flac']){
    const input='.build/check.'+extension;
    run('ffmpeg',['-y','-loglevel','error','-nostdin','-i','.build/speaker-check.wav','-ar','48000','-ac','1',input]);
    cases.push({input,mtu:182});
  }
}
for (const {mtu,input} of cases) {
  run('.build/phone',[input,'.build/ble.dat',String(mtu)]);
  const pcm=execFileSync('.build/apple-decode',['read'],{input:readFileSync('.build/ble.dat'),maxBuffer:1000000,timeout:8000});
  const padded=input.endsWith('.mp3');
  assert(Math.abs(pcm.length/2-8*48000)<=(padded?3840:960));
  // The converter's filter can introduce a few samples of latency.
  let best=0;
  for(let shift=padded?-3000:-30;shift<=30;shift++){
    let energy=0,reference=0,cross=0;
    for(let i=3000;i<pcm.length/2-5000;i+=103){
      const t=(i+shift)/48000;
      const s=pcm.readInt16LE(i*2);
      const expected=1400*Math.sin(2*Math.PI*(172*t+43*t*t));
      energy+=s*s;reference+=expected*expected;cross+=expected*s;
    }
    const r=cross/Math.sqrt(energy*reference);
    if(r>best)best=r;
  }
  console.log(input+' → ESP · '+pcm.length/2+' audio samples, correlation '+best.toFixed(5));
  assert(best>0.985,'Unexpected sample rate, block order or distortion');
}
