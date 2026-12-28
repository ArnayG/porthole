// Articulated pose study from the supplied front view. Angles are evaluated
// at the joints before rasterization, keeping the moving plates rigid.
import {ink,cream,chalk,mint,p,line,fill,e,dot,star,group,at,repeat,hatch,gradient} from './ink.mjs';

const edge='#241c2a', umber='#673b33', rust='#ad643c', amber='#d38b4c', sand='#ffd894';

export function habitat() {
  const hull='M-5 -98 L34 -92 L67 -72 L89 -42 L99 -5 L94 31 L76 64 L44 88 L9 99 L-27 96 L-61 78 L-86 48 L-98 14 L-96 -23 L-79 -56 L-49 -84Z';
  return gradient('dome',[[0,'#16385b',.5],[66,'#214b68',.65],[87,'#3997aa',.7],[97,'#83f2e2',.87],[100,'#d4eee5',.9]],'cx="55%" cy="47%" r="55%"','radial')
    +gradient('halo',[[60,'#8dedff',0],[81,'#56e3ff',.42],[100,'#214f80',0]],'','radial')
    +dot(0,0,114,'url(#halo)')+p(hull,'url(#dome)',ink,6.5)+p(hull,'none','#abece6',2.5)
    +fill('M-95 -22 L-76 -54 L-46 -81 L-6 -95 L-29 -64 L-78 -39 L-88 15Z','#b1eaff',.21)
    +fill('M-95 13 L-77 31 L-60 76 L-83 47Z M73 61 L91 32 L78 26 L46 82Z','#c4fbff',.29)
    +line('M-95 -22 L-73 -24 L-49 -82 L-13 -70 L34 -90 L64 -49 L89 -41 L78 5 L93 30 M-94 13 L-77 31 L-28 94 L-8 80 L42 86 L63 59 L75 62 M-86 47L-77 31 L-72 -23 M11 96 L-8 80 M65 -70 L64 -49 M-5 -96 L-13 -70','#afe8ec',1.2,.63)
    +line('M-69 -22 L-29 -42 L-13 -70 L22 -56 L63 -49 L54 -12 L78 5 L62 58 L32 53 L-8 80 L-23 54 L-76 31','#bffbfa',.9,.29)
    +e(2,64,43,6,'#0c1937','none',0,.3)
    +dot(-38,-50,2,'#99f5ff')+dot(-52,-31,1.5,cream)+dot(28,59,1.2,cream)+dot(73,-18,1.7,mint);
}
export function shine() {
  return fill('M-91 -18L-76 -51L-50 -76L-61 -47L-82 -18ZM-45 -78L-9 -93L-16 -77L-49 -64Z',chalk,.26)
    +line('M-87 -33L-77 -52L-52 -74 M-45 -78L-31 -84 M-83 46L-75 55 M85 42L73 63L45 83',chalk,3.25,.95)
    +line('M-84 -24L-80 -34 M-91 -8L-92 6 M16 -89L30 -87L52 -73 M84 -39 L93 -8 M-52 76L-25 90L-8 92','#cefcff',2,.84)
    +line('M-64 -54L-75 -29 M-78 -21L-80 -15',chalk,5.1,.8)
    +line('M80 27L66 51L55 60 M50 65L45 68',chalk,3.3,.58)
    +star(-65,-66,11)+star(82,43,7)+dot(-74,28,2.1,chalk)+dot(-68,34,1.4,chalk)
    +dot(75,-48,1.8,cream);
}

function plate(x,y,x2,y2,w,back=false,spot=false) {
  const len=Math.hypot(x2-x,y2-y);
  const angle=Math.atan2(y2-y,x2-x)*180/Math.PI;
  const hi=back?'#b0774f':sand, mid=back?'#804838':amber, lo=back?'#482d30':umber;
  const d=`M-3 -2 L2 -${w*.78} L${len*.46} -${w} L${len*.76} -${w*.81} L${len+2} -${w*.45} L${len+3} ${w*.2} L${len-2} ${w*.64} L${len*.23} ${w} L-3 ${w*.52}Z`;
  return at(x,y,p(d,back?'#985b3d':rust,edge,2.65)
    +fill(`M-2 -1L2 -${w*.7}L${len*.5} -${w*.85}L${len-2} -${w*.51} L${len*.57} ${w*.11}L6 -1Z`,mid)
    +fill(`M0 ${w*.27}L${len*.45} 2L${len} 0L${len-3} ${w*.58}L${len*.29} ${w*.85}Z`,lo)
    +line(`M2 -${w*.5}L${len*.43} -${w*.77} L${len*.57} -${w*.63}`,hi,1.6)
    +line(`M${len*.54} -${w*.7}l-2 4 4 2 -1 3 M5 1l4 2`,lo,1.1)
    +(spot?fill(`M2 2L5 -${w*.54}L12 -${w*.72}L10 0L6 3Z`,'#69b49d')+line('M5 -2l3 -2','#c5f6cb',1.9):''),1,angle);
}

