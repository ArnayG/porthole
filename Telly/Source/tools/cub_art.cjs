// Willow. Each inked part has a local origin. The firmware supplies the
// pose, blink, joint angles, contact points and animation timing.
module.exports=(sprite)=>{
 const ink='#24223a', charcoal='#30283b', fur='#fff8e5',snow='#fffff4',light='#fbe9cc';
 const shade='#c0cee4', shade2='#e2e5ed',pink='#fbd3bf',honey='#ffcf69',cream=snow,ivory=fur;
 const pine='#90273e',lake='#db3b43',aqua='#ff6044',mint='#ffae73';
 const group=(attr,s)=>`<g ${attr}>${s}</g>`;
 const reflect=(str)=>str+group('transform="scale(-1,1)"',str);
 const put=(x,y,c,rot=0,z=1)=>group(`transform="translate(${x} ${y}) rotate(${rot}) scale(${z})"`,c);
 const h=(d,fill,stroke='none',weight=0)=>`<path d="${d}" fill="${fill}" stroke="${stroke}" stroke-width="${weight}"/>`;
 const p=(d,fill,width=3.4,s=ink)=>h(d,fill,s,width);
 const line=(d,c=ink,w=2.5)=>h(d,'none',c,w);
 const e=(x,y,rx,ry,c,stroke="none",s=0)=>`<ellipse cx="${x}" cy="${y}" rx="${rx}" ry="${ry}" fill="${c}" stroke="${stroke}" stroke-width="${s}"/>`;
 const circle=(x,y,r,c)=>e(x,y,r,r,c);
 const mark=(x,y,k,c)=>put(x,y,h("M0 -10Q1 -2 8 0Q1 1 0 10Q-1 2 -8 0Q-1 -2 0 -10",c),0,k);
 function svg(w,ht,inner){
   return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="${-w/2} ${-ht/2} ${w} ${ht}"><g stroke-linecap="round" stroke-linejoin="round">${inner}</g></svg>`;
 }
 const add=(name,w,ht,s)=>sprite(name,svg(w,ht,s),w);
 const body=p("M-58 46Q-73 37 -65 -6Q-56 -38 -31 -45Q-3 -55 35 -44Q65 -32 67 13Q74 50 43 51Q0 55 -50 50Z",shade)+
 h("M-53 40Q-49 -12 -35 -34L29 -41Q54 -7 55 34Q30 53 -27 45Z",fur)+
 h("M-54 26Q-47 -15 -32 -31L30 -35Q42 -24 40 -11Q10 10 -19 21L-14 13Q-39 18 -54 26Z",shade2)+
 line("M8 23L13 18L16 20L23 15","#d4ced2",2);
 add("torso",146,112,body);
 const scarf=p("M-61 -13 Q-56 -25 -35 -22L38 -24Q56 -23 65 -11 Q72 2 60 11 L55 19 Q29 29 -2 28 Q-34 28 -56 17Q-67 8 -61 -13Z",pine,3.5)+
 h("M-58 -11 Q-47 -23 -31 -20L44 -17 Q67 -18 65 -3Q55 15 14 18Q-43 22 -59 5Z",lake)+
 h("M-60 -7 Q-53 3 -24 8Q11 13 39 6 Q60 2 65 -7 Q59 14 29 18 Q-23 26 -56 10Z",aqua)+
 line("M-46 -4Q-20 10 7 9 M13 9L20 8",mint,2.2)+
 line("M-38 8L-41 19M-29 10L-31 21M42 6L44 19M51 2L54 14",honey,3.4)+
 p("M-1 18L6 13L12 18L13 25L7 30L0 28L-3 22Z","#ffa438",2.4)+circle(4,19,3,'#ffeb9a')+circle(6,25,2,ink);
 add('collar',142,68,scarf);
 const scarfEnd=p("M13 -33Q31 -23 20 -4Q15 9 7 24L7 33L-5 27L-13 32L-17 24L-26 27L-21 8Q-3 -8 -10 -23Z",pine)+
 h("M11 -30Q24 -26 14 -7L-1 24L-11 27L-13 20L-21 23L-18 7Q-3 -5 -7 -22Z",lake)+
 line("M-16 6Q-6 11 10 11M-20 12Q-5 18 7 18",honey,4)+line("M-5 -3L-9 2 M0 -15L-2 -9",aqua,3);
 add('tassel',62,72,scarfEnd);
 // Separate ears allow delayed motion during a sneeze or a head turn.
 const ear=p("M-25 6C-32 -9 -21 -26 -5 -26Q17 -28 24 -9Q32 10 18 22Q2 30 -16 20Q-22 17 -25 6Z",fur,3.8)+
 h("M-25 0Q-18 20 5 15Q23 12 23 -6Q33 25 0 23Q-19 23 -25 0",shade)+
 h("M-15 2C-19 -18 8 -21 15 -2Q19 15 -3 16Q-15 13 -15 2Z","#c78073")+
 h("M-15 3Q-13 -12 2 -9Q14 -5 12 10L4 14Q-9 16 -15 3Z","#ffb9a1")+
 line("M-20 -11Q-15 -21 -5 -21",snow,3.8);
 add('ear',62,62,ear);
 const clip=p("M0 -12Q2 -13 6 -5L14 -3Q17 -1 10 5L11 13Q9 15 1 11L-7 15Q-10 15 -9 5L-15 0Q-16 -3 -6 -5Z","#ffb42c",2.8)+
 h("M0 -10L4 -3L11 -1L6 3L8 9L0 7L-6 10L-5 3L-12 -1L-4 -3Z","#ffde59")+mark(-3,0,.54,cream);
 add('pin',36,36,clip);
 // A wide, low polar bear face, with ears that just peek above the crown.
 const headShape="M-92 12Q-93 -4 -83 -17 Q-78 -43 -48 -56 Q-29 -65 -10 -63 L-14 -69 Q-7 -70 -1 -65 Q6 -74 15 -70L13 -65 Q24 -68 26 -64L22 -61Q72 -55 84 -15 Q94 1 92 18 Q92 39 66 54Q40 68 -7 67Q-45 68 -70 52Q-95 38 -92 12Z";
 const headBase=p(headShape,fur,4)+
 h("M-84 -7Q-80 -29 -61 -43 Q-45 -55 -23 -59Q-52 -52 -61 -34Q-75 -24 -78 -11 L-80 -13Z",snow)+
 h("M-89 10Q-79 48 -31 50 Q-22 53 0 53 Q80 56 90 7Q95 54 29 63Q-35 72 -66 51Q-93 36 -89 10Z",shade)+
 h("M-82 25Q-62 48 -28 47 L-18 52Q27 55 56 44Q68 39 80 29Q69 58 4 60Q-57 60 -82 25Z",shade2)+
 h("M-54 -37 Q-34 -60 -10 -58L-3 -62L-6 -56L13 -60L8 -55Q37 -52 46 -41Q15 -50 -7 -43Q-29 -40 -54 -37",snow)+
 line("M-10 -55Q-2 -53 0 -47L5 -52Q12 -53 14 -56","#f1dec5",2.5)+
 reflect(e(-60,21,16,9,"#ffb59b")+
  h("M-72 20Q-68 16 -60 16L-54 18L-62 20Z","#ffd1b3")+
  line("M-68 23L-66 19M-62 23L-60 19M-56 23L-54 19","#e57d71",1.65)+
  line("M-85 7L-83 2M-79 4L-78 -2","#e0d2c7",2));
 add("head",194,152,headBase);
 const snout=h("M-38 4 Q-40 -11 -21 -21Q0 -33 21 -22Q41 -12 38 4Q38 26 1 27Q-36 28 -38 4Z","#e8c8ad")+
 h("M-37 0Q-33 -25 0 -25Q35 -25 37 0Q36 20 2 23Q-34 23 -37 0Z","#ffe8bc")+
 h("M-32 -3Q-25 -20 0 -22Q22 -22 31 -6 Q6 -18 -3 -6Q-12 -3 -29 0Z","#fff4d4")+
 reflect(circle(-25,0,1.35,"#c5866d")+circle(-20,4,1.25,"#c5866d")+circle(-26,6,1.15,"#c5866d"));
 add("muzzle",82,60,snout);
 const brow=line("M-8 1Q-2 -4 8 -3","#82594e",3.5);
 add("brow",24,14,brow);
 const eye=e(0,0,11,13.8,"#221d32",ink,1.8)+
 h("M-9 6Q0 12 9 4Q9 13 0 13Q-7 13 -9 6Z","#75433e")+circle(-3.3,-5,3.7,snow)+circle(4.3,.4,1.6,"#ffeac1")+e(1,9,3,1.1,'#e8a275');
 const dozy=h("M-10 -2 Q-9 10 0 10 Q10 10 10 -4Z",ink)+
   line("M-13 -3Q-6 -7 11 -4",ink,4.4)+e(-4,0,2.7,2.3,snow)+line("M-5 12Q-1 15 4 13","#e2bb9f",2);
 add('dozy',34,36,dozy);
 add('eye',34,36,eye);
 add('gleam',34,36,e(0,0,14.5,16,"#311c34")+mark(-2,-2,1.25,"#ffe481")+circle(8,-10,2.5,cream)+circle(6,10,2.2,honey));
 add('happy',36,26,line("M-12 3 Q-2 -12 11 2",ink,5)+line("M-10 1L-15 -1",ink,2.5));
 add('closed',36,24,line("M-12 -3Q0 8 11 -3",ink,4.3)+line("M-11 -2L-15 -1",ink,2.4));
 add('squint',36,24,line("M-11 -7L8 0L-11 6",ink,4.6));
 const nose=p("M-16 -4Q-16 -11 -1 -11Q15 -11 16 -5Q18 2 8 7Q3 10 0 10Q-5 10 -11 6Q-16 3 -16 -4Z",ink,2.8)+
 h("M-6 4Q1 6 11 0L12 2L4 7Q-2 8 -6 4Z","#48314a")+e(-6,-6,5.1,2.1,'#826877')+circle(2,-6,1.5,'#b89a95');
 add("nose",40,28,nose);
 const yawn=p("M-12 -4Q-12 -14 0 -14Q11 -14 12 -5Q15 12 0 14Q-14 13 -12 -4Z","#652640",3.2)+
 h("M-9 4Q-1 0 9 5Q8 12 0 12Q-5 12 -9 4Z","#f68078");
 add("yawn",34,36,yawn);
 const smile=line("M-13 -2Q-9 7 0 -1Q7 7 13 -2M0 -1V-6",ink,2.7);
 add('smile',38,22,smile);
 add('laugh',38,30,p("M-13 -5Q-6 -5 0 -8 Q7 -5 13 -5 Q9 11 0 11 Q-10 11 -13 -5Z","#682337",2.8)+h("M-8 3Q-1 -1 7 3Q1 14 -8 3Z","#f57265")+h("M-9 -4L-7 -2L-5 -4Z",cream)+line("M0 -8V-11",ink,2.8));
 add('oh',28,28,e(0,1,6,8,'#682337',ink,2.4)+e(0,6,3.6,2,'#f57265'));
 add('blep',40,32,p("M-6 -5Q-9 9 0 10Q8 11 6 -5Z","#fb7c70",2.4)+line("M0 -2V4","#cd4f57",1.4)+put(0,-5,smile));
 add('milk',58,22,h("M-25 3Q-29 -3 -20 -5Q-9 -12 0 -4Q9 -12 18 -5Q23 -7 26 -2Q30 3 19 5Q9 10 0 5Q-13 10 -18 6Q-22 8 -25 3",cream,"#f3b477",1.4));
 const pad=p("M-26 4Q-27 -16 -7 -19C11 -23 25 -13 26 0Q27 19 10 19L-12 19Q-26 18 -26 4Z",fur,3.6)+
 h("M-24 2Q-19 12 2 11Q21 14 24 1Q24 18 12 17L-12 17Q-24 16 -24 2Z",shade)+
 line("M-9 16Q-12 12 -9 6 M5 17Q2 12 5 7",ink,2.4)+
 line("M-14 -11Q-8 -15 0 -14",snow,4);
 add('paw',60,46,pad);
 const wave=p("M-24 10 Q-33 3 -27 -9Q-24 -22 -15 -20 Q-12 -29 -2 -25 Q8 -31 14 -21Q24 -24 27 -10Q32 1 24 15 Q18 29 0 28Q-20 28 -24 10Z",fur,3.4)+
 h("M-25 6Q-20 22 0 22Q21 21 26 5Q22 28 0 26Q-21 26 -25 6Z",shade)+
 h("M-13 6Q-6 -5 4 -2Q20 5 12 14Q9 17 1 15Q-18 20 -13 6Z",charcoal)+
 e(-17,-5,4,5.3,charcoal)+e(-7.5,-13,5,5.8,charcoal)+e(5,-14.5,5,5.8,charcoal)+e(16,-7,4.4,5.1,charcoal)+
 line("M-8 6Q-4 2 0 3","#916e76",2.4);
 add('beans',66,64,wave);
 add('arm',54,94,p("M-20 -32Q-18 -45 0 -45Q14 -45 18 -30Q24 9 19 37Q10 47 -6 44Q-19 42 -20 27Q-24 -17 -20 -32Z",shade,3.2)+h("M-17 -29Q-12 -45 4 -42Q18 -41 16 -17L14 30Q9 45 -7 41Q-17 39 -17 -29Z",fur));
 // The cup is intentionally too big. She needs both paws to lift it.
 const cup=p("M17 -9Q40 -20 40 0Q40 14 18 14L18 6Q34 6 32 -2Q33 -8 18 -1Z",ivory,3.2)+
 p("M-29 -15Q-26 -25 0 -24Q27 -25 29 -14L25 12 Q24 24 2 24Q-22 25 -26 13Z","#b63531",3.5)+
 h("M-27 -10H15L14 14Q13 21 -5 21Q-25 18 -23 10Z","#ed5941")+
 e(0,-15,28.5,8,ivory,ink,2.2)+e(0,-13,24,5,"#75342c")+e(-7,-13,14,2.4,"#b9643a")+
 line("M-20 -1L-19 8","#ffb171",3)+mark(-1,5,1.17,ivory)+
 p("M-14 -17L-12 -23L-4 -22L-4 -16Q-11 -14 -14 -17Z",cream,1.3,"#bd653a")+
 p("M5 -17 L5 -21L15 -22L15 -16Q10 -15 5 -17Z",cream,1.3,"#bd653a");
 add("cup",86,54,put(-5,0,cup));
 add("puff",28,42,line("M1 17C10 5 -12 3 1 -13","#fff0cc",3));
 add("love",32,30,p("M0 12C-5 9 -18 -1 -12 -9Q-7 -15 0 -8Q6 -16 12 -9C18 -1 5 10 0 12Z","#ff6061",2.1,"#9b2a44")+line("M-9 -5L-7 -7","#ffe0bf",2.8));
 add("spark",30,34,mark(0,0,1.55,"#ffcd58")+mark(0,0,1,cream));
 add("mote",40,40,p("M-8 5Q-17 4 -16 -4Q-14 -12 -8 -10Q-5 -18 4 -16Q13 -14 12 -8Q20 -4 15 3Q18 11 8 11Q1 18 -6 12Q-13 13 -15 7Z","#d1e8fc",1.7,"#6296b9")+h("M-13 -1Q-13 -11 -6 -8 Q0 -18 7 -12Q12 -10 10 -5Q18 -5 13 4Q8 -1 3 6Q-4 2 -8 6Z",cream));
 const flake=Array.from({length:6},(_,i)=>put(0,0,line("M0 0V-15 M-4 -11L0 -8L4 -11","#f8ffff",2.6),i*60)).join("");
 add("flake",38,38,flake+circle(0,0,2.8,"#7ee2ea"));
 add("smidge",50,32,h("M-23 6Q-23 -1 -17 -1Q-18 -8 -5 -6Q0 -13 10 -8Q14 -3 17 -4Q25 -2 23 6Q21 10 14 7Q11 13 4 8L-11 9Q-19 12 -23 6Z","#9bd4ee",ink,1.6)+h("M-22 4Q-20 -2 -15 0Q-16 -7 -4 -4Q7 -15 13 -3Q23 -5 22 4L14 3Q9 8 0 5Q-12 8 -22 4Z","#fffdef"));
 add("dash",36,42,line("M-10 10Q-6 2 -3 -8M0 12L12 3",ink,6)+line("M-10 10Q-6 2 -3 -8M0 12L12 3","#ffe78b",3));
 // A tiny visitor from the other end of the world.
 const chick= p("M-21 13Q-29 0 -22 -5Q-28 -29 -12 -34 Q11 -43 22 -23Q28 -17 22 -1 Q28 8 23 29 Q20 37 2 37 Q-17 38 -21 26Z","#8e98b2",3)+
   e(0,21,16,14,"#e9f0fc")+
   p("M-20 7Q-35 15 -31 26Q-23 27 -14 15Z","#303451",2.3)+
   p("M18 6Q30 7 34 -3Q38 12 22 17Z","#303451",2.3)+
   p("M-22 -14Q-20 -30 -7 -32L-12 -39L0 -35L6 -38L6 -33Q21 -31 25 -15Q28 -6 22 2Q2 16 -19 3Q-24 -1 -22 -14Z",ink,3)+
   h("M-19 -7Q-14 -26 3 -14Q22 -24 22 -5Q22 6 9 7Q-18 7 -19 -7",snow)+
   circle(-8,-7,3.2,ink)+circle(14,-8,3.1,ink)+e(-11,-1,4,2.5,"#ffa18b")+e(16,-1,3.6,2.1,"#ffa18b")+
   p("M-4 -4L4 -7L11 -3L4 1Z","#ffbb3c",1.7)+
   p("M-20 30Q-6 24 -4 36Q-18 40 -22 37ZM8 36Q11 25 23 31L25 37Q19 40 8 36Z","#ffb439",2);
 add("chick",80,88,chick);
 const beanie= p("M-80 17C-74 -72 -9 -71 24 -65Q72 -54 79 12Z",lake,3.5)+
    h("M-74 0Q-54 -58 -18 -60Q-49 -37 -47 2Z",aqua)+
    h("M20 -62Q71 -51 77 3L53 0Q51 -44 20 -62Z",pine)+
    line("M-19 -60Q-42 -41 -41 -15M-4 -62Q-17 -39 -15 -16 M18 -58Q34 -34 32 -11 M46 -45Q57 -29 56 -7",pine,3)+
    p("M-87 12Q-86 -5 -76 -8Q-6 -26 79 -6Q89 -4 88 13Q91 32 80 36Q1 22 -83 34Q-92 35 -87 12Z","#22688a",3.4)+
    line("M-84 6Q1 -9 86 8M-85 26Q0 12 86 27","#8bd2cd",4)+
    Array.from({length:11},(_,i)=>put(-70+14*i,9+.0015*(i*14-70)**2,mark(0,0,.68,honey))).join('')+
    e(0,-70,18,16,fur,ink,3.2)+e(-3,-76,10,6,snow);
 add('beanie',190,184,put(0,3,beanie));
 add('kite',76,52,p("M-35 -17L36 -11L-23 8L-12 -2Z",fur,2.8)+p("M-12 -2L36 -11L-1 21L-3 7L-24 3Z","#ffd562",2.5)+p("M-3 7L36 -11L-12 -2Z","#df8e48",1.8)+line("M-24 -12L-14 -9M-11 3L-7 3",lake,2));
 add('dream',52,54,e(0,0,23,23,"#9edff0","#4489ae",2)+e(1,0,19,18,"#c8f5f7")+line("M-15 -5Q-13 -15 -6 -15",snow,4)+circle(14,6,3,snow));
 add('zzz',32,32,line("M-9 -9H9L-8 9H10",ink,7)+line("M-9 -9H9L-8 9H10","#ffda66",3.8));
 const quilt=p("M-97 10Q-113 -7 -89 -18Q-51 -23 0 -17Q74 -31 95 -17Q116 -3 100 10Q53 18 -43 15Z","#244b73",3)+
   h("M-100 -3Q-81 -15 -27 -7Q-4 -4 29 -10Q87 -17 105 -4L99 -13Q82 -24 21 -18L-15 -16Q-92 -25 -100 -10Z","#35759a")+
   Array.from({length:7},(_,i)=>mark(-82+27*i,(i%2)*3-3,.72,i%2?"#72afc5":"#ffcd79")).join('')+
   line("M-95 8Q0 15 95 7","#528baa",2);
 add('quilt',224,52,quilt);
 // Reduced poses for hand-off sheets and the flight game.
 function face(open=1){
   return reflect(put(-66,-49,ear,-12))+headBase+reflect(put(-40,-18,brow,14))+
     put(-40,3,open?eye:dozy)+put(40,3,open?eye:dozy)+put(0,30,snout)+put(0,16,nose)+
     (open?put(0,33,smile):put(0,41,yawn,0,.67))+put(63,-41,clip,10,.86);
 }
 const portrait=put(0,58,body)+put(-37,82,scarfEnd,1,.85)+put(0,35,scarf)+put(-4,-24,face(0),-5)+put(-43,86,pad)+put(72,48,wave,15);
 const cover=put(0,58,body)+put(-37,82,scarfEnd,1,.85)+put(0,35,scarf)+put(-4,-24,face(1),-5)+put(-43,86,pad)+put(72,48,wave,15);
 require('node:fs').writeFileSync('art/willow.svg',svg(252,240,cover));
 sprite('small',svg(252,240,portrait),122);
 // Four poses of a paper glider that banks when Willow climbs or dives.
 for(let i=0;i<4;i++){
   const flag=["M-9 1Q-18 -10 -36 -1L-32 -10L-38 -14Q-22 -20 -8 -5Z","M-9 1Q-20 -8 -38 -9L-35 -13L-37 -17Q-24 -17 -8 -6Z","M-9 1Q-17 -7 -36 1L-34 -4L-39 -8Q-25 -13 -8 -5Z","M-9 1Q-25 -4 -34 6L-34 0L-38 -3Q-23 -13 -8 -6Z"][i];
   const kite=p("M-33 5L-4 17L37 3L-21 -3Z","#f0ae4b",2.3)+
     p("M-30 3L-5 23L36 3L-3 10Z","#c26539",2.3)+
     p("M-3 10L35 3L-16 24L-12 12L-29 3Z","#ffe9a7",2.2)+line("M-13 12L17 7","#b25d34",1.3)+
     h("M-10 13L16 9L-13 21Z","#fffbe9");
   const aviator=p(flag,lake,2)+put(-2,4,body,0,.23)+put(0,2,scarf,0,.26)+put(3,-7+[0,1,2,1][i],face(i!==2),-4+i*3,.215)+kite+
      put(-9,4,pad,3,.18)+put(10,4,pad,-3,.18);
   add("fly"+i,80,60,put(0,0,aviator,[-4,-1,2,0][i]));
 }
};
