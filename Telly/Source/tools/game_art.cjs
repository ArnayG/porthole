// Small images used by both the board and the WebAssembly preview.
module.exports=(sprite)=>{
 const navy='#162f45',out='stroke="'+navy+'" stroke-linejoin="round" stroke-linecap="round" stroke-width="2.2"';
 function svg(w,h,c){return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}"><g ${out}>${c}</g></svg>`;}
 require('./cub_art.cjs')(sprite);
 const star=`<path d="M28 3L36 18L53 22L41 35L42 52L28 44L12 51L15 34L3 21L20 18Z" fill="#ffcc50"/>
 <path d="M14 24L23 22L28 13" fill="none" stroke="#fff7b9" stroke-width="4"/>
 <path d="M17 45L28 38L39 44L39 48L28 42L15 49Z" fill="#e09928" stroke="none"/>`;
 const tiles={
  Star:star,
  Cocoa:`<path d="M40 21C56 17 56 40 39 39Z" fill="#faf0d8"/><path d="M43 26Q51 27 43 34" fill="none"/><path d="M9 20H43V38Q43 47 31 48H21Q9 47 9 37Z" fill="#d8483b"/>
  <ellipse cx="26" cy="20" rx="17" ry="5" fill="#784729"/><path d="M20 32Q21 28 25 32Q31 28 32 32Q34 36 26 41Q19 36 20 32" fill="#ffdf94" stroke="none"/><path d="M21 13C25 10 17 9 21 5 M32 13C36 9 28 8 32 4" stroke="#a9633b" fill="none"/>`,
  Fir:`<path d="M24 40H32V52H24Z" fill="#985730"/><path d="M28 4L14 22H20L9 33H17L5 45H51L39 33H46L36 22H42Z" fill="#21886f"/>
  <path d="M15 21L22 20L27 15L32 20L40 21L28 5Z" fill="#fffcf2" stroke="none"/>
  <g fill="#ffdc84" stroke="none"><circle cx="22" cy="28" r="3"/><circle cx="35" cy="39" r="3"/><circle cx="29" cy="23" r="2"/></g>`,
  Mitten:`<g transform="rotate(17 28 28)"><path d="M17 43Q9 36 6 27Q7 19 14 24L18 27V14C18 -2 44 -2 44 15V30Q44 39 38 43" fill="#f26349"/>
  <rect x="15" y="39" width="28" height="11" rx="4" fill="#ffda85"/><path stroke="#fff8dd" stroke-width="3" d="M31 14V32M24 18L38 28M38 18L24 28"/></g>`,
  Ice:`<g fill="none" stroke="#156e98" stroke-width="4">${[0,60,120].map(a=>`<path transform="rotate(${a} 28 28)" d="M28 4V52M21 9L28 16L35 9M21 47L28 40L35 47"/>`).join('')}</g><circle cx="28" cy="28" r="6" fill="#d6f4ff" stroke="#156e98" stroke-width="3"/>`,
  Home:`<rect x="36" y="9" width="7" height="17" fill="#b9503b"/><path d="M10 24L28 9L46 24V48H10Z" fill="#d77746"/><path d="M4 24L28 5L52 24L49 30L28 13L7 30Z" fill="#fffef0"/><path d="M19 30H36V44H19Z" fill="#ffdf77"/><path d="M27 31V43M19 37H35" stroke="#9d492f"/>`
 };
 for(const [key,data] of Object.entries(tiles))sprite('tile'+key,svg(56,56,data),51);
 sprite('glint',svg(56,56,star),39);
 sprite('storm',svg(60,48,`<path d="M13 33C0 33 -2 13 14 12C16 -1 37 0 40 10Q52 8 53 19C62 24 56 34 49 34Z" fill="#344b70"/><path d="M12 23Q8 18 17 17Q20 6 29 9" stroke="#6e8da3" stroke-width="3" fill="none"/><path d="M32 20L21 35H29L26 46L42 29H34L38 20Z" fill="#ffd675"/>`),60);
 sprite('roof',svg(248,56,`
 <path d="M10 50L121 8L236 50Z" fill="#ad5337" stroke-width="5"/>
 <rect x="197" y="13" width="19" height="29" fill="#8b4537"/>
 <rect x="193" y="10" width="27" height="8" rx="3" fill="#eff9f5"/>
 <path d="M4 42L124 3L243 42L240 54L124 18L8 54Z" fill="#bd6042"/>
 <path d="M4 40L124 2L244 39C248 43 242 50 232 47L192 36Q176 40 170 29L124 14L81 28Q77 38 67 34L19 49Q3 54 4 40Z" fill="#edf8ee"/>
 <circle cx="124" cy="34" r="10" fill="#ffdb72"/><circle cx="124" cy="34" r="4" fill="#fc973d" stroke="none"/>`),232);
};
