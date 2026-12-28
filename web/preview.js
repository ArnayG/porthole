'use strict';
const $=id=>document.getElementById(id);
const canvas=$('display');
const ctx=canvas.getContext('2d',{alpha:false});
const frame=ctx.createImageData(480,320);
const rgb=new Uint32Array(frame.data.buffer), colors=new Uint32Array(65536);
for(let p=0;p<65536;p++)colors[p]=0xff000000|(((p&31)*255/31)<<16)|((((p>>5)&63)*255/63)<<8)|((p>>11)*255/31);
let engine,ac,gain,analyser,fileUrl,last=0,fps=30,count=0,fpsStart=0,held=null,muted=false;
const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches;
const binary=b64=>Uint8Array.from(atob(b64),ch=>ch.charCodeAt(0));
const state=k=>engine.read_state(k);
const strings=[
  ["Tap Rocky or drag his pod. Try the planets, too.","Tap Snoopy or drag his plane. Look for the balloon."],
  "Tap a clue to find your next discovery.","Read a note or return to the view.",
  "Choose a game. Each theme keeps its own scores.","Start when you’re ready.",
  "Drag anywhere up and down to steer.","Wait for your turn, then tap the sequence.",
  "Hold and slide to aim. Lift to launch.","The game is paused.","Play again or try another game.",
  "Tap Test speaker for a sound check.","Try a local audio file below.","Try a local audio file below.",
  "Controls reset on a fresh boot.","The board readings here are simulated."
];
function audioStart(){
  try {
    if(!ac){
      ac=new AudioContext();gain=ac.createGain();analyser=ac.createAnalyser();
      analyser.fftSize=128;
      ac.createMediaElementSource($('track')).connect(gain);
      gain.connect(analyser).connect(ac.destination);
    }
    if(ac.state==='suspended')ac.resume().catch(()=>{});
  }catch{}
}
function mute(){
  muted=!muted;
  $('silence').querySelector('use').setAttribute('href',muted?'#mute':'#audio');
  $('silence').setAttribute('aria-label',muted?'Enable preview audio':'Mute preview');
}
function sound(){
  const n=engine.cue_samples();
  if(!ac)return;
  const v=state(2)/10;
  gain.gain.value=muted?0:v*.8;
  if(!n||muted)return;
  const signed=new Int16Array(engine.memory.buffer,engine.effects(),n);
  const b=ac.createBuffer(1,n,48000),a=b.getChannelData(0);
  for(let i=0;i<n;i++)a[i]=signed[i]/32768;
  const src=ac.createBufferSource();src.buffer=b;src.connect(gain);src.start();
}
const meter=new Uint8Array(64);
function level(){
  if(!analyser)return 0;
  analyser.getByteFrequencyData(meter);
  return Math.floor(Math.max(...meter)*100/255);
}
function releaseAudio(){
  $('track').pause();$('track').removeAttribute('src');
  if(fileUrl){URL.revokeObjectURL(fileUrl);fileUrl='';$('file').value='';}
}
let previous='',lastPlayer=0;
function reflect(){
  const view=state(0), channel=state(1), volume=state(2), light=state(3), flip=state(4), route=state(5);
  const stamp=[view,channel,volume,light,flip,route,muted].join('/');
  if(previous===stamp)return;
  previous=stamp;
  const hint=view===0?strings[0][channel]:strings[view];
  $('hint').textContent=hint||'Tap the screen to explore.';
  $('channel').style.setProperty('--turn',channel?'40deg':'-40deg');
  $('volume').style.setProperty('--turn',(volume-5)*23+'deg');
  $('volume').setAttribute('aria-valuenow',volume);
  canvas.style.filter=light===8?'none':'brightness('+(0.28+light*.09)+')';
  canvas.style.transform=flip?'rotate(180deg)':'none';
  $('player').hidden=!route;
  if(lastPlayer && !route)releaseAudio();
  lastPlayer=route;
}
function render(t){
  if(!last)last=t;
  if(t-last>=1000/33||last===t){
    const p=engine.frame(Math.round(t-last),fps,level(),Number(!$('track').paused));
    last=t;count++;
    if(t-fpsStart>=1000){fps=Math.round(1000*count/(t-fpsStart));fpsStart=t;count=0;}
    const pixels=new Uint16Array(engine.memory.buffer,p,153600);
    for(let i=0;i<pixels.length;i++)rgb[i]=colors[pixels[i]];
    ctx.putImageData(frame,0,0);sound();reflect();
  }
  requestAnimationFrame(render);
}
function send(e,down){
  const b=canvas.getBoundingClientRect();
  let x=Math.floor((e.clientX-b.left)*480/b.width),y=Math.floor((e.clientY-b.top)*320/b.height);
  if(state(4)){x=479-x;y=319-y;}
  engine.pointer(down?1:0,x,y);
}
function cancel() {
  if(held!==null){engine.pointer(0,-10,-10);held=null;}
}
canvas.onpointerdown=e=>{
  if(!engine||held!==null||e.button!==0)return;
  e.preventDefault();audioStart();canvas.setPointerCapture(e.pointerId);held=e.pointerId;send(e,true);
};
canvas.onpointerup=e=>{
  if(e.pointerId!==held)return;
  held=null;send(e,false);
};
canvas.onpointermove=e=>{if(e.pointerId===held)send(e,true);};
canvas.onlostpointercapture=canvas.onpointercancel=cancel;
$('channel').onclick=()=>{audioStart();engine?.switch_channel();};
let drag=0,startVol=0,knob=null;
$('volume').onpointerdown=e=>{
  if(!engine)return;
  e.currentTarget.setPointerCapture(e.pointerId);knob=e.pointerId;
  drag=e.clientX-e.clientY;startVol=state(2);audioStart();
};
$('volume').onpointermove=e=>{
  if(e.pointerId!==knob)return;
  const vol=Math.max(0,Math.min(10,startVol+Math.round((e.clientX-e.clientY-drag)/9)));
  if(vol!==state(2))engine.set_volume(vol);
};
$('volume').onpointerup=e=>{
  if(knob!==e.pointerId)return;
  if(Math.abs(e.clientX-e.clientY-drag)<4){
    const r=e.currentTarget.getBoundingClientRect();engine.set_volume(startVol+(e.clientX<r.left+r.width/2?-1:1));
  }
  knob=null;
};
$('volume').onlostpointercapture=()=>{knob=null;};
$('volume').onkeydown=e=>{
  if(!engine||!e.key.startsWith('Arrow'))return;
  audioStart();e.preventDefault();engine.set_volume(state(2)+(['ArrowUp','ArrowRight'].includes(e.key)?1:-1));
};
$('reset').onclick=()=>{cancel();releaseAudio();engine?.setup(reduced);};
$('guide').onclick=()=>{cancel();engine?.pause_game();$('helpPage').showModal();};
$('silence').onclick=()=>{audioStart();mute();};
$('focus').onclick=()=>{
  const full=document.body.classList.toggle('focus');
  $('focus').querySelector('use').setAttribute('href',full?'#shrink':'#expand');
  $('focus').setAttribute('aria-label',full?'Show TV':'Screen only');
  $('focus').title=full?'Show TV (F)':'Screen only (F)';
};
$('file').onchange=()=>{
  const file=$('file').files[0];if(!file)return;
  audioStart();releaseAudio();fileUrl=URL.createObjectURL(file);
  $('track').src=fileUrl;
  $('track').play().catch(()=>{$('hint').textContent='Choose a file playable by this browser.';});
};
$('closePlayer').onclick=()=>{
  releaseAudio(); engine?.stop_source();
};
function tap(x,y){engine.pointer(1,x,y);engine.pointer(0,x,y);}
document.addEventListener('keydown',e=>{
  if(!engine||e.ctrlKey||e.altKey||e.metaKey||e.repeat||$('helpPage').open)return;
  const k=e.key.toLowerCase();
  if(k==='?')$('guide').click();
  if(k==='t')$('channel').click();
  if(k==='f')$('focus').click();
  if(k==='m')$('silence').click();
  if(k==='escape')engine.escape_view();
  if(['g','s','l'].includes(k)){engine.go_home();tap(({g:227,s:353,l:112})[k],285);}
  if(state(0)===6 && /^[1-4]$/.test(k)){audioStart();const i=Number(k)-1;tap(i%2?390:90,i>=2?235:120);}
});
document.addEventListener('visibilitychange',()=>{
  if(document.hidden){cancel();engine?.pause_game();}
  last=0;
});
async function boot(){
  engine=(await WebAssembly.instantiate(binary('__WASM__'))).instance.exports;
  const pack=new Blob([binary('__ART__')]).stream().pipeThrough(new DecompressionStream('deflate'));
  const pixels=new Uint8Array(await new Response(pack).arrayBuffer());
  if(pixels.length!==engine.asset_bytes())throw new Error('Invalid graphics atlas');
  new Uint8Array(engine.memory.buffer,engine.assets(),pixels.length).set(pixels);
  engine.setup(reduced);$('loading').hidden=true;fpsStart=performance.now();
  requestAnimationFrame(render);
}
boot().catch(err=>{$('loading').textContent='Open this file in a current version of Chrome or Safari.';console.error(err);});
