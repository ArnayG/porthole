import {ink,cream,chalk,honey,red,mint,p,line,fill,e,dot,rect,at,repeat,hatch,seed,group,stars5,label} from './ink.mjs';
export const rock=p('M-16 -1L-10 -13L1 -16L12 -9L16 2L8 14L-6 14L-14 9Z','#b27864',ink,2.6)
  +fill('M-15 -2L-10 -12L1 -14L10 -8L-2 -5L-7 1Z','#ffca8a')
  +fill('M-12 8L-2 8L9 0L12 -6L15 2L8 12L-5 13Z','#74455a')
  +e(-5,-5,3.8,2.7,'#784b46')+e(5,2,2,2,'#744535')+hatch(-3,12,3,4,-7,ink,1);
export const thunder=p('M-17 1Q-20 -8 -11 -9C-10 -21 9 -21 10 -9Q18 -10 17 0L11 5L-12 5Z','#7388ab',ink,2.6)
  +line('M-13 -5L-9 -6L-6 -11M0 -13L4 -12',cream,1.6)
  +p('M-5 -3L6 -4L2 4L8 4L-4 18L-2 8L-10 8Z',honey,ink,2.2);
export const bolt=p('M-3 -13L8 -13L3 -3L10 -3L-6 14L-3 2L-11 2Z',honey,ink,2.3);
export const letter=at(0,0,rect(-15,-11,30,22,3,cream,ink,2.4)
  +line('M-13 8L-6 0M6 0L13 8',ink,1.6)
  +p('M-14 -8L-1 3L13 -8','#ffdfaa',ink,1.9)+dot(0,2,3.5,red,ink,1.4),1,-10);
export const hoop=e(0,1,10,27,'none',ink,9)+e(0,1,10,27,'none',honey,4.5)+line('M0 -26Q-7 -26 -9 -9',chalk,2.2)
  +line('M-10 -2L-10 3M7 -18L9 -12M4 25L7 22',red,4);
export function page() {
  const rnd=seed(301);
  return rect(7,9,427,284,15,ink,'none',0,.58)
    +rect(3,5,427,283,14,'#bb713d',ink,2.9)
    +rect(6,2,421,279,11,'#d7b58e',ink,2)
    +p('M11 1Q128 4 225 2L412 1Q425 1 425 11L424 239L426 264Q426 276 414 276L17 278Q5 278 5 268L6 11Q6 2 11 1Z','#fff3d3',ink,2.7)
    +repeat(9,i=>line(`M9 ${59+i*24}q167 2 411 -1`,'#a1c4be',.95,.62))
    +line('M34 5L34 274','#e29078',1.4,.6)
    +repeat(9,i=>{
      const y=21+29*i+rnd()*2;
      return dot(18,y,4.2,'#4c3948')+p(`M18 ${y}q-18 -6 -17 7`,'none',ink,4.8)
        +line(`M16 ${y}q-14 -5 -15 6`,pale,2.3);})
    +line('M403 270L417 267L419 251',ink,1.2,.5)
    +hatch(380,273,6,6,-7,'#b57746',1.1,.6);
}
const pale='#c6d4d3';
export function reward() {
  return at(-7,19,p('M-6 -10L9 -10L2 15L-3 10L-12 13Z',red,ink,2.25),1,5)
    +at(7,19,p('M-9 -10L6 -10L12 13L3 10L-2 15Z',red,ink,2.25),1,-5)
    +dot(0,0,22,honey,ink,2.6)+dot(0,0,17,'#ef9842','#c77932',1.7)+stars5(cream,ink,1.9)
    +line('M-18 -6Q-12 -19 -3 -19',white,2);
}
const white=chalk;
