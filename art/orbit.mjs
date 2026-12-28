import {ink,cream,chalk,honey,mint,p,line,fill,e,dot,rect,star,clip,group,at,seed,repeat,hatch,gradient} from './ink.mjs';

export function cosmos(busy=true) {
  const rnd=seed(9236);
  const fog=gradient('sky',[[0,'#141833'],[42,'#202451'],[76,'#263d6a'],[100,'#315882']])
    + rect(-2,-2,484,324,0,'url(#sky)')
    +gradient('wash',[[0,'#ab91ee',.38],[100,'#775fc8',0]],'','radial')
    +gradient('surf',[[0,'#70e4f1',.36],[100,'#2e98db',0]],'','radial')
    +at(166,171,e(0,0,320,65,'url(#wash)'),1,-26)
    +at(367,107,e(0,0,215,60,'url(#surf)'),1,-28)
    +at(21,242,e(0,0,190,49,'url(#surf)'),1,-18)
    +repeat(90,()=>{
      const x=rnd()*580-50,y=245-x*.45+(rnd()+rnd()-1)*90;
      return line(`M${x} ${y}q40 -22 92 -41`,rnd()>.5?'#eca6ff':'#80c5ff',1+rnd()*13,.035*rnd());
    });
  const stars=repeat(busy?710:350,i=>{
    const x=rnd()*480,y=i%2?rnd()*320:238-x*.45+(rnd()+rnd()-1)*100;
    const r=i%19===0?1.35:.25+rnd()*.67;
    return dot(x,y,r,['#fff6cf','#ffcfac','#affcfd','#d8d5ff'][i%4],'none',0,.32+rnd()*.64);
  });
  const sparks=[[45,143,8],[136,193,6],[27,71,6],[129,38,4],[336,44,7],[400,119,7],[455,105,5],[145,111,5],[355,178,5],[310,212,8],[210,28,6],[317,92,5],[109,236,5],[64,183,5],[174,219,7],[278,42,5],[60,33,4],[435,40,6],[153,148,7]];
  return fog+stars+sparks.map(([x,y,r],i)=>star(x,y,r,[chalk,honey,mint][i%3])).join('');
}

export function saturn() {
  const band=`M-65 .5 C-65 -18 65 -19 65 1 C62 22 -63 20 -65 .5Z`;
  return group('rotate(-20)',
    p(band,'none',ink,14)+p(band,'none','#d18a79',10)+p(band,'none',cream,6)
    +dot(0,0,37.5,'#ffba60',ink,3.1)
    +clip('bands',dot(0,0,37.1,ink),
      fill('M-42 -18 Q-8 -13 39 -18L38 -1 Q0 3 -41 -5Z','#fa7959')
      +fill('M-41 -24Q0 -17 40 -24 L43 -17Q-8 -12 -43 -19Z','#fff0a4')
      +fill('M-38 9Q-4 16 42 10L37 28Q4 36 -37 24Z','#f67565')
      +line('M-42 -11Q-23 -6 4 -9M11 -9L30 -11M-41 6Q-21 10 43 5M-38 23Q-26 26 -6 26',cream,2.4,.83)
      +line('M-32 -28Q-17 -24 12 -28M-40 16Q-12 22 13 18',ink,1.1,.52)
      +fill('M3 -40C36 -24 14 36 -29 28L-12 44L48 40L44 -42Z','#ac4162',.55)
      +hatch(12,26,8,10,-12,'#652f4d',1,.65)
      +line('M-29 -14Q-19 -30 -3 -31M-31 -8L-32 -5',chalk,3.7))
    +line('M-65 0C-63 20 62 22 65 1',ink,15)
    +line('M-65 0C-63 20 62 22 65 1','#e59181',10)
    +line('M-65 0C-63 18 62 20 65 1','#ffe6a4',6)
    +line('M-63 -1Q-62 6 -40 9M-37 10L-32 10M-23 11Q14 14 42 9',chalk,2.3)
    +line('M-65 4C-59 20 52 25 65 5','#885261',.95)+dot(-48,4,1.7,cream)
  );
}

