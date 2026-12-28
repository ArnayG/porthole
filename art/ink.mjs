// Drawing vocabulary shared by the two independently composed scenes.
import fs from 'node:fs';
import opentype from 'opentype.js';
import woff2 from 'wawoff2';
async function font(name) {
  const bytes = await woff2.decompress(fs.readFileSync(
    `node_modules/@fontsource/${name}/files/${name}-latin-700-normal.woff2`));
  return opentype.parse(bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.length));
}
export const hand = await font('kalam');
export const body = await font('atkinson-hyperlegible');
export const ink = '#182038', cream = '#fff3d2', chalk = '#fffdf1', honey = '#ffcb53', red = '#f9694c', mint = '#80e3d0';
export function seed(n) {
  return () => ((n = (Math.imul(1664525, n) + 1013904223) >>> 0) / 4294967296);
}
export const repeat = (n,f) => Array.from({length:n},(_,i)=>f(i)).join('');
export const group = (transform,svg,opacity=1) => `<g transform="${transform}" opacity="${opacity}">${svg}</g>`;
export const at = (x,y,svg,scale=1,angle=0) => group(`translate(${x} ${y}) rotate(${angle}) scale(${scale})`,svg);
export const style = (fill,stroke,w,opacity) =>
  `fill="${fill}" stroke="${stroke}" stroke-width="${w}" opacity="${opacity}"`;
export const p = (d,fill='none',stroke=ink,w=2.6,opacity=1) =>
  `<path d="${d}" ${style(fill,stroke,w,opacity)}/>`;
export const line = (d,s=ink,w=1.6,o=1) => p(d,'none',s,w,o);
export const fill = (d,c,o=1) => p(d,c,'none',0,o);
export const e = (x,y,rx,ry,c='none',s='none',w=2,o=1) =>
  `<ellipse cx="${x}" cy="${y}" rx="${rx}" ry="${ry}" ${style(c,s,w,o)}/>`;
export const dot = (x,y,r,c,s='none',w=2,o=1) => e(x,y,r,r,c,s,w,o);
export const rect = (x,y,a,b,r,c,s='none',w=1,o=1) =>
  `<rect x="${x}" y="${y}" width="${a}" height="${b}" rx="${r}" ${style(c,s,w,o)}/>`;
export const clip = (id,shape,children) =>
  `<defs><clipPath id="${id}">${shape}</clipPath></defs><g clip-path="url(#${id})">${children}</g>`;
export function gradient(id,stops,attributes='x1="0%" y1="0%" x2="0%" y2="100%"',type='linear') {
  return `<defs><${type}Gradient id="${id}" ${attributes}>` +
    stops.map(([offset,color,opacity=1])=>`<stop offset="${offset}%" stop-color="${color}" stop-opacity="${opacity}"/>`).join('')+
    `</${type}Gradient></defs>`;
}
export function label(text,x,base,size,c=ink,face=hand,align='center',angle=0) {
  const w = face.getAdvanceWidth(text,size);
  return at(x,base,fill(face.getPath(text,align==='center'? -w/2:align==='right'? -w:0,0,size).toPathData(2),c),1,angle);
}
export const star = (x,y,r,c=chalk) => at(x,y,fill(
  'M-.8 -10 Q.7 -1 7 -.3 Q1.5 1 .3 10 Q-1 1 -7 .5 Q-.7 -.8 -.8 -10',c),r/10);
export function hatch(x,y,n,dx,dy,color=ink,width=1,alpha=.58,space=3) {
  return repeat(n,i=>line(`M${x+i*space} ${y+(i%2)} l${dx} ${dy+(i%3)}`,color,width,alpha));
}
export function stars5(c=honey,s=ink,w=2.2) {
  return p('M-.4 -14 Q1 -15 5 -5 L14 -4 Q16 -3 8 4 L9 13 Q9 15 0 10 L-10 14 Q-11 13 -9 4 L-15 -3 Q-16 -5 -5 -5Z',c,s,w)
    + line('M-9 -2 L-3 -3 L-.8 -9',chalk,1.8,.89);
}
export const heart = p('M0 10 C-4 7 -14 0 -10 -7 Q-6 -13 0 -7 Q7 -13 10 -7 C14 0 5 7 0 10Z','#ff645e',ink,1.8)+line('M-7 -4 Q-7 -6 -5 -6',chalk,2);