function hand(x,y,angle,s,back=false,open=1) {
  let fingers='';
  for(const k of [-1,1,0]) {
    const a=k*open, height=k?12:17;
    fingers+=plate(k*4,1,10*a,height,4,back)
      +plate(10*a,height,8*a,height+6,2.5,back);
  }
  return at(x,y,fingers+p('M-9 0L-5 -7L3 -8L10 -1L8 5L0 8L-8 6Z',back?umber:amber,edge,2.5)
    +fill('M-7 3L3 -1L8 1L6 5L0 7Z',back?'#4c2e30':rust)
    +line('M-6 0L-3 -4L1 -5',back?amber:sand,1.6),s,angle);
}

function shell(){
  return p('M-35 -17L-31 -34L-19 -40L5 -43L23 -40L34 -34L38 -20L33 -2L28 13L15 32L6 37L-13 34L-19 29L-29 6Z',rust,edge,3.5)
    +fill('M-30 -33L-16 -39L5 -41L25 -38L29 -34L10 -31L-6 -25L-24 -21Z',sand)
    +p('M-28 -26L-11 -31L8 -35L23 -35L13 -22L-8 -18L-24 -13Z','#9f5333',umber,1.4)
    +fill('M-27 -10L-21 -19L3 -27L19 -27L25 -18L15 -5L2 0L-17 -1Z',amber)
    +fill('M-28 -7L-18 -2L-5 -1L2 14L-12 19L-20 12Z','#bf763f')
    +fill('M22 -35L31 -33L36 -18L30 -4L25 13L11 33L-4 35L7 18L9 -3L20 -14Z',umber)
    +fill('M-32 -11L-23 -2L-17 16L-6 23L5 20L14 14L11 28L4 34L-13 31L-21 22Z','#693933')
    +fill('M-30 -6L-22 -1L-12 22L-17 21Z','#995333')
    +fill('M-5 3L13 -4L17 4L9 16L0 13Z','#d39654')
    +line('M-28 -2L-16 -6L-10 -3L3 -4L11 -10L15 -8L25 -16 M2 -4L-1 3L6 8L5 15L11 18L10 27 M-18 11L-8 10L-3 16L5 15 M-13 -29L-10 -23L-14 -16L-10 -12L-11 -6 M-12 27L-1 28L8 24',umber,1.55)
    +line('M-24 -33L-10 -38L6 -39 M-17 -20L-7 -24 M-16 -4L-11 -2L-3 -2M0 2L9 -1 M-10 12L-6 16',sand,2)
    +line('M-26 -31L-15 -35M22 -37L27 -35',chalk,1.9)
    +hatch(12,16,5,6,-11,edge,1,.56,2.3)
    +hatch(-16,23,4,3,-6,edge,.9,.53,2.6)
    +dot(-3,-15,1.7,umber)+dot(4,-17,1,umber)+dot(-16,4,1.5,umber)+dot(-11,6,.85,umber);
}

export function rocky(t,wave=0) {
  const a=Math.sin(t), b=Math.cos(t);
  // The fifth, far limb is foreshortened at this angle.
  const far=plate(-7,13,-26,30,9,true)+plate(-26,30,-21+a*3,51,7,true)
    +hand(-21+a*3,52,5, .63,true)
    +plate(-24,-19,-56,-11+b*4,9,true)+plate(-56,-11+b*4,-73,a*4+9,7.5,true)
    +hand(-73,9+a*4,10+b*10,.71,true)
    +plate(21,-12,46,-14+a*4,9,true)+plate(46,-14+a*4,68,8-b*5,7,true)
    +hand(68,8-b*5,-13-a*9,.69,true);
  const rightX=45+3*b+13*wave,rightY=40-b*3-71*wave;
  const elbowX=59+4*a+3*wave,elbowY=0-b*4-4*wave;
  const front=plate(-25,-23,-54,6+a*4,12,false,true)
    +plate(-54,6+a*4,-44-4*a,40+3*b,10.5)
    +hand(-44-4*a,40+3*b,-15-a*7,.94)
    +plate(29,-25,elbowX,elbowY,12,false,true)
    +plate(elbowX,elbowY,rightX,rightY,10)
    +hand(rightX,rightY,21+wave*(152+a*22),.95,false,1+wave*.43);
  return at(0,2,far+shell()+front,1,-6+2*b);
}