export function moon() {
  return dot(0,0,24,'#e5deff',ink,2.8)
    +fill('M3 -23Q20 -15 10 3Q4 14 -16 16 Q3 32 19 12Q30 -12 3 -23','#9a99ce')
    +[[3,-12,5,4],[-10,-3,6,5],[7,8,4,3],[-12,-13,2,1.7],[-7,11,2,2],[16,1,2,3]].map(([x,y,a,b])=>
      e(x,y,a,b,'#a8a6dc')+line(`M${x-a} ${y} q${a*.68} ${-b*1.55} ${a*1.8} ${-b*.5}`,'#5f618e',1.25)).join('')
    +line('M-21 -2 Q-19 -16 -5 -20M-20 3L-20 5',chalk,2.7)
    +hatch(4,20,4,5,-8,ink,.9,.55);
}

export function earth() {
  return dot(0,0,67,'#67e3f7',ink,3.1)+dot(0,0,63,'#2385c0')
    +clip('eq',dot(0,0,62,ink),
      fill('M-64 36Q-43 -28 7 -60L-34 -75L-79 -30Z','#51c3de')
      +p('M-16 -71L-27 -53L-17 -50L-19 -42L-32 -33L-31 -27L-20 -24L-12 -29L-4 -29L-7 -24L-23 -21L-33 -6L-27 3L-11 7L-4 30L7 23L11 8L21 -4L14 -7L7 -22L22 -18L30 -4L34 -19L49 -14L52 -6L67 -2L68 -50L52 -63L24 -59L13 -49L18 -42L6 -39L-3 -46L7 -56L-1 -60L-4 -70Z','#8ce2a0','#236376',1.65)
      +p('M-67 -63L-39 -57L-38 -44L-48 -40L-54 -18L-49 -12L-38 -8L-39 0L-49 12L-54 32L-64 16L-76 1Z','#6ad69e','#236376',1.4)
      +fill('M-25 -14L-16 -19L-4 -18L3 -12L-6 -9L-14 -11L-25 -6Z','#f0db8d')
      +line('M-59 -12 Q-57 -39 -13 -50M-7 -51L0 -54M-37 5Q-27 -10 6 -19 M14 -21Q30 -29 55 -28M8 20Q16 11 35 7',chalk,4.5,.83)
      +line('M-52 -4 Q-32 -38 -11 -37M-60 8Q-53 -9 -40 -10M5 -42Q22 -48 35 -46M17 -15Q44 -24 59 -20',chalk,1.8,.93)
      +fill('M16 -67C39 -31 0 46 -72 20L-29 83L75 75L74 -56Z','#242565',.43)
      +hatch(23,0,11,8,-14,ink,1,.39))
    +line('M-65 -1Q-58 -52 -14 -63M-8 -64L-1 -65M6 -65Q15 -65 26 -60',chalk,2.9);
}

export function orbitSky() {
  return cosmos()+at(86,89,saturn(),1,-4)+at(392,72,moon(),.98,14)+at(421,231,earth(),1.19,13)
    +at(74,195,stars5Glow(),1.04,9)
    +line('M42 211L53 198L74 195L93 178L111 184',chalk,.95,.52)
    +dot(42,211,1.8,cream)+dot(53,198,1.45,chalk)+dot(93,178,2,cream)+dot(111,184,1.6,cream);
}

export function stars5Glow() {
  return gradient('light',[[0,'#ffed97',.64],[98,'#ffbd53',0]],'','radial')
    +dot(0,0,28,'url(#light)')+star(0,0,20,honey)+at(0,0,star(0,0,11,'#ffe099'),1,43)
    +star(0,0,14,chalk)+dot(0,0,2.7,chalk);
}
