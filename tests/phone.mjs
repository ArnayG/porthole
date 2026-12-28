// Local integration fixture. Mimics the board's ACKs but discards every audio
// packet, and serves only the embedded player. For manual browser checks.
import {createServer} from 'node:http';
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const RATE=44100, N=8*RATE;
const wav=Buffer.alloc(44+N*4);
wav.write('RIFF',0);wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);
wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(2,22);
wav.writeUInt32LE(RATE,24);wav.writeUInt32LE(RATE*4,28);
wav.writeUInt16LE(4,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(N*4,40);
for(let i=0;i<N;i++){
    // A low-level sweeping test tone with equal but opposite DC offsets.
    const t=i/RATE,x=Math.round(1400*Math.sin(2*Math.PI*(172*t+43*t*t)));
    wav.writeInt16LE(x+55,44+4*i);
    wav.writeInt16LE(x-55,46+4*i);
}
mkdirSync('.build',{recursive:true});
writeFileSync('.build/speaker-check.wav',wav);
const port=Number(process.argv[2]||8414);
let epoch=0,total=0,peak=0;
createServer(async(req,res)=>{
    if(req.method==='GET'&&req.url==='/'){
        res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store',
          'Content-Security-Policy':"default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'"});
        res.end(readFileSync('firmware/main/player.html'));return;
    }
    if(req.method!=='POST'||!['/chunk','/stop'].includes(req.url)||
        req.headers.origin!=='http://127.0.0.1:'+port||req.headers['x-porthole']!=='1'||
        req.headers['content-type']!=='application/octet-stream'||Number(req.headers['content-length'])>8192){
        res.writeHead(400).end('Unexpected request');return;
    }
    const data=[];for await(const chunk of req)data.push(chunk);
    const block=Buffer.concat(data);
    if(req.url==='/stop'){
        console.log('Reset after',total,'samples. Peak',peak);
        total=peak=epoch=0;
        res.end('0');return;
    }
    assert(block.length>0&&block.length<=8192&&block.length%2===0);
    for(let i=0;i<block.length;i+=2)peak=Math.max(peak,Math.abs(block.readInt16LE(i)));
    if(!epoch)epoch=Date.now()+170;
    total+=block.length/2;
    const queued=()=>Math.max(0,total-Math.max(0,Date.now()-epoch)*48);
    while(queued()>32768)await new Promise(resolve=>setTimeout(resolve,4));
    if(total%48000===0 || block.length<8192)console.log('Received',total,'mono samples. Peak',peak);
    res.end(String(queued()));
}).listen(port,'127.0.0.1',()=>console.log('Phone test at http://127.0.0.1:'+port));
