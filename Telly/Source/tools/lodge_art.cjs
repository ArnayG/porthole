// North window. Original valley cutouts aligned with the live stars,
// cabin smoke and snow in window.inc. The cub and sill are separate.
module.exports=(sprite)=>{
 const p=(d,c)=>`<path d="${d}" fill="${c}"/>`;
 const l=(d,c,w)=>`<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linejoin="round" stroke-linecap="round"/>`;
 const box=(x,y,w,h,c)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}"/>`;
 const ring=(x,y,r,c)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${c}"/>`;
 const group=(x,y,k,s)=>`<g transform="translate(${x} ${y}) scale(${k})">${s}</g>`;
 const svg=(w,h,s)=>`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}">${s}</svg>`;
 const fade=(id,a)=>`<linearGradient id="${id}" x2="0" y2="1">${a.map(([t,c,n=1])=>`<stop offset="${t}" stop-color="${c}" stop-opacity="${n}"/>`).join("")}</linearGradient>`;
 const ridge="M0 145L26 120L45 141L53 136L80 159L122 106L146 128L164 112L181 135L193 132L229 162L254 142L265 151L279 143L304 166L346 153L365 157L393 139L401 141L441 104L475 134L481 124V228H0Z";
 for(const dusk of [0,1]){
   const sky=dusk?['#162446','#253766','#526a9e','#f69599','#ffda97']:['#154773','#17628d','#52b7d8','#ffdda3','#ffd491'];
   const [mount,indigo,valley,fir,spruce,slope,bough,drift,peak,cap,haze]=dusk?
    ['#596596','#424c81','#786d98','#24476a','#173558','#7189b7','#152b4b','#a0c4de','#f6c4c1','#cad7ea','#ab768a']:
    ['#73a8c2','#5792b5','#94bfd3','#297290','#204961','#b2dbe4','#143d58','#e8faff','#ffecca','#fff6df','#eacca3'];
   const aurora=fade("veil",[[0,'#28eccc',0],[.72,'#56ffc4',.2],[1,'#87f9d1',.68]])+
      fade("sunlit",[[0,'#ffb677',0],[1,'#ffde96',.9]]);
   const distant=[];
   for(let j=0;j<3;++j){
      const tone=[valley,fir,spruce][j];
      for(let i=0;i<56;++i){
         const x=(19*i+13*j)%491-5, h=(i*37+33*j)%18+6;
         distant.push(group(x,180+j*10+Math.round(8*Math.sin(x/70)),h/24,
            p("M0 0L-6 -1L-2 -7L-5 -6L-2 -12L-3 -11L0 -25L3 -11L2 -12L5 -5L2 -6L6 0Z",tone)));
      }
      distant.push(p(`M0 ${171+j*10}Q67 ${183+j*10} 136 ${179+j*10}Q280 ${163+j*10} 363 ${174+j*10}L480 ${175+j*10}V226H0Z`,tone));
   }
   const tree=(x,y,k)=>group(x,y,k,
    box(-2,-48,5,53,bough)+p("M0 -96L-12 -61L-7 -64L-19 -42L-12 -44L-27 -25L-16 -28L-33 -10L-16 -12L-20 -6Q-7 -5 -4 -9L-5 -3L7 -8L16 -4L14 -11L29 -8L19 -20L25 -18L12 -40L21 -34L7 -62L12 -60Z",bough)+
    p("M0 -97L-10 -69L-4 -72L-7 -65L1 -71L5 -69L9 -69Z M-8 -56L-17 -44Q-10 -45 -6 -48L-7 -44L0 -49L7 -45L5 -50L14 -47L7 -56L1 -53L-3 -56Z M-18 -33L-27 -23L-21 -24L-22 -22L-16 -25L-12 -22L-5 -29L0 -28L-6 -35L-13 -29Z M9 -39L21 -23L12 -25L12 -24L6 -29Z M-22 -19L-31 -10L-21 -12L-24 -10L-5 -15L-13 -19L-19 -16Z M11 -20L25 -12L18 -11L11 -14Z",drift)+
    p("M0 -98L-7 -79L-2 -80L1 -84L5 -80Z M-7 -55L-13 -49L-4 -51Z M-18 -32L-23 -27L-14 -30Z",cap));
   const house=group(430,199,.78,
     box(-26,-25,54,29,"#944c43")+box(-20,-11,12,15,"#552e43")+box(6,-16,16,18,"#4f2d42")+
     box(-17,-10,8,9,"#ffde7c")+box(8,-14,12,10,"#fff5ae")+
     box(13,-14,2,10,"#e18945")+box(8,-10,12,2,"#eb954e")+
     box(-20,-42,8,22,"#8d4c44")+box(-22,-44,11,5,cap)+
     p("M-37 -18L-2 -50L35 -20L29 -16L0 -30L-29 -13Z","#482e4a")+
     p("M-25 -20L-1 -43L26 -20Z","#b25443")+
     p("M-39 -20Q-15 -38 -6 -50Q-1 -54 7 -48L37 -20L34 -16Q30 -15 25 -21L11 -31L6 -32L-2 -42L-22 -24Q-26 -19 -28 -21L-36 -14Z",cap)+
     ring(0,-27,5,"#6c3843")+ring(0,-27,3.5,"#ffda64"));
   let bg=`<defs>${fade("sky",[[0,sky[0]],[.37,sky[1]],[.64,sky[2]],[.80,sky[3]],[1,sky[4]]])}${aurora}</defs>`+
      box(0,0,480,227,"url(#sky)");
   if(dusk){
      bg+=p("M-10 -15H355Q288 10 208 20Q110 25 199 48Q210 54 183 65Q47 68 -20 136Z","url(#veil)")+
          p("M-10 -30H204Q67 6 107 38Q167 52 86 68Q-5 83 -17 109Z","url(#veil)")+
          p("M333 0L486 -40L491 50Q444 10 333 0","url(#veil)");
      for(let i=1;i<=78;i++){
        const x=(173*i)%481, y=(17*i*i+19*i)%139;
        if(x>246&&x<458&&y>13&&y<102)continue;
        bg+=ring(x,y,i%7?0.62:1.25,i%5?'#fae0cb':'#a2e8ff');
      }
   }else{
     bg+=ring(47,106,36,"#e8ce8d")+ring(47,106,31,"#ffec99")+ring(47,106,26,"#fff5c9");
     bg+=p("M0 71Q10 65 23 68Q27 57 33 58Q45 43 57 60L99 71Z M357 106Q383 100 415 101Q439 81 453 88Q466 73 481 80L481 102Z","#8ccdd8");
   }
   bg+=p(ridge,mount)+
     p("M185 159L225 162L262 150L338 145L351 147L368 142L414 151L453 143L479 136L480 172L270 180Z",haze)+
     p("M177 156L230 110L242 119L253 114L278 144L292 138L315 166L342 146L381 163L405 151L441 104L480 142V205H170Z",mount)+
     p("M218 160L229 112L239 126L252 117L265 134L254 133L268 154L242 140L237 148Z M387 159L441 104L429 133L440 124L428 148L447 137L480 171Z",indigo)+
     p("M194 143L230 109L243 116L253 113L270 134L251 123L246 132L229 116L216 139L212 134Z M415 128L440 103L462 123L445 114L436 118L437 111L426 123Z M0 145L26 119L43 138L26 128L22 134L19 131Z",peak)+distant.join("")+
     p("M0 168Q84 178 126 194Q194 177 280 189Q377 204 480 148V225H0Z",slope)+
     p("M0 187Q103 177 205 195Q264 173 373 202Q416 181 480 178V223H0Z",drift)+
     tree(476,192,1.23)+tree(460,198,.78)+tree(238,193,.64)+tree(385,193,.55)+tree(22,202,1.01)+tree(-6,215,1.42)+house+
     p("M0 196Q111 178 209 196Q292 208 374 203Q428 184 480 200V227H0Z",drift)+
     p("M0 193Q79 199 111 210L79 209L115 217H0Z M374 203Q424 196 480 206L480 225H321Z",slope)+
     tree(478,224,.91)+tree(1,226,.86)+tree(31,219,.62)+tree(249,210,.45)+
     l("M267 207Q309 206 341 211M383 213L405 210M414 209L432 209M41 209L65 207",cap,2);
   sprite(dusk?"evening":"sunrise",svg(480,224,bg),480,true);
 }
 const sill=box(0,0,480,26,'#733b43')+box(0,0,480,18,'#c06648')+
    box(0,0,480,7,'#f5995f')+box(0,0,480,2,'#ffcc88')+
    l("M12 12L76 12 M166 14L245 14M253 14L269 14 M346 10L414 10 M437 14L479 14 M0 21H479","#a14a3d",1.7)+
    l("M8 10L41 10 M289 11L328 11 M419 12L451 12 M0 15H480","#e58a52",1.5);
 sprite("sill",svg(480,26,sill),480,true);
};
