// Renders what only the dog version has: every breed without clothes, and the clothes as clips of their own (dress.js).
// node dogclips.js OUT PART PARTS [name...]   pup_BREED_STAGE_ACTION, wear_OUTFIT_STAGE_CUT_ACTION. What is there already is left alone.
process.env.DOG=1;const fs=require('fs');const {spawnSync}=require('child_process');const {raw}=require('./clip.js');const {wear,A}=require('./rig.js');const {draw,put}=require('./rig2.js');const {FITS}=require('./fits.js');const AC=require('./acts.js').X;const {fix}=require('./scenes.js');
const {CUT,dress}=require('./dress.js');const {D,COLLARS,MOVES}=A.DOG;
const DEN=MOVES;      // the small sizes of outfits are only for the den, and in one build
const ENC=process.env.ENCODE||'/tmp/encode2';
const svg=s=>`<svg xmlns="http://www.w3.org/2000/svg" width="240" height="252" viewBox="0 0 240 252">${fix(s)}</svg>`;
const M=200,big=s=>`<svg xmlns="http://www.w3.org/2000/svg" width="${240+2*M}" height="${252+2*M}" viewBox="${-M} ${-M} ${240+2*M} ${252+2*M}">${fix(s)}</svg>`;
// The renderer stops at see-through groups that are outside the picture. PAD=1 draws a bigger one and cuts it out.
const pic=s=>{if(!process.env.PAD)return raw(svg(s));const b=raw(big(s)),o=Buffer.alloc(240*252*4);for(let r=0;r<252;r++)b.copy(o,r*960,((r+M)*(240+2*M)+M)*4,((r+M)*(240+2*M)+M+240)*4);return o};
function pack(frames,K,rate,mix){const h=Buffer.alloc(24);[240,252,K,frames.length/K,rate,0].forEach((v,i)=>h.writeInt32LE(v,i*4));
 const r=spawnSync(ENC,[],{input:Buffer.concat([h,...frames]),maxBuffer:1<<30,env:Object.assign({},process.env,{OMP_NUM_THREADS:'1'},mix?{MIX:mix}:{})});if(r.status!==0)throw new Error('encode '+r.status+r.stderr);return {out:r.stdout,log:String(r.stderr)}}
const pup=(b,s,k)=>{const a=AC[k],n=Math.round(a.d*a.r),fr=[];wear(D[b]);for(let i=0;i<n;i++)fr.push(pic(put(s,draw('bare',s,Object.assign({lay:1},a.f(i/a.r))))));return pack(fr,1,a.r)};
// How much of it is clothes, and in which colours: drawn once with everything else black and once white.
const B='#000000',W='#ffffff';
function matte(a,b,others){const o=others.map(()=>Buffer.alloc(a.length)).concat([Buffer.alloc(a.length)]);
 for(let i=0;i<a.length;i+=4){const t=Math.max(b[i]-a[i],b[i+1]-a[i+1],b[i+2]-a[i+2],0),al=a[i+3]-t;if(al<20)continue;
  const lum=(a[i]*.3+a[i+1]*.6+a[i+2]*.1)*255/al;let A1=255;if(al<235){if(lum<92)A1=al;else if(al<110)continue}
  [a,...others].forEach((p,n)=>{for(let k=0;k<3;k++)o[n][i+k]=Math.min(A1,Math.round(p[i+k]*A1/al));o[n][i+3]=A1})}
 return o}
const rgb=c=>{const n=parseInt(c.slice(1),16);return [n>>16,n>>8&255,n&255].map(v=>(v/255).toFixed(4))};
function clothes(fit,s,cut,k){const a=AC[k],n=Math.round(a.d*a.r),fr=[],P=q=>c=>k2=>pic(put(s,dress(fit,s,cut,q,k2,Object.assign({scarf:B,mane:B,collar:B,tag:B},c))));
 const col=COLLARS.find(c=>c[0]==fit),first=P(a.f(0)),zero=first({})(B),keys=['scarf','mane','collar','tag'].filter(c=>!first({[c]:W})(B).equals(zero));
 for(let i=0;i<n;i++){const f=P(a.f(i/a.r));fr.push(...matte(f({})(B),f({})(W),keys.map(c=>f({[c]:W})(B))))}
 const pals=col?col.slice(1).map(c=>({collar:c[1],tag:c[2]||'#ffd86b'})):D.map(d=>({scarf:d.scarf,mane:d.tail[1]}));
 return pack(fr,1+keys.length,a.r,keys.length?[pals.length,...pals.flatMap(p=>keys.flatMap(c=>rgb(p[c])))].join(' '):'')}
const J=[];
D.forEach((d,b)=>{for(const s of [0,1,2])for(const k in AC)J.push([`pup_${b}_${s}_${k}`,()=>pup(b,s,k)])});
for(const [f,,st] of [...FITS,...COLLARS.map(c=>[c[0]])])for(const s of f=='plain'?[0,1,2,3]:st===undefined?[0,1,2]:[st])for(let c=0;c<CUT.length;c++)for(const k in AC)if((c==1||f=='plain'||st!==undefined||s==2||/^(collar|spikes)$/.test(f))&&!AC[k].bare&&(f=='plain'||st!==undefined||s==2||/^(collar|spikes)$/.test(f)||DEN.includes(k)))J.push([`wear_${f}_${s}_${c}_${k}`,()=>clothes(f,s,c,k)]);
module.exports={J};
if(require.main===module)(async()=>{const [,,out,part,parts,...only]=process.argv;fs.mkdirSync(out,{recursive:true});let n=0;const t0=Date.now(),re=only.length?new RegExp('^('+only.join('|')+')$'):0;let at=-1;
 for(let i=0;i<J.length;i++){const [k,f]=J[i];if(re&&!re.test(k))continue;if(++at%parts!=part)continue;
  const p=`${out}/${k}.clip`,no=`${out}/${k}.failed`;if(fs.existsSync(p)||!process.env.PAD&&fs.existsSync(no))continue;fs.writeFileSync(no,'');
  const r=f();fs.writeFileSync(p+'.tmp',r.out);fs.renameSync(p+'.tmp',p);fs.unlinkSync(no);n++;
  if(global.gc){gc();await new Promise(r=>setImmediate(r));gc();await new Promise(r=>setImmediate(r))}}
 console.log('done',part,n,((Date.now()-t0)/1000|0)+' s')})();
