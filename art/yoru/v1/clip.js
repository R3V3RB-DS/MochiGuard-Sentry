// Draws one clip and packs it. node clip.js cat OUTFIT STAGE ACTION FILE
const {Resvg}=require('/tmp/npmt/node_modules/@resvg/resvg-js');const {spawnSync}=require('child_process');const fs=require('fs');
const {wear,COATS,g}=require('./rig.js');const {draw,put}=require('./rig2.js');
const FD=fs.readdirSync(__dirname+'/fonts').map(f=>__dirname+'/fonts/'+f);
const none=/<(?:circle|ellipse)[^>]* (?:r|rx|ry)="-?(?:0(?:\.0*)?|[\d.]+e-\d+)"[^>]*?\/>/g;
const raw=(svg)=>{svg=svg.replace(none,"");const im=new Resvg(svg,{font:{loadSystemFonts:false,fontFiles:FD,defaultFontFamily:'Fredoka'}}).render();return im.pixels};
function pack(frames,W,H,K,rate,bg){const h=Buffer.alloc(24);[W,H,K,frames.length,rate,bg].forEach((v,i)=>h.writeInt32LE(v,i*4));
 const r=spawnSync('/tmp/encode',[],{input:Buffer.concat([h,...frames]),maxBuffer:1<<30,env:Object.assign({},process.env,{OMP_NUM_THREADS:'1'})});if(r.status!==0)throw new Error('encode '+r.stderr);return {out:r.stdout,log:String(r.stderr)}}
const TOP=[24,8,0,0];
function cat(fit,stage,act,coats){const {X}=require('./acts.js');require('./fits.js');const a=X[act],n=Math.round(a.d*a.r),K=coats||COATS.length,Y=TOP[stage],H=252-Y,fr=[];
 for(let i=0;i<n;i++){let s='';for(let k=0;k<K;k++){wear(k);const q=a.f(i/a.r);s+=`<svg x="0" y="${k*H}" width="240" height="${H}" viewBox="0 ${Y} 240 ${H}">${put(stage,draw(a.bare?'bare':fit,stage,q))}</svg>`}
  fr.push(raw(`<svg xmlns="http://www.w3.org/2000/svg" width="240" height="${H*K}" viewBox="0 0 240 ${H*K}">${s}</svg>`))}
 const r=pack(fr,240,H,K,a.r,0);r.out.writeInt32LE(r.out.readInt32LE(4)+Y,4);return r}
// A dog on a play date. Each breed has a shape of its own, so each has its own clip. A collar has a palette for each colour.
function dog(breed,size,act,fit='plain'){const {X}=require('./acts.js');require('./fits.js');const {D,COLLARS}=require('./rig.js').A.DOG,a=X[act],n=Math.round(a.d*a.r),fr=[];
 const col=COLLARS.find(c=>c[0]==fit),V=(col?col.slice(1):[[]]).map(c=>Object.assign({},D[breed],{collar:c[1],tag:c[2]})),H=252;
 for(let i=0;i<n;i++)fr.push(raw(`<svg xmlns="http://www.w3.org/2000/svg" width="240" height="${H*V.length}" viewBox="0 0 240 ${H*V.length}">${V.map((v,k)=>{wear(v);return `<svg x="0" y="${k*H}" width="240" height="${H}" viewBox="0 0 240 ${H}">${put(size,draw(fit,size,a.f(i/a.r)))}</svg>`}).join('')}</svg>`));
 return pack(fr,240,H,V.length,a.r,0)}
module.exports={raw,pack,cat,dog};
if(require.main===module){const t=Date.now(),r=cat(process.argv[2],+process.argv[3],process.argv[4],+process.argv[6]||0);fs.writeFileSync(process.argv[5],r.out);console.log(process.argv.slice(2,5).join(' '),r.out.length>>10,'KB',Date.now()-t,'ms',r.log.trim())}
