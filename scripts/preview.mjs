import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import {deflateSync} from 'node:zlib';
import assert from 'node:assert/strict';
fs.mkdirSync('.build',{recursive:true});
const argv=['c++','-target','wasm32-freestanding','-std=c++17','-O3','-fno-exceptions','-fno-rtti',
   '-nostdlib','-fno-stack-protector','-mbulk-memory','-Wl,--no-entry','-Wl,--export-dynamic',
   '-Wl,--initial-memory=8388608','-Icore','web/bindings.cpp','core/world.cpp',
   'core/games.cpp','core/paint.cpp','core/render.cpp','-o','.build/porthole.wasm'];
if (process.env.ZIG) execFileSync(process.env.ZIG,argv,{stdio:'inherit'});
else execFileSync(process.env.PYTHON||'python3',['-m','ziglang',...argv],{stdio:'inherit'});
const module=fs.readFileSync('.build/porthole.wasm');
const art=fs.readFileSync('firmware/main/atlas.bin');
const wasm=(await WebAssembly.instantiate(module)).instance.exports;
assert.equal(wasm.asset_bytes(),art.length);
const b64=file=>fs.readFileSync(file).toString('base64');
const html=fs.readFileSync('web/preview.html','utf8')
  .replace('/* CSS */',()=>fs.readFileSync('web/preview.css','utf8'))
  .replace('/* JS */',()=>fs.readFileSync('web/preview.js','utf8'))
  .replace('__PINE__',b64('web/pine.webp'))
  .replace('__WASM__',module.toString('base64'))
  .replace('__ART__',deflateSync(art,{level:9}).toString('base64'))
  .replace('__HAND__',b64('node_modules/@fontsource/kalam/files/kalam-latin-700-normal.woff2'))
  .replace('__BODY__',b64('node_modules/@fontsource/atkinson-hyperlegible/files/atkinson-hyperlegible-latin-700-normal.woff2'))
  .replace('__LICENSES__',()=>fs.readdirSync('fonts').filter(f=>f.endsWith('.txt')).sort().map(f=>fs.readFileSync('fonts/'+f,'utf8')).join('\n'));
fs.writeFileSync('Preview.html',html);
console.log(`Built Preview.html (${Buffer.byteLength(html)} bytes, ${module.length} bytes of WebAssembly)`);
