// Boot the actual merged install image in Espressif QEMU. The emulated target
// lacks SPI2/I2C/I2S, so compare the pre-I/O image and stop before the LCD bus.
import {spawn} from 'node:child_process';
import {existsSync,mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {inflateSync,crc32} from 'node:zlib';
import assert from 'node:assert/strict';
process.chdir(fileURLToPath(new URL('../',import.meta.url)));
const localQemu='.local/qemu/bin/qemu-system-xtensa';
const qemu=process.env.QEMU||(existsSync(localQemu)?localQemu:'qemu-system-xtensa');
const sim=readFileSync('Preview.html','utf8');
const blocks=[...sim.matchAll(/binary\('([A-Za-z0-9+/=]{500,})'\)/g)].map(m=>Buffer.from(m[1],'base64'));
const api=(await WebAssembly.instantiate(blocks[0])).instance.exports;
new Uint8Array(api.memory.buffer,api.assets(),api.asset_bytes()).set(inflateSync(blocks[1]));
api.setup(0);
const ref=crc32(new Uint8Array(api.memory.buffer,api.frame(0,0,0,0),307200)).toString(16).padStart(8,'0');
mkdirSync('.build',{recursive:true});
const padded=Buffer.alloc(16*1024*1024,0xff);
readFileSync('install/Porthole.bin').copy(padded);
const filename='.build/qemu-flash.bin';
writeFileSync(filename,padded);
const args=['-M','esp32s3','-m','8M','-drive','file='+filename+',if=mtd,format=raw',
  '-global','driver=timer.esp32s3.timg,property=wdt_disable,value=true',
  '-global','driver=ssi_psram,property=is_octal,value=true','-nic','none',
  '-nographic','-serial','mon:stdio','-no-reboot'];
async function boot(i){
  const proc=spawn(qemu,args,{stdio:['ignore','pipe','pipe']});
  let log='',finished=false;
  function receive(bytes){
    log+=bytes.toString();
    if(!finished && (/First frame CRC32 .*MiB/.test(log)||log.length>100000)){
      finished=true;proc.kill('SIGTERM');
    }
  }
  proc.stdout.on('data',receive); proc.stderr.on('data',receive);
  const timeout=setTimeout(()=>proc.kill('SIGKILL'),16000);
  try {
    await new Promise((resolve,reject)=>{proc.once('error',reject);proc.once('close',resolve);});
  } finally {
    clearTimeout(timeout);
    writeFileSync('.build/boot-'+i+'.log',log);
  }
  assert(log.includes('SPI SRAM memory test OK') && log.includes('SPI Flash Size : 16MB'));
  assert(!/Guru Meditation|abort\(\)|assert failed/.test(log));
  assert(log.includes('First frame CRC32 '+ref+', PSRAM 8 MiB'),log.slice(-900));
  assert(readFileSync(filename).equals(padded),'Emulated flash changed');
  console.log(`Cold boot ${i} · S3, 16 MiB flash, 8 MiB OPI RAM, first-frame CRC32 ${ref}, flash unchanged`);
}
for(let i=1;i<=3;i++)await boot(i);
