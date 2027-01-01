// Clothes for dogs. Each breed has a shape of its own, so clothes drawn for every one of them would need a card of 20 GB. Here the clothes
// are a clip of their own that goes on top of any dog: everything of the dog that hides them is cut out. CUT holds a few builds,
// and a dog wears those nearest to its own. The board moves them down by the height its head is lower (hd in rig2.js).
const {A,G,Y,wear,F,g}=require('./rig.js');const {light,ruff,eyes}=require('./rig2.js');const DOG=A.DOG;const {S,P,L,O,both,cel,HEADS,BODY,raised}=A;
const CUT=[{hw:.9,hh:.99,bw:.9,head:'slim'},{hw:1.04,hh:.98,bw:1.04}];
const cutOf=d=>(d.hw||1)<.95?0:1;
const sil=(s,c)=>s.replace(/(fill|stroke)="(?!none|url)[^"]*"/g,`$1="${c}"`).replace(/fill-opacity="[^"]*"/g,'').replace(/<g opacity="[^"]*">/g,'<g>').replace(/ opacity="[^"]*"/g,'');
// k: the colour of everything that isn't clothes. c: colours the clothes take from the dog, scarf and mane.
function dress(fit,stage,cut,q0,k,c){
 const q=Object.assign({hx:0,hy:0,hr:0,br:0,back:'',front:'',hf:'',raise:0,r2:0,puff:0,x:0,y:0,rot:0,sx:1,sy:1,under:''},q0),B=CUT[cut];
 wear({n:'',wear:1,dog:1,fur:k,belly:k,paw:k,muzzle:k,inear:k,nose:k,eye:[k,k],tail:[k,c.mane,k],scarf:c.scarf,collar:c.collar,tag:c.tag,sh:'rgba(10,3,45,.3)',mark:''});
 for(const i of Object.keys(G))delete G[i];if(q.raise)G.raise=q.raise;if(q.r2)G.r2=1;
 const {o}=F[fit](),D=s=>sil(s,k),kit=stage==0,yng=stage==1,leg=stage==3;
 const hs=kit?1.24:yng?1.02:1,bs=kit?.68:yng?.94:1,bw=(yng?.84:1)*B.bw,stand=o.stand,hd=(1-bs)*50;
 const pawL=cel('M66 182C64 168 72 162 82 162C92 162 96 170 95 184C86 188 74 188 66 182Z',k,'',3),pawR=g('translate(200 0) scale(-1 1)',pawL);
 const body=D(cel(BODY,k))+(o.body||'')+(leg&&!stand?ruff(c.mane,light(c.mane,.5)):'')+D(q.r2?'':q.raise?pawL:pawL+pawR);
 const bt=`translate(100 184) scale(${(bs*bw*(1+q.br*.006+q.puff*.07)).toFixed(4)} ${(bs*(1+q.br*.014)).toFixed(4)}) translate(-100 -184)`;
 const holes=o.under?both(O(74,95,18.5,18,'#000')):'';const id='um'+(dress.n=(dress.n||0)+1);
 const head=(o.preEar||'')+D(cel(DOG.HEAD[B.head]||HEADS.round,k))+(o.under?`<mask id="${id}"><rect x="0" y="0" width="200" height="200" fill="#fff"/>${holes}</mask><g mask="url(#${id})">${o.under}</g>`:'')
  +(o.front||'')+(leg&&o.crest!==0?S('M100 40L108 54L100 74L92 54Z','#fff6c8',2.4)+P('M100 44L105 54L100 69Z','#ffc93c')+both(P('M76 50L81 58L76 68L71 58Z','#ffd86b')):'')+D(q.hf);
 const ht=`translate(${q.hx.toFixed(2)} ${(q.br*1.2+q.hy+hd).toFixed(2)}) rotate(${q.hr.toFixed(2)} 100 130) translate(100 130) scale(${((kit?1.16:hs)*B.hw).toFixed(4)} ${(hs*B.hh).toFixed(4)}) translate(-100 -130)`;
 const one=(ang)=>{const a=raised(stand?G.arm:null,ang);return stand?a:D(a)};
 const arm=(ang,m)=>g(`translate(0 ${hd})`+(m?' translate(200 0) scale(-1 1)':''),kit?g('translate(100 150) scale(.74) translate(-100 -150)'+(bs<1?' translate(-8 10)':''),one(ang)):one(ang));
 let up='';if(q.r2)up=arm(q.r2,0)+arm(q.r3===undefined?q.r2:q.r3,1);else if(q.raise)up=arm(q.raise,0);
 const beh=o.behind?g(`translate(${(q.hx*.4).toFixed(2)} ${(q.br*.8+hd*.8).toFixed(2)}) translate(0 130) scale(1 .93) translate(0 -130)`,o.behind):'',lo=hd,piv=(q.piv||184)+lo;
 return g(`translate(${q.x.toFixed(2)} ${q.y.toFixed(2)}) rotate(${q.rot.toFixed(2)} 100 ${piv}) translate(100 ${184+lo}) scale(${q.sx.toFixed(3)} ${q.sy.toFixed(3)}) translate(-100 ${-184-lo})`,
  beh+g(bt,body)+D(q.under)+g(ht,head)+up)+D(q.front)}
// How far down the clothes go on that dog, in pictures of that stage, before they are made smaller. bs: see rig2.js
const drop=(d,stage)=>{const bs=stage==0?.68:stage==1?.94:1;return (1-bs*(d.bh||1))*50-(1-bs)*50};
module.exports={CUT,cutOf,dress,drop};
