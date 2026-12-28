// Two-seat daydream. The helmet, roundels, struts and silhouette follow the
// user's flying-ace references. Scarf and propeller have independent cycles.
import {ink,cream,chalk,honey,red,p,line,fill,e,dot,at,repeat,hatch,group} from './ink.mjs';
const pen='#201b26',olive='#7d8046',shade='#4d5738',tan='#d4c27c',scarlet='#ec4735',white='#fffdf2';
const draw=(d,c,w=2.8)=>p(d,c,pen,w);
const trace=(d,w=1.65)=>line(d,pen,w);
function cockade(x,y,s=1) {
  return at(x,y,e(0,0,21,9,white)+e(0,0,17,7,'#335ba5')+e(0,0,11,4.6,white)+e(0,0,7,2.9,scarlet),s,-6);
}
function pilot(smile) {
  return draw('M-16 29Q-23 20 -19 9L-6 -4L14 -3L19 25L4 35Z',white)
    +draw('M-21 3C-36 -28 -5 -41 14 -26Q25 -21 24 -7L14 12L-8 18Z','#965024')
    +draw('M-17 -12 Q-25 0 -34 -8 C-41 -16 -53 -12 -44 -2 Q-29 13 -18 5Z',pen)
    +trace('M-40 -6L-33 -3M-35 -8L-30 -6',1.2)
    +draw('M-15 6C-19 -13 -10 -26 7 -23C18 -22 21 -16 25 -13C37 -20 48 -9 45 3C43 13 29 16 20 13Q11 24 -2 19Q-10 17 -15 6Z',white)
    +fill('M-13 2Q-9 21 8 17L5 20L-4 19Q-14 15 -13 2Z','#cedbd7')
    +e(42,-8,6.5,5.5,pen)+e(43,-10,1.7,.8,white)
    +(smile?trace('M5 -6Q8 -10 11 -6M14 -8Q16 -12 19 -8',2.2):e(10,-7,1.65,4.1,pen)+e(18,-9,1.45,3.25,pen))
    +trace('M3 -14Q7 -17 10 -15M14 -17L17 -17 M-4 4Q2 18 20 12M-6 5L-2 2',2.1)
    +e(-9,6,4.3,2.2,'#ffb1a2')
    +trace('M31 6l1 -.5M36 4l1 -.5M32 3l1 -.5',1.1)
    +draw('M-17 -20Q-12 -33 9 -30L14 -23Q-1 -27 -12 -13Z','#bf7738',2.3)
    +at(-12,-25,e(0,0,10.7,7.4,'#b8753d',pen,2.5)+e(0,0,7,4.8,pen)+line('M-4 -1L0 -2','#83d0d4',1.6),1,-28)
    +at(8,-29,e(0,0,10.5,7.6,'#be7640',pen,2.4)+e(0,0,7,5.1,pen)+line('M-4 -1L0 -2','#a2e2df',1.8),1,14)
    +draw('M-21 -18L-10 -18L-12 1Q-19 10 -24 1L-26 -9Z','#b57140',2.4)
    +dot(-19,-4,5.1,tan,pen,2)
    +line('M-24 -14L-17 -15M-18 -7L-20 -5',cream,1.5)
    +draw('M-21 14Q-5 23 14 17L18 22Q0 29 -20 22Z',scarlet,2.1)
    +trace('M-16 18Q-7 22 1 22',1.1)
    +draw('M-6 29Q-1 32 8 26Q17 20 20 27Q29 26 24 34L9 38L-6 36Z',white,2.2)
    +trace('M12 28L14 31M18 26L20 30',1.4);
}
export function muffler(k) {
  const s=Math.sin(k),r=Math.cos(k);
  return draw(`M0 -1 C-13 ${-11+6*s} -32 ${4-11*r} -58 ${-8+s*9} L-56 ${-16+s*9} Q-27 ${-3-14*r} -13 -9L0 -5Z`,'#c03836',2.1)
    +draw(`M1 0C-17 ${-6+6*s} -30 ${15+12*r} -62 ${1+8*s}L-64 ${-8+8*s}C-37 ${6+9*r} -27 ${-13+6*s} -1 -8Z`,scarlet,2.4)
    +repeat(4,i=>trace(`M-63 ${-8+i*2.7+8*s}l-5 -1`,1.25))
    +line(`M-57 ${-3+8*s}Q-40 ${6+7*r} -27 ${-2+r*6}`,'#ff9f72',1.7);
}
export function woodstock() {
  return draw('M0 8L-5 2Q-13 5 -17 0L-10 -2L-17 -7L-8 -7L-14 -15L-4 -11L-6 -19L1 -12Q1 -22 5 -20C9 -19 3 -11 12 -8C20 -5 16 1 8 1Q6 5 3 5L2 11L7 16L0 17L-5 15Z','#ffe04d',2)
    +dot(6,-6,1.3,pen)+trace('M6 -2L12 -2M-7 1L-3 -1M-5 -6L-10 -10M-1 9L-7 8',1.3);
}
const wheel=at(0,0,e(0,0,9,13,'#473849',pen,2.6)+e(1,1,5.2,7.8,'#afa39e',pen,1.5)+dot(1,1,2.1,pen)+line('M-5 -7L-3 -9',chalk,1.5),1,-22);

