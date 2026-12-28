// Artwork contact sheet for checking the individual drawings before packing.
import { Resvg } from '@resvg/resvg-js';
import fs from 'node:fs';
import { at } from './ink.mjs';
import { orbitSky, saturn, moon, earth, stars5Glow } from './orbit.mjs';
import { habitat, rocky, shine } from './rocky.mjs';
export function proof(file, scene, w=480, h=320, ratio=2) {
  fs.mkdirSync('.build/art',{recursive:true});
  const svg=`<svg xmlns="http://www.w3.org/2000/svg" width="${w*ratio}" height="${h*ratio}" viewBox="0 0 ${w} ${h}" stroke-linecap="round" stroke-linejoin="round">${scene}</svg>`;
  fs.writeFileSync('.build/art/'+file+'.png',new Resvg(svg).render().asPng());
}
export function orbitProof() {return orbitSky()+at(86,89,saturn(),1,-4)+at(392,72,moon(),.98,14)+at(421,231,earth(),1.19,13)
  +at(74,195,stars5Glow(),1.04,9)+at(240,137,habitat()+rocky(2.4)+shine());}
proof('orbit',orbitProof());
import {flightSky,balloon,cloud} from './sky.mjs';
import {plane,prop,muffler,woodstock} from './ace.mjs';
export function flightProof() {return flightSky()+at(54,54,cloud(),.92)+at(204,29,cloud(),.59)+at(452,124,cloud(),.81)
  +at(310,98,cloud(),.65)+at(97,134,cloud(),.59)+at(55,157,cloud(),1.04)+at(82,87,balloon(),.79,6)
  +at(239,136,at(-132,-94,plane()+at(85,64,muffler(.4),1,15)+at(51,26,woodstock(),.94,10)+at(214,119,prop(.6))),1.05,-4);}
proof('flight',flightProof());
import {cabin} from './cabin.mjs';
proof('both',orbitProof()+cabin(false)+at(0,320,flightProof()+cabin(true)),480,640,1.5);
