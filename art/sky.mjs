import {ink,cream,chalk,honey,mint,p,line,fill,e,dot,rect,group,at,repeat,hatch,seed,gradient} from './ink.mjs';
export function cloud(warm=false) {
  return p('M-58 10Q-64 -2 -46 -7Q-44 -18 -31 -17C-26 -47 20 -49 23 -18Q41 -23 45 -6Q62 -4 60 10Q58 15 41 14Q26 20 10 16Q-13 23 -32 16Q-54 20 -58 10Z',warm?'#fff5dd':chalk,'#497990',1.8)
    +fill('M-57 6Q-44 11 -32 5Q-23 12 -12 6Q4 1 6 -10Q7 -1 15 1Q31 4 38 -5Q39 6 54 5L59 9Q60 14 40 13Q24 20 9 15Q-11 22 -31 15Q-54 19 -57 6Z',warm?'#ffcda3':'#b1d8e3')
    +line('M-35 -8Q-26 -11 -25 -18M15 -10Q21 -19 31 -17M-48 11L-24 12M18 12L32 10','#6496ac',1.55)
    +line('M-52 12L-36 13M-9 15L13 13',chalk,2.1);
}
export function balloon() {
  return line('M-9 18L-5 37M9 18L5 37',ink,1.6)
    +rect(-5,34,10,8,2,'#be7341',ink,2)
    +line('M-4 36L3 36',honey,1.6)
    +p('M-8 24C-13 10 -29 8 -29 -12C-29 -47 28 -49 29 -13C30 3 10 15 8 24Z','#ee6154',ink,2.5)
    +p('M0 -38C-30 -31 -22 -1 -6 23L-2 23C-10 -7 -7 -27 0 -38Z',cream,ink,1.4)
    +p('M2 -38C27 -31 24 -6 5 23L2 23C10 -11 8 -29 2 -38Z',cream,ink,1.4)
    +fill('M12 -35Q30 4 -19 6L-8 23L8 23Q45 -15 12 -35','#b03b50',.35)
    +rect(-8,21,16,5,2,honey,ink,1.8)
    +line('M-22 -18Q-20 -25 -15 -28M-23 -13L-23 -10',chalk,3.2);
}
export function sun() {
  return repeat(12,i=>at(0,0,line('M0 -29 L1 -38','#d68636',2.8),1,i*30))
    +dot(0,0,22,honey,'#b96a29',2.5)+line('M-17 0Q-14 -14 0 -17M7 -15L9 -15',cream,4);
}
export function ridge() {
  return p('M-68 40L-39 2L-31 0L-8 -35L0 -40L9 -31L20 -12L28 -8L61 39L61 48H-68Z','#509ab4','#28496b',2.2)
    +fill('M-7 -34L3 -33L9 -23L-5 -3L-15 1L-28 24L-58 39L-22 -2Z','#87c5d3')
    +fill('M-7 -31L1 -36L20 -11L28 -6L59 39L23 25L-1 17L7 1L0 -3L4 -17Z','#427692')
    +p('M-31 0L-10 -34L0 -41L8 -34L19 -14L29 -7L38 6L19 -2L18 5L6 -6L0 1L-6 -11L-12 -6L-12 -14L-20 -4L-20 -11Z',chalk,'#28496b',2)
    +fill('M0 -39L7 -32L18 -13L28 -6L33 2L17 -5L16 1L5 -9L-1 -2L4 -15L-1 -14L4 -24Z','#abd3e3')
    +line('M-27 5L-36 19 M16 -2L21 4L26 6L33 17 M-3 1L-13 15L-16 24','#305776',1.7)
    +hatch(16,16,5,6,10,'#22475f',1.3,.65);
}
function pines() {
  const r=seed(46546);
  let trees='';
  for(let i=-1;i<75;i++){
    const x=i*6.8,y=258+Math.sin(i*.15)*7-r()*14;
    trees+=at(x,y,fill('M-7 4L-4 -1L-6 -1L-2 -8L-4 -7L0 -16L4 -7L2 -8L6 -1L4 -2L7 4Z','#275770'),.63+r()*.81);
  }
  return trees;
}
export function dawn() {
  return gradient('day',[[0,'#56c8ed'],[37,'#94dfee'],[70,'#ffecbf'],[100,'#ffc497']])
    +rect(-2,-2,484,324,0,'url(#day)')
    +gradient('rays',[[0,'#ffe990',.87],[100,'#fff2a9',0]],'','radial')
    +dot(406,64,92,'url(#rays)')
    +repeat(16,i=>line(`M${i*32-32} ${32+(i*67)%136}l${14+(i%5)*19} -2`,chalk,i%3+1,.34))
    +fill('M-1 207L44 198L71 200L126 167L135 170L163 149L218 185L272 165L294 176L316 152L367 181L412 171L444 179L486 138L486 326H-2Z','#99c5cb')
    +fill('M-3 205L33 183L78 204L98 201L124 180L198 208L235 197L262 201L310 170L349 194L369 190L433 225L488 208V325H-3Z','#69a6b6');
}
export function flightSky() {
  return dawn()+at(405,64,sun(),.91,12)
    +at(54,54,cloud(),.92)
    +at(204,29,cloud(),.59)
    +at(452,124,cloud(true),.81)
    +at(310,98,cloud(),.65)
    +at(97,134,cloud(true),.59)
    +at(55,157,cloud(),1.04)
    +at(377,178,ridge(),.81)
    +at(427,177,ridge(),1.16)
    +at(76,206,ridge(),1.05)
    +at(82,87,balloon(),.79,6)
    +fill('M-3 205Q33 197 67 228Q129 201 210 222Q293 209 331 218L423 192L482 216V330H-3Z','#478ba2')
    +fill('M-5 215Q60 215 125 242Q192 225 254 242Q306 222 345 226L432 206L486 239V330H-5Z','#306982')
    +at(330,218,cloud(),1.07)
    +at(177,220,cloud(),.96)
    +at(454,233,cloud(true),.56)
    +pines()
    +line('M353 59q6 -2 10 4q5 -9 11 -8 M363 115q5 -1 9 3q4 -6 9 -5',ink,1.8);
}
