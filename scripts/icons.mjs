// Render the original vector dial for both Apple platforms.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {Resvg} from '@resvg/resvg-js';
import {execFileSync} from 'node:child_process';
const vector=readFileSync('link/icon.svg','utf8');
function render(svg,width,file){
  const png=new Resvg(svg,{fitTo:{mode:'width',value:width}}).render().asPng();
  writeFileSync(file,png);
}
render(vector,1024,'link/Assets.xcassets/AppIcon.appiconset/Porthole.png');
const iconset='.build/Porthole.iconset';
mkdirSync(iconset,{recursive:true});
const rounded=vector.replace('<defs>',`<defs><clipPath id="mac"><rect x="0" y="0" width="1024" height="1024" rx="218"/></clipPath>`)
  .replace('<path d="M0 0',`<g transform="translate(86 86) scale(.832)" clip-path="url(#mac)"><path d="M0 0`)
  .replace('</svg>','</g></svg>');
for(const n of [16,32,128,256,512])for(const scale of [1,2])
  render(rounded,n*scale,`${iconset}/icon_${n}x${n}${scale===2?'@2x':''}.png`);
execFileSync('iconutil',['-c','icns',iconset,'-o','link/Porthole.icns']);
