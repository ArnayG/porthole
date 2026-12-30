// A tiny winter reading room, printed in layers like a picture book.
// The fire, steam, page curl and the brass breathing lamp move independently.
module.exports=(sprite)=>{
 const svg=(w,h,body)=>`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}"><g stroke-linecap="round" stroke-linejoin="round">${body}</g></svg>`;
 const ink='#34233a',wood='#723a37',glint='#fff0aa',gold='#ffbf5c',cream='#fff2cf';
 const path=(d,f,s='none',k=0)=>`<path d="${d}" fill="${f}" stroke="${s}" stroke-width="${k}"/>`;
 const line=(d,c,k)=>path(d,'none',c,k);
 const box=(x,y,w,h,f,r=0,s='none',k=0)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${f}" rx="${r}" stroke="${s}" stroke-width="${k}"/>`;
 const dot=(x,y,r,c,s='none',k=0)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${c}" stroke="${s}" stroke-width="${k}"/>`;
 const pos=(x,y,sz,art,turn=0)=>`<g transform="translate(${x} ${y}) rotate(${turn}) scale(${sz})">${art}</g>`;
 const pair=(body,w)=>body+`<g transform="translate(${w} 0) scale(-1 1)">${body}</g>`;
 const star=path('M0-10L3-4 10-3 5 1 6 8 0 5-6 8-5 1-10-3-3-4Z',gold,ink,1.8);
 const emit=(id,x,y,b)=>sprite(id,svg(x,y,b),x);
 let back=box(0,0,480,240,'#572a36');
 for(let i=0;i<14;i++){
   let x=-8+i*37;
   back+=box(x,0,35,224,['#884039','#763138','#984636','#813739'][i%4],3)+
     line(`M${x+4} 0v219 M${x+19} 73q5 48-1 65`,'#aa5541',1.6)+
     line(`M${x+31} 0v210`,'#683037',2);
 }
 // Night window with leaning firs and a thin crescent.
 back+=box(3,-17,229,202,'#4c2835',19,ink,3)+box(10,-8,213,180,'#ef9953',14)+
       box(17,-12,198,173,'#243456',11,wood,4)+
       box(19,56,194,103,'#3a5078')+box(19,90,194,70,'#5e6e94')+
       dot(178,47,19,'#fff3b2')+dot(170,41,18,'#243456');
 for(let i=0;i<38;i++){
    const x=22+(i*83)%187,y=(i*31)%118;
    back+=dot(x,y,i%4?.9:1.7,i%3?'#ffe2ae':'#bfe2fc');
 }
 for(let i=0;i<11;i++){
    const x=19+17*i,y=119-((i*21)%32);
    back+=pos(x,y,.76+(i*57%33)/100,path('M0 30L9 8 6 10 14-6 21 10 18 9 28 32 23 30 32 48H0Z','#1e384e')+
     path('M5 21L14-6 21 11 15 7 13 14 10 12 8 22Z','#c6dbf0'));
 }
 back+=path('M17 138Q77 122 129 138Q173 142 212 122V160H17Z','#d1d9ed')+
       line("M108 0V161M18 78H212","#5c3541",11)+line("M105 0V161M18 75H212","#ad5b43",3)+
       box(2,157,231,12,"#703342",5,ink,3)+line("M6 158H227","#f69659",3);
 // Broad masonry hearth. Its dark face keeps the live timer legible.
 back+=box(231,14,246,213,"#522435",18,ink,4);
 for(let r=0;r<7;r++)for(let j=0;j<6;j++){
   const x=234+j*42-(r%2?12:0), y=24+r*28;
   if(x+35>479)continue;
   back+=box(x,y,39,25,["#bd6045","#aa5042","#c47448","#9a4540"][(j+3*r)%4],4)+
      line(`M${x+5} ${y+3}h23`,"#dc8550",1.7);
 }
 back+=box(242,24,222,197,'#552c3b',34,ink,3)+box(249,31,208,178,"#332638",25)+
     path("M250 174Q354 117 456 174V216H250Z","#582b37")+
     path("M250 192Q360 148 456 192V220H250Z","#a04434")+
     box(219,0,267,27,"#7b3937",6,ink,3)+line("M223 7H480","#d47743",6)+line("M242 19H435","#a64c3c",4);
 // One cord of warm fairy lights. Alternate amber glints with soft red ones.
 back+=line("M10-2Q122 36 219 0Q325 34 480-3",ink,3);
 for(let i=0;i<11;i++){
    let x=25+i*43, y= (x<220?19-((x-112)**2)/665:16-((x-339)**2)/1060);
    back+=line(`M${x} ${y-3}v8`,ink,2.8)+dot(x,y+6,4.9,i%3?gold:'#ff8272',wood,1.6)+dot(x-1.2,y+5,1.8,glint);
 }
 back+=box(0,191,233,48,"#9a4b34",6,ink,3)+line("M0 194H226","#ffb855",4)+
     line("M14 204H132 M40 231H225 M12 221H160","#6b3937",2)+
     box(230,207,250,32,"#633038",3,ink,3)+box(223,204,262,11,"#b0583d",5,ink,2)+line("M225 205H480","#f69149",3);
 sprite("library",svg(480,240,back),480,true);
 emit("fire",64,78,path("M30 76Q-4 76 7 40L13 23Q17 38 23 35Q30 26 25 1Q43 13 43 44Q53 40 52 24C69 50 62 76 30 76Z","#ef5135")+
    path("M34 76Q7 75 15 43L23 55Q34 45 32 24Q41 35 43 55L51 48Q55 73 34 76Z","#ffa32f")+
    path("M30 76Q21 69 29 56L32 60L37 49Q44 70 38 74Z","#fff0a0"));
 emit("logs",167,34,pos(81,16,1,box(-69,-9,139,17,wood,7,ink,3)+line("M-57-5H51","#ec9557",3)+dot(65,0,8,"#f2a35a",ink,2),-5)+
    pos(87,20,1,box(-67,-9,133,17,"#9a463a",7,ink,3)+line("M-51-5H49",gold,2)+line("M-36 4H29M36 2H52","#673338",3)+dot(-62,-1,8,"#ed9958",ink,2.4)+dot(-62,-1,4,wood),6));
 // Slightly lopsided reading glasses with small highlights in the lenses.
 emit("readers",174,64,pair(line("M4 21Q11 22 22 28",ink,5)+dot(48,32,25,"none",ink,6)+
      dot(48,32,25,"none","#aa6043",2.8)+line("M31 19Q34 13 42 12","#fffceb",3),174)+
      line("M74 31Q87 23 100 31",ink,5)+line("M78 29Q87 25 96 29",gold,2));
 emit("tale",158,65,pair(path("M79 63Q51 52 4 55L2 10Q49 5 79 22Z","#28726a",ink,3.3)+
     path("M79 50Q51 38 9 42L6 8Q40-5 79 14Z",cream,ink,2)+
     line("M11 36Q43 31 77 44 M17 15Q44 10 66 19 M17 22Q42 17 59 23","#ce9a64",1.7)+
     line("M11 49Q46 46 66 53","#f7d47a",2),158)+
     line("M79 15V47","#cca577",2)+path("M105 39L111 57 115 51 121 54 118 37Z","#e84c42",ink,1.5));
 emit("pageCurl",76,53,path("M2 48L2 14Q34-6 74 6L72 41Q42 32 2 48Z","#fff7d9","#b67551",1.7)+
      line("M11 17Q35 5 63 12M11 25Q40 13 59 19M10 33Q26 24 45 24","#e5bd79",1.7));
 emit("littleStar",26,26,pos(13,13,1.1,star));
 // Brass lamp is a pendulum. The handles and the flame have different pivots.
 const rim=pair(line("M25 51Q6 56 8 94Q9 110 22 121",ink,8)+line("M25 51Q6 56 8 94Q9 110 22 121","#d56838",4),100);
 emit("lamp",100,150,line("M27 46Q17 5 50 5Q83 5 73 46",ink,7)+line("M27 46Q17 5 50 5Q83 5 73 46","#e8a04b",3)+rim+
    box(38,21,24,27,wood,7,ink,3)+box(32,21,36,7,gold,3,ink,3)+
    path("M28 49Q7 89 26 120H74Q93 88 72 49Z","#ffe08a",ink,3)+
    line("M29 69Q24 82 27 91","#fffad9",4)+
    path("M13 118Q47 109 87 118L91 141Q51 152 9 141Z","#db6234",ink,4)+
    line("M18 123Q53 118 80 123M19 138H78",gold,3)+
    dot(50,133,9,"#572d37",ink,2)+dot(50,133,5,"#f7b445")+
    path("M17 54Q17 33 50 34Q83 33 83 54Z","#cf5428",ink,3.6)+
    line("M27 44Q39 36 52 39","#ffbd4a",3)+box(13,51,74,8,"#d07936",4,ink,3)+line("M21 53H71",gold,3));
 emit("lampFlame",48,55,path("M24 53Q0 50 11 23L17 32Q23 19 19 2Q42 21 39 40Q37 53 24 53Z","#ff8236")+
    path("M24 53Q13 52 19 34L23 40L26 24Q40 48 24 53Z","#fff9db"));
 emit("halo",188,188,'<defs><radialGradient id="glow"><stop stop-color="#ffba40" stop-opacity=".85"/><stop offset=".6" stop-color="#ff8a36" stop-opacity=".28"/><stop offset="1" stop-color="#ff9c3c" stop-opacity="0"/></radialGradient></defs>'+dot(94,94,94,"url(#glow)"));
};
