// Run from the project root. Generates the RGB565 art and glyph masks in main/.
const fs=require('fs'),{Resvg}=require('@resvg/resvg-js');
const ot=require('opentype.js'),woff2=require('wawoff2');
const base='main/',out=[],drawings=[],fonts=[],letters=[];
let length=0;
function push(data){const pad=(-data.length)&3,at=length;out.push(data,Buffer.alloc(pad));length+=data.length+pad;return at}
function raster(src,w){return new Resvg(src,{font:{loadSystemFonts:false},fitTo:{mode:'width',value:w}}).render()}
function sprite(name,src,w,solid=false){
 const obj=raster(src,w),px=obj.pixels,h=obj.height,alpha=Buffer.alloc(w*h),rgb=Buffer.alloc(w*h*2);
 for(let n=0;n<w*h;n++){
 const o=n*4,r=px[o],g=px[o+1],b=px[o+2],a=px[o+3];
 alpha[n]=a;
 const chan=c=>a?Math.min(255,Math.round(c*255/a)):0;
 rgb.writeUInt16LE((chan(r)>>3)<<11|(chan(g)>>2)<<5|(chan(b)>>3),n*2);
 }
 const start=push(rgb);
 drawings.push([name,w,h,start,solid?0:push(alpha)]);
}
function shape(svg){return `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" stroke="#ffdc84" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" fill="none">${svg}</svg>`}
const sky=fs.readFileSync('art/day.svg');
sprite('day',sky,480,true);
sprite('weather',shape('<path d="M14 11a4.5 4.5 0 1 0-8 3M10 2V1M3 5 2 4m15 1 1-1M2 11H1m17-1h2M8 21h10a3.5 3.5 0 1 0-.4-7 4.5 4.5 0 0 0-8.5-.5A3.8 3.8 0 1 0 8 21Z"/>'),29);
sprite('timer',shape('<circle cx="12" cy="14" r="8"/><path d="M9 2h6m-3 0v4m0 4v4l3 2m3-8 2-2"/>'),29);
sprite('games',shape('<path d="M7 6H17Q21 6 22 14L22 17Q22 22 17 18L15 16H9L6 19Q1 21 2 15L3 10Q4 6 7 6Z"/><path d="M6 11H10 M8 9V13 M15 12H15.2 M18 10H18.2" />'),29);
sprite('moon',shape('<path d="M20.5 14.3A9 9 0 0 1 9.7 3.5a9 9 0 1 0 10.8 10.8Z"/><path d="M17 3v5m-2.5-2.5h5"/>'),29);
sprite('gear',shape('<path d="M10 3h4l1 3 3 1 2-1 2 4-2 2v1l2 2-2 4-3-1-2 1-1 3h-4l-1-3-2-1-3 1-2-4 2-2v-2l-2-2 2-4 3 1 2-1z"/><circle cx="12" cy="12" r="3.3"/>'),26);
sprite('mic',shape('<rect x="9" y="2" width="6" height="12" rx="3"/><path d="M5 9v2a7 7 0 0 0 14 0V9M12 18v4m-4 0h8"/>'),24);
require('./game_art.cjs')(sprite);
require('./lodge_art.cjs')(sprite);
require('./room.cjs')(sprite);
async function build(){
 const data=await woff2.decompress(fs.readFileSync('art/bold.woff2'));
 const face=ot.parse(data.buffer.slice(data.byteOffset,data.byteOffset+data.length));
 for(const [name,size] of [['hint',15],['label',18],['body',21],['title',25],['heading',33],['big',46],['digits',78]]){
  fonts.push(name);
  for(let n=32;n<=126;n++){
   const ch=String.fromCharCode(n);
   if(size>50 && !'0123456789:.-'.includes(ch)){letters.push([0,0,0,0,0,16]);continue}
   const p=face.getPath(ch,0,0,size),b=p.getBoundingBox(),x=Math.floor(b.x1)-1,y=Math.floor(b.y1)-1,w=Math.ceil(b.x2)-x+1,h=Math.ceil(b.y2)-y+1;
   const src=`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="${x} ${y} ${w} ${h}">${p.toSVG(3)}</svg>`;
   const px=raster(src,w).pixels,m=Buffer.alloc(w*h);
   for(let k=0;k<m.length;k++)m[k]=px[k*4+3];
   letters.push([push(m),w,h,x,y,Math.round(face.getAdvanceWidth(ch,size))]);
  }
 }
 const pack=Buffer.concat(out);
 const header=`#pragma once
#include <stdint.h>
namespace atlas {
enum Image {${drawings.map(s=>s[0]).join(',')}};
struct Sprite {unsigned width,height,rgb,mask;};
inline constexpr Sprite images[]={
${drawings.map(d=>'{'+d.slice(1).join(',')+'}').join(',\n')}};
enum Font {${fonts.join(',')}};
struct Letter {uint32_t offset;uint8_t w,h;int8_t x,y,advance;};
inline constexpr Letter glyphs[]={
${letters.map(d=>'{'+d.join(',')+'}').join(',\n')}};
inline constexpr unsigned bytes=${pack.length};
}
`;
 fs.writeFileSync(base+'atlas.hpp',header);fs.writeFileSync(base+'art.bin',pack);
 fs.writeFileSync(base+'art.z',require('node:zlib').deflateSync(pack,{level:9}));
 console.log(drawings.length,'pictures,',letters.length,'glyphs,',pack.length,'bytes');
}
build().catch(e=>{console.error(e);process.exit(1)});

