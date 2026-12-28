// Artwork contact sheet for checking the individual drawings before packing.
import { Resvg } from '@resvg/resvg-js';
import fs from 'node:fs';
import { at } from './ink.mjs';
import { orbitSky } from './orbit.mjs';
import { habitat, rocky, shine } from './rocky.mjs';
export function proof(file, scene, w=480, h=320, ratio=2) {
  fs.mkdirSync('.build/art',{recursive:true});
  const svg=`<svg xmlns="http://www.w3.org/2000/svg" width="${w*ratio}" height="${h*ratio}" viewBox="0 0 ${w} ${h}" stroke-linecap="round" stroke-linejoin="round">${scene}</svg>`;
  fs.writeFileSync('.build/art/'+file+'.png',new Resvg(svg).render().asPng());
}
export function orbitProof() {return orbitSky()+at(240,137,habitat()+rocky(2.4)+shine());}
proof('orbit',orbitProof());
import {flightSky} from './sky.mjs';
import {plane,prop,muffler,woodstock} from './ace.mjs';
export function flightProof() {return flightSky()+at(239,136,at(-132,-94,plane()+at(85,64,muffler(.4),1,15)+at(51,26,woodstock(),.94,10)+at(214,119,prop(.6))),1.05,-4);}
proof('flight',flightProof());
import {cabin} from './cabin.mjs';
proof('both',orbitProof()+cabin(false)+at(0,320,flightProof()+cabin(true)),480,640,1.5);
