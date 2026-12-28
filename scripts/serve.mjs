// Expose exactly the simulator, never the project directory or device backups.
import {createServer} from 'node:http';
import {readFileSync} from 'node:fs';
const port=Number(process.argv[2]||8413);
createServer((req,res)=>{
  if(!['/','/Preview.html'].includes(req.url)){res.writeHead(404).end();return;}
  res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'});
  res.end(readFileSync(new URL('../Preview.html',import.meta.url)));
}).listen(port,'127.0.0.1',()=>console.log('Preview on http://127.0.0.1:'+port));
