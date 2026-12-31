// Renders everything that goes on the card, one file for each clip, in OUT. node build.js OUT PART PARTS [name...]
// Names: bg_THEME, ov_THEME, sp_SCENE, so_SCENE, fx_NAME_STAGE, cat_OUTFIT_STAGE_ACTION. What is there already is left alone.
const fs=require('fs');const {raw,pack,cat,dog}=require('./clip.js');const {wear,COATS,g}=require('./rig.js');const {put,SCALE}=require('./rig2.js');
const {FITS}=require('./fits.js');const AC=require('./acts.js').X;const {T,SP,fix}=require('./scenes.js');const FX=require('./fx.js').X;
const [,,out,part,parts,...only]=process.argv;
const pic=(s,y=34)=>process.env.PAD?cut(s,y):raw(`<svg xmlns="http://www.w3.org/2000/svg" width="240" height="252" viewBox="0 ${y} 240 252">${fix(s)}</svg>`);
// The renderer stops at see-through groups that are outside the picture. PAD=1 draws a bigger one and cuts it out.
const cut=(s,y=34)=>{const M=200,b=raw(`<svg xmlns="http://www.w3.org/2000/svg" width="${240+2*M}" height="${252+2*M}" viewBox="${-M} ${y-M} ${240+2*M} ${252+2*M}">${fix(s)}</svg>`),o=Buffer.alloc(240*252*4);for(let r=0;r<252;r++)b.copy(o,r*960,((r+M)*(240+2*M)+M)*4,((r+M)*(240+2*M)+M+240)*4);return o};
const mix=(a,b,w)=>{const o=Buffer.alloc(a.length);for(let i=0;i<a.length;i++)o[i]=Math.round(a[i]*(1-w)+b[i]*w);return o};
const loop=(f,rate,secs)=>{const n=Math.round(rate*secs),X=rate,fr=[];for(let i=0;i<n;i++){const p=pic(f(20+i/rate)),k=i-(n-X)+1;fr.push(k>0?mix(p,pic(f(20+i/rate-secs)),k/(X+1)):p)}return fr};
const J=[];
for(const [k,t] of Object.entries(T)){J.push(['bg_'+k,()=>pack(loop(t.bg,8,10),240,252,1,8,1)]);if(t.over(20.5)||t.over(23))J.push(['ov_'+k,()=>pack(loop(t.over,8,10),240,252,1,8,0)])}
for(const [k,t] of Object.entries(SP)){const s=/burst|arena/.test(k)?4:5;J.push(['sp_'+k,()=>pack(loop(t.bg,8,s),240,252,1,8,1)]);if(t.over(20.5))J.push(['so_'+k,()=>pack(loop(t.over,8,s),240,252,1,8,0)])}
for(const [k,a] of Object.entries(FX))for(const s of a.fit?[0,1,2]:[0]){const n=Math.round(a.d*a.r);J.push([`fx_${k}_${s}`,()=>pack([...Array(n)].map((_,i)=>pic(a.fit?put(s,a.f(i/a.r)):a.f(i/a.r),0)),240,252,1,a.r,0)])}
// The kitten, young and legendary cat have styles of their own, the others are drawn on the grown cat. A legendary cat wears those too.
const ST=(f,s)=>f=='bare'||f=='plain'?[0,1,2,3]:[s===undefined?2:s];
for(const [f,,fs_] of [['bare'],...FITS])for(const s of ST(f,fs_))for(const [k,a] of Object.entries(AC))if(!!a.bare==(f=='bare'))J.push([`cat_${f}_${s}_${k}`,()=>cat(f,s,k)]);
const {D:DOGS,MOVES,WEAR,COLLARS}=require('./rig.js').A.DOG;for(const f of ['plain',...WEAR,...COLLARS.map(c=>c[0])])DOGS.forEach((d,i)=>{for(const s of [0,1])for(const k of MOVES)J.push([`dog_${i}_${f}_${s}_${k}`,()=>dog(i,s,k,f)])});
module.exports={J};
if(require.main===module)(async()=>{fs.mkdirSync(out,{recursive:true});let n=0;const t0=Date.now();
 for(let i=0;i<J.length;i++){const [k,f]=J[i];if(only.length?!only.some(o=>k.startsWith(o)):i%parts!=part)continue;
  const p=`${out}/${k}.clip`,no=`${out}/${k}.failed`;if(!only.length&&(fs.existsSync(p)||fs.existsSync(no)))continue;fs.writeFileSync(no,'');
  const r=f();fs.writeFileSync(p+'.tmp',r.out);fs.renameSync(p+'.tmp',p);fs.unlinkSync(no);n++;fs.appendFileSync(out+'/log.txt',`${k} ${r.out.length} ${r.log.trim()}\n`);
  // the pictures are only let go between two rounds of the event loop
  if(global.gc){gc();await new Promise(r=>setImmediate(r));gc();await new Promise(r=>setImmediate(r))}}
 console.log('done',part,n,((Date.now()-t0)/1000|0)+' s')})();
