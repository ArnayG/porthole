import {ink,cream,chalk,honey,red,mint,p,line,fill,e,dot,rect,at,repeat,hatch,label,hand,body,group} from './ink.mjs';
const blue='#354462', pale='#b1c3ca';
export const speaker=p('M-13 -5L-8 -5L-2 -11L-2 11L-8 5L-13 5Z',cream,ink,2.15)
  +line('M3 -5Q8 0 3 5M7 -9Q16 0 7 10',ink,2.55);
export const journal=p('M-12 -9L-1 -8L0 -6L2 -9L13 -10L12 8L1 10L0 11L-3 9L-12 9Z',chalk,ink,2.3)
  +line('M0 -7L0 9M-9 -4L-4 -3M-9 1L-5 2M4 -4L9 -5 M4 1L8 0',ink,1.6);
export const gamepad=p('M-14 -5Q-13 -12 -6 -10L-2 -8L4 -8Q13 -14 15 -3L17 6Q16 14 10 10L5 5L-5 5L-10 10Q-18 14 -16 5Z',cream,ink,2.6)
  +line('M-10 -2L-4 -2M-7 -5L-7 1',ink,2.4)+dot(6,-1,1.8,ink)+dot(10,-4,1.8,ink);
const gear=repeat(8,i=>at(0,0,line('M0 -11L0 -14',cream,5),1,45*i))
  +dot(0,0,11.9,cream)+dot(0,0,5.4,blue);
