// Draws the puppet. fit: an outfit from fits.js. stage: 0 kitten, 1 young, 2 grown. q: the pose.
const {A,G,Y,COATS,wear,F,g,op,sin,cos,abs,TAU}=require('./rig.js');
const {INK,S,P,L,O,both,cel,star,NOSE,MOUTH,whisk,EARS,HEADS,BODY,raised,eye,shine}=A;
const swirl=(x,r)=>{let d='';for(let i=0;i<=40;i++){const q=i/40*TAU*2.2+r,m=i/40*12;d+=(i?'L':'M')+(x+cos(q)*m).toFixed(1)+' '+(96+sin(q)*m).toFixed(1)}return O(x,96,15,15.5,'#fff')+L(d,3)+`<ellipse cx="${x}" cy="96" rx="15" ry="15.5" fill="none" stroke="${INK}" stroke-width="3.6"/>`};
const eyes=(o)=>{const f=Y.lid||Y.fur;return eye(Y.eye,f,o)+`<g transform="translate(200 0) scale(-1 1)">${eye(Y.eye,f,Object.assign({},o,{look:-(o.look||0)}))}</g>`+shine(74,o)+shine(126,o)};
const HEAD={},BODYK={};
function draw(fit,stage,q0){
 const q=Object.assign({lid:7,tilt:4,shut:0,joy:0,look:0,eL:0,eR:0,ty:5,tq:0,hx:0,hy:0,hr:0,br:0,back:'',front:'',hf:'',raise:0,r2:0,puff:0,x:0,y:0,rot:0,sx:1,sy:1,under:''},q0);
 for(const k of Object.keys(G))delete G[k];
 if(q.raise)G.raise=q.raise;if(q.r2)G.r2=1;
 const {o,c}=F[fit]();const Y0=c.fur&&Y.n=='Yoru'?Object.assign({},Y):null;if(Y0)Object.assign(Y,c);
 const kit=stage==0,yng=stage==1;
 const hs=kit?1.1:yng?1.04:1,bs=kit?.8:yng?.9:1,ts=kit?.62:yng?.82:1;
 // tail
 let tl=o.tail||A.SITC();
 tl=g(`translate(130 182) rotate(${(q.ty*q.tq).toFixed(2)}) scale(${(ts*(1+q.puff*.18)).toFixed(3)}) translate(-130 -182)`,tl);
 const pawL=cel('M66 182C64 168 72 162 82 162C92 162 96 170 95 184C86 188 74 188 66 182Z',Y.paw,P('M60 178H100V192H60Z',Y.sh),3)+L('M77 180V185M85 180V185',2);
 const pawR=`<g transform="translate(200 0) scale(-1 1)">${pawL}</g>`;
 const legs=both(cel('M76 160C72 170 68 176 68 183C74 188 92 188 97 183L98 160Z',Y.paw,P('M60 178H100V192H60Z',Y.sh),3)+L('M78 181V185M86 181V185',2))
  +cel('M74 126C64 144 66 160 72 170C86 176 114 176 128 170C134 160 136 144 126 126Z',Y.fur,P('M60 122H140V142Q100 152 60 142Z',Y.sh)+O(100,162,18,18,Y.belly));
 const sit=cel(BODY,Y.fur,(Y.bm||'')+P('M56 122H146V146Q100 156 56 146Z',Y.sh)+O(100,170,24,26,Y.belly)+P('M132 126Q138 160 130 190H160V120Z',Y.sh));
 const stand=o.stand;
 let body=(stand?legs:sit)+(o.body||'')+(stand?'':q.r2?'':q.raise?pawL:pawL+pawR);
 let armS=o.arms||'';  // arms() saw G when the outfit was made
 const kx=(bs*(1+q.br*.006+q.puff*.07)).toFixed(4),ky=(bs*(1+q.br*.014)).toFixed(4);
 const bt=`translate(100 184) scale(${kx} ${ky}) translate(-100 -184)`;
 const e=EARS[o.ears||'normal'],ear=cel(e[0],Y.ear||Y.fur,P(e[1],Y.inear)+(o.eartip||''));
 const ears=o.noears?'':g(`rotate(${-q.eL} 62 70)`,ear)+`<g transform="translate(200 0) scale(-1 1) rotate(${-q.eR} 62 70)">${ear}</g>`;
 const mark=o.mark===''?(Y.n=='Yoru'?'':Y.mark):o.mark&&Y.n=='Yoru'?o.mark:Y.mark;
 const lidc=Y.lid||Y.fur;
 const closed=(q.shut||q.joy)?both(O(74,95,21,20,lidc)+(q.joy?L('M60 100Q73 82 86 100',4.5):L('M59 97Q73 108 87 97',4.5))):'';
 const sw=q.sw===undefined?'':both(O(74,93,21,20,lidc))+swirl(73,q.sw)+swirl(127,-q.sw);
 const ex=o.eye||{};
 const eo={lid:q.lid,tilt:q.tilt,look:q.look,rx:(q.rx||ex.rx||14)+(kit?2.4:yng?1:0),ry:(q.ry||ex.ry||15)+(kit?3:yng?1:0),slit:q.slit||(kit?6:4)};
 if(kit){eo.lid=Math.max(0,eo.lid-6);eo.tilt=Math.min(eo.tilt,eo.tilt-3)}else if(yng){eo.lid=Math.max(0,eo.lid-3);eo.tilt-=1}
 const mouth=q.mouth||(kit&&(o.mouth||'smirk')=='smirk'?'calm':o.mouth)||'smirk';
 const head=(o.preEar||'')+ears+cel(HEADS[o.head||'round'],Y.fur,(mark||'')+P('M26 110Q100 152 174 110V142H26Z',Y.sh)+O(74,60,15,5,'#fff','opacity=".28" transform="rotate(-18 74 60)"'))
  +(o.under||'')+(q.glow?both(O(73,96,24,23,Y.eye[1],'opacity=".35"')):'')+eyes(eo)+closed+sw
  +(o.noface&&!q.face?'':NOSE(Y.nose)+(MOUTH[mouth]||MOUTH.calm)()+(kit||Y.n=='Goma'||Y.n=='Sakura'?both(O(54,115,7,3.6,'#ff8fb8','opacity=".6"')):''))
  +(o.nowhisk?'':whisk(Y.whisk||'#cdbfff'))+(o.front||'')+(kit&&o.stand===undefined&&0?'':'')+q.hf;
 const hd=(1-bs)*50;  // a smaller body, so the head sits lower
 const ht=`translate(${(q.hx).toFixed(2)} ${(q.br*1.2+q.hy+hd).toFixed(2)}) rotate(${q.hr.toFixed(2)} 100 130) translate(100 130) scale(${hs}) translate(-100 -130)`;
 const arm=(ang,m)=>g(`translate(0 ${hd*.6})`+(m?' translate(200 0) scale(-1 1)':''),raised(stand?G.arm:null,ang));
 let up='';if(q.r2)up=arm(q.r2,0)+arm(q.r3===undefined?q.r2:q.r3,1);else if(q.raise)up=arm(q.raise,0);
 const beh=o.behind?g(`translate(${(q.hx*.4).toFixed(2)} ${(q.br*.8+hd*.8).toFixed(2)})`,o.behind):'';
 const s=(q.noshadow?'':O(100+q.x*.6,186,52*bs*(1-Math.min(.5,-q.y/90)),7*bs,'#000','opacity=".3"'))+q.back
  +g(`translate(${q.x.toFixed(2)} ${q.y.toFixed(2)}) rotate(${q.rot.toFixed(2)} 100 184) translate(100 184) scale(${q.sx.toFixed(3)} ${q.sy.toFixed(3)}) translate(-100 -184)`,
   beh+tl+g(bt,body+armS)+q.under+g(ht,head)+up)+q.front;
 if(Y0)Object.assign(Y,Y0);
 return s}
// The box of one picture is 240 by 252. The feet stand on row 243.
const SCALE=[.62,.78,.93];
const put=(stage,s)=>g(`translate(${(120-100*SCALE[stage]).toFixed(2)} ${(243-186*SCALE[stage]).toFixed(2)}) scale(${SCALE[stage]})`,s);
module.exports={draw,put,SCALE,swirl};