export function plane(smile=false) {
  // Far wheel, lower plane and tail stay behind the pilot.
  return draw('M17 143L207 68Q213 66 225 70L255 78Q257 80 250 83L57 172Q51 174 43 169L17 151Z',shade)
    +draw('M17 142L206 66Q214 64 222 67L255 77L56 167Q52 169 48 167L16 148Z','#96954f')
    +line('M24 145L65 130M208 69L239 76',tan,2)
    +draw('M179 126L210 155L202 162L166 137L148 144L141 140L158 121Z','#a15c34')
    +at(207,158,wheel,.77)
    +draw('M98 86L43 72Q27 69 32 48C37 26 63 38 70 61Z',olive)
    +draw('M36 65L35 45Q44 28 61 43L59 67Z','#2f599c',2.3)
    +fill('M36 57L36 46Q38 39 49 39L47 65Z',scarlet)
    +fill('M43 39L51 40L50 66L42 64Z',white)
    +draw('M39 59L15 71L36 83L62 69L81 66L61 54Z',olive,2.3)
    +line('M20 72L36 64M65 62L72 64',tan,2)
    +trace('M31 66L46 75M53 61L59 69')
    +draw('M43 73L88 60L181 85Q204 94 199 119Q191 149 156 141C115 128 78 104 43 73Z',olive,3)
    +fill('M59 81Q120 116 164 119L190 107L187 130Q170 154 113 121Z',shade)
    +draw('M69 71Q88 52 143 78Q141 100 104 94L87 86Z','#492e29',2.5)
    +at(103,47,pilot(smile),1.06,-5)
    +draw('M80 77L130 90L169 91L183 115L151 124L95 97Z',olive,1.9)
    +line('M82 79L127 91',tan,3.1)
    +trace('M93 91L109 97M103 91L106 94M134 101L148 112',1.6)
    +draw('M148 86Q159 74 185 80L211 91Q231 108 214 137Q207 151 183 146L149 133Q131 115 148 86Z',scarlet,3)
    +fill('M140 105Q161 124 189 124L205 146L182 144L150 132Z','#b8272d')
    +trace('M163 137Q154 120 170 96Q177 86 185 83 M148 103L158 107L156 116L143 111',2)
    +line('M173 96Q182 83 195 87M152 94L154 89','#ffbb73',3)
    +at(201,119,e(0,0,23,28,'#a63128',pen,3)+e(2,1,18,23,'#402733',pen,2.4)
      +repeat(9,i=>at(1,1,draw('M-4 -19L4 -19L3 -6L-4 -6Z','#905540',1.7)+trace('M-3 -13L3 -13M-3 -16L3 -16',1.15),.99,i*40)),1,19)
    +draw('M112 116L132 167L139 166L172 140L165 135L138 153L125 112Z','#b57644',2.8)
    +at(137,167,wheel,1.07)
    +trace('M56 147L56 114M85 148L88 100M222 78L218 41M196 78L190 51',5.1)
    +line('M56 145L56 116M85 146L88 104M221 77L218 43M196 77L190 51','#cc8649',1.9)
    +trace('M55 124L85 146M56 149L87 110M219 45L196 77M193 55L222 77',1)
    +draw('M10 131L11 125L199 32Q204 29 210 31L249 39L249 44Q247 46 241 48L56 155Q49 159 38 152Z',shade,3.1)
    +draw('M12 124L198 29Q202 27 209 28L248 38Q251 40 244 43L55 150Q52 153 45 150L13 131Q8 128 12 124Z',olive,2.9)
    +line('M18 125L85 92M92 88L196 34M207 31L237 39','#d3c983',2.9,.9)
    +draw('M99 80L127 65L166 87L138 103Z',white,2.3)
    +trace('M114 72L152 95M73 97L111 118M146 57L180 78M165 48L199 65 M79 111L104 121',1.6)
    +at(55,125,cockade(0,0,1.21),1,-14)
    +at(203,45,cockade(0,0,.96),1,-5)
    +hatch(76,132,6,6,-9,shade,1.25,.83);
}
export function prop(angle) {
  const a=Math.sin(angle)*12,b=-Math.cos(angle)*45;
  const blade=draw(`M-3 -2Q${a-6} ${b*.78} ${a} ${b}Q${a+6} ${b*.89} 3 2Z`,'#643e32',1.7)
    +line(`M${a*.85-1.2} ${b*.85}l2 1`,honey,2.7);
  return e(0,0,13,46,white,'none',0,.26)
    +trace('M-7 -39Q-3 -54 5 -46M15 -18Q20 11 12 31 M-8 43Q-3 53 6 46',1.45)
    +line('M12 -28Q17 -13 15 -5M13 22L10 34 M-12 -15Q-12 -24 -8 -30',white,2.4)
    +blade+at(0,0,blade,1,180)
    +draw('M-10 -9C-3 -14 14 -6 14 0C14 6 -4 11 -10 9C-17 5 -16 -5 -10 -9Z','#b26438',2.3)
    +line('M-6 -6L2 -4',cream,1.75)+dot(8,1,1.3,pen);
}