const miniPlane=at(0,0,p('M0 -16Q4 -16 4 -4L16 3L16 7L4 4L3 11L8 14L8 16L0 15L-8 16L-8 14L-3 11L-4 4L-16 7L-16 3L-4 -4Q-4 -15 0 -16Z',cream,'none'),.9,41);
const miniPlanet=group('rotate(-30)',dot(0,0,10,honey)+e(0,0,17,4,'none',ink,5)+e(0,0,17,4,'none',cream,2.7)+fill('M-9 -2L-8 -6Q0 -13 9 -4L9 0L-9 -1Z',honey));
function button(x,w,name,icon,c,shadow,sky) {
  return at(x,286,
    rect(-w/2-2,-20,w+4,46,11,sky?'#442a27':'#11172e',ink,2.1)
    +rect(-w/2,-20,w,43,10,shadow,ink,2.65)
    +p(`M${-w/2+10} -20L${w/2-10} -20Q${w/2} -20 ${w/2} -10L${w/2} 8Q${w/2} 17 ${w/2-11} 17L${-w/2+10} 17Q${-w/2} 17 ${-w/2} 6L${-w/2} -10Q${-w/2} -20 ${-w/2+10} -20Z`,c,ink,2.2)
    +line(`M${-w/2+5} -9Q${-w/2+5} -16 ${-w/2+14} -16L${w/2-21} -16 M${w/2-15} -16L${w/2-11} -16`,chalk,1.95,.8)
    +at(name==='Sound'?-32:name==='Log'?-20:-26,-1,icon,name==='Play'?.91:.92)
    +label(name,14,6,name==='Sound'?20:22,ink,hand,'center',-2)
    +hatch(w/2-14,14,3,3,-5,shadow,1,.7,3));
}
function dial(x,glyph,sky) {
  return at(x,286,dot(0,2,23,sky?'#7e452a':'#1e2a40',ink,2.5)
    +dot(0,-1,21,sky?'#efb660':pale,ink,2.3)
    +dot(0,-1,17.5,blue,ink,1.8)
    +line('M-19 -5Q-15 -20 0 -20M6 -19L9 -18',chalk,2)
    +at(0,-1,glyph));
}
const screw=(x,y,a=33)=>at(x,y,dot(0,1,5,blue,ink,1.2)+dot(0,0,4.7,pale,ink,1.7)+line('M-2.5 0L2.5 0',ink,1.45),1,a);
function consoleTrim(sky) {
  if(sky) return p('M-6 213Q112 274 230 242Q381 251 486 212V325H-5Z','#b86b3d',ink,4)
    +fill('M0 224Q85 269 250 250Q421 261 481 221V320H-3Z','#874832')
    +repeat(10,i=>line(`M${i*51-40} 316 q15 -5 40 -1 t40 -2M${i*51-10} 260q12 0 26 -4`,'#573b34',1,.73))
    +line('M-8 220Q49 255 157 250Q227 246 335 250Q434 251 489 217',ink,18)
    +line('M-8 220Q49 255 157 250Q227 246 335 250Q434 251 489 217','#8a4a2d',12)
    +line('M-8 217Q49 252 157 247Q227 243 335 247Q434 248 489 214','#d68546',3.2)
    +repeat(53,i=>{const x=i*9+2,y=254-(x<94?Math.pow(94-x,2)*.0027:x>386?Math.pow(x-386,2)*.0027:0)-Math.cos((x-240)*.019)*1.6;
      return line(`M${x} ${y}l4 ${(240-x)*-.005}`,'#ffe1a5',1.5,.91);})
    +screw(9,308)+screw(470,308,-23);
  return p('M-4 212Q20 250 75 251Q139 252 200 251L408 251Q463 249 485 211V325H-4Z',pale,ink,4)
    +p('M-3 241Q38 263 67 258L412 258Q453 257 485 237V323H-3Z','#64758a',ink,2.6)
    +fill('M0 272L26 280L59 267L64 320H-4ZM482 268L445 280L418 265L412 323H482Z','#485776')
    +line('M-4 238Q38 259 68 255L412 255Q453 253 483 232',chalk,2,.83)
    +p('M58 322L57 273L63 259L412 259L422 270L421 323Z',blue,ink,2.5)
    +line('M64 266L68 262L407 262M62 316L416 316','#8a9eb0',1.4)
    +screw(9,309)+screw(471,309,-34)+hatch(17,258,5,2,-4,ink,1,.95);
}
function rim(){
  const gasket='M-13 223Q-5 142 1 87Q4 17 73 4Q222 -7 405 4Q478 11 480 89L492 223';
  return line(gasket,ink,48)+line(gasket,'#4e5f77',41)
    +line(gasket,'#141e32',32)+line(gasket,'#96abb6',25)+line(gasket,'#d8d6c5',14)
    +line('M11 83Q11 52 30 36M47 25Q63 15 99 15M402 11Q438 16 451 36M465 59L468 81',chalk,2.3)
    +line('M19 102L0 99M28 36L11 24M120 0L122 15M360 0L358 15M449 34L461 16M462 95L480 93',ink,2)
    +screw(13,63)+screw(51,12,-24)+screw(431,13,12)+screw(469,64,-30)
    +p('M155 -5L161 10L172 16L309 16L322 8L326 -5Z',blue,ink,2.8)
    +rect(170,-4,90,13,3,'#15233a',ink,1.7)
    +repeat(10,i=>rect(174+i*8.4,0,5,6,1,i<7?'#65cdb7':'#38506b'))
    +dot(276,2,5,red,ink,1.8)+dot(292,2,5,honey,ink,1.8)+dot(308,2,5,mint,ink,1.8)
    +line('M7 124L4 159M473 120L475 163',cream,1.65)
    +at(6,194,rect(-10,-21,14,42,4,'#daa85b',ink,2)+repeat(4,i=>line(`M-5 ${i*9-13}l8 6`,ink,4)))
    +at(474,194,rect(-4,-21,14,42,4,'#daa85b',ink,2)+repeat(4,i=>line(`M-3 ${i*9-13}l8 6`,ink,4)));
}
export function cabin(sky) {
  return (sky?line('M-7 237Q3 159 13 118M488 231L472 111','#422c30',14)
    +line('M-7 237Q3 159 13 118M488 231L472 111','#d38e4a',8)
    +line('M0 225L13 118L-6 88M478 220L471 110L488 76',ink,2.2)
    +screw(13,119)+screw(471,110):rim())
    +consoleTrim(sky)+dial(30,at(0,0,gear,.86),sky)+dial(450,sky?miniPlanet:miniPlane,sky)
    +button(111,92,'Log',journal,cream,'#b19073',sky)
    +button(229,116,'Play',gamepad,sky?'#ffa361':honey,sky?'#bd5e3d':'#d77731',sky)
    +button(355,112,'Sound',speaker,mint,'#418e94',sky);
}
