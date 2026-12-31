const {Resvg}=require('/tmp/npmt/node_modules/@resvg/resvg-js');const fs=require('fs');
const {wear,COATS,g,sin}=require('./rig.js');const {draw,put}=require('./rig2.js');const {FITS}=require('./fits.js');
const mode=process.argv[2];let cells=[];
if(mode=='coats')COATS.forEach((c,i)=>cells.push(()=>{wear(i);return put(2,draw('plain',2,{}))}));
if(mode=='fits')FITS.forEach(([k])=>cells.push(()=>{wear(+process.argv[4]||0);return put(2,draw(k,2,{}))}));
if(mode=='kit')FITS.forEach(([k])=>cells.push(()=>{wear(+process.argv[4]||0);return put(0,draw(k,0,{raise:-10}))}));
const cols=+process.argv[5]||8,rows=Math.ceil(cells.length/cols);
const svg=`<svg xmlns="http://www.w3.org/2000/svg" width="${cols*200}" height="${rows*210}" viewBox="0 0 ${cols*240} ${rows*252}"><rect width="100%" height="100%" fill="#7f8fc0"/>${cells.map((f,i)=>g(`translate(${i%cols*240} ${(i/cols|0)*252})`,f())).join('')}</svg>`;
fs.writeFileSync(process.argv[3],new Resvg(svg,{font:{loadSystemFonts:false}}).render().asPng());
