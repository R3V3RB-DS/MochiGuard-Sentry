// Draws the puppet. fit: an outfit from fits.js. stage: 0 kitten, 1 young, 2 grown, 3 legendary. q: the pose. Each stage has a build of its own.
const {A,G,Y,COATS,wear,F,g,op,sin,cos,abs,TAU}=require('./rig.js');
const DOG=A.DOG;const {INK,S,P,L,O,both,cel,star,NOSE,MOUTH,whisk,EARS,HEADS,BODY,raised,eye,shine}=A;
const swirl=(x,r)=>{let d='';for(let i=0;i<=40;i++){const q=i/40*TAU*2.2+r,m=i/40*12;d+=(i?'L':'M')+(x+cos(q)*m).toFixed(1)+' '+(96+sin(q)*m).toFixed(1)}return O(x,96,15,15.5,'#fff')+L(d,3)+`<ellipse cx="${x}" cy="96" rx="15" ry="15.5" fill="none" stroke="${INK}" stroke-width="3.6"/>`};
const eyes=(o)=>{const f=Y.lid||Y.fur;return eye(Y.eye,f,o)+`<g transform="translate(200 0) scale(-1 1)">${eye(Y.eye,f,Object.assign({},o,{look:-(o.look||0)}))}</g>`+shine(74,o)+shine(126,o)};
const KEAR=['M40 84C27 66 30 47 43 41C58 43 73 52 82 64Z','M46 73C38 63 39 54 46 50C55 52 64 58 70 65Z'];          // a kitten: small, round and wide apart
const YEAR=['M45 82C36 50 36 24 46 4C66 16 82 36 90 57Z','M53 68C47 46 48 32 53 19C65 30 73 42 78 56Z'];                // a young cat hasn't grown into its ears yet
const LEAR=['M44 82C32 52 30 26 38 2C62 14 82 34 90 57Z','M52 68C44 47 43 32 47 18C62 28 73 42 78 56Z'];
const light=(c,k)=>{const n=parseInt(c.slice(1),16),f=v=>Math.round(v+(255-v)*k);return '#'+((1<<24)+(f(n>>16)<<16)+(f(n>>8&255)<<8)+f(n&255)).toString(16).slice(1)};
const fluff=(c,w=3)=>S('M100 34Q92 32 88 22Q94 27 97 26Q95 18 99 10Q102 19 102 25Q107 22 113 23Q110 32 100 34Z',c,w);
const fringe=(c)=>cel('M70 58Q74 34 104 32Q134 32 140 54Q128 48 122 50Q126 58 122 66Q114 52 100 54Q104 62 98 70Q90 56 70 58Z',c,P('M112 28H146V72H116Z','rgba(20,5,60,.22)'),3);
const ruff=(c,c2)=>S('M52 126Q56 146 66 148Q66 160 78 160Q82 172 92 168Q98 180 108 168Q118 172 122 160Q134 160 134 148Q144 146 148 126Q100 146 52 126Z',c,3)+P('M66 134Q100 148 134 134Q126 152 112 154Q100 164 88 154Q74 152 66 134Z',c2);
function draw(fit,stage,q0){
 const q=Object.assign({lid:7,tilt:4,shut:0,joy:0,look:0,eL:0,eR:0,ty:5,tq:0,hx:0,hy:0,hr:0,br:0,back:'',front:'',hf:'',raise:0,r2:0,puff:0,x:0,y:0,rot:0,sx:1,sy:1,under:''},q0);
 for(const k of Object.keys(G))delete G[k];
 if(q.raise)G.raise=q.raise;if(q.r2)G.r2=1;
 const {o,c}=F[fit]();const Y0=c.fur&&Y.n=='Yoru'?Object.assign({},Y):null;if(Y0)Object.assign(Y,c);
  const kit=stage==0,yng=stage==1,leg=stage==3,K0=kit?{fur:Y.fur,belly:Y.belly}:null;
  if(kit){Y.fur=light(Y.fur,.12);Y.belly=light(Y.belly,.2)}
  const hs=kit?1.24:yng?1.02:1,bs=kit?.68:yng?.94:1,bw=(yng?.84:1)*(Y.bw||1),bh=Y.bh||1,ts=kit?.44:yng?.94:1;
 // tail
 let tl=o.tail||A.SITC();
 tl=g(`translate(130 182) rotate(${(q.ty*q.tq).toFixed(2)}) scale(${(ts*(1+q.puff*.18)).toFixed(3)}) translate(-130 -182)`,tl);
 const pawL=cel('M66 182C64 168 72 162 82 162C92 162 96 170 95 184C86 188 74 188 66 182Z',Y.paw,P('M60 178H100V192H60Z',Y.sh),3)+L('M77 180V185M85 180V185',2);
 const pawR=`<g transform="translate(200 0) scale(-1 1)">${pawL}</g>`;
 const legs=both(cel('M76 160C72 170 68 176 68 183C74 188 92 188 97 183L98 160Z',Y.paw,P('M60 178H100V192H60Z',Y.sh),3)+L('M78 181V185M86 181V185',2))
  +cel('M74 126C64 144 66 160 72 170C86 176 114 176 128 170C134 160 136 144 126 126Z',Y.fur,P('M60 122H140V142Q100 152 60 142Z',Y.sh)+O(100,162,18,18,Y.belly));
 const sit=cel(BODY,Y.fur,(Y.bm||'')+P('M56 122H146V146Q100 156 56 146Z',Y.sh)+O(100,170,24,26,Y.belly)+P('M132 126Q138 160 130 190H160V120Z',Y.sh));
 const stand=o.stand;
 let body=(stand?legs:sit)+(kit&&!stand?O(100,150,20,15,Y.belly):'')+(o.body||'')+(leg&&!stand?ruff(Y.tail[1],light(Y.tail[1],.5)):'')+(stand?'':q.r2?'':q.raise?pawL:pawL+pawR);
 let armS=o.arms||'';  // arms() saw G when the outfit was made
 const kx=(bs*bw*(1+q.br*.006+q.puff*.07)).toFixed(4),ky=(bs*bh*(1+q.br*.014)).toFixed(4);
 const bt=`translate(100 184) scale(${kx} ${ky}) translate(-100 -184)`;
 const e=o.ears?EARS[o.ears]:kit?KEAR:yng?YEAR:leg?LEAR:EARS.normal,ear=Y.dog?DOG.ear(stage):cel(e[0],Y.ear||Y.fur,P(e[1],Y.inear)+(o.eartip||''));
 const ears=o.noears?'':g(`rotate(${-q.eL} 62 70)`,ear)+`<g transform="translate(200 0) scale(-1 1) rotate(${-q.eR} 62 70)">${ear}</g>`;
 const mark=o.mark===''?(Y.n=='Yoru'?'':Y.mark):o.mark&&Y.n=='Yoru'?o.mark:Y.mark;
 const lidc=Y.lid||Y.fur;
 const closed=(q.shut||q.joy)?both(O(74,95,kit?23:21,kit?24:20,lidc)+(q.joy?L('M60 100Q73 82 86 100',4.5):L('M59 97Q73 108 87 97',4.5))):'';
 const sw=q.sw===undefined?'':both(O(74,93,21,20,lidc))+swirl(73,q.sw)+swirl(127,-q.sw);
 const ex=o.eye||{};
 const eo={lid:q.lid,tilt:q.tilt,look:q.look,rx:(q.rx||ex.rx||14)+(kit?4.6:yng?1:0),ry:(q.ry||ex.ry||15)+(kit?5:yng?1:0),slit:q.slit||(kit?8.5:Y.dog?8:4)};
 if(kit){eo.lid=Math.max(0,eo.lid-9);eo.tilt=eo.tilt>7?3:Math.min(-5,eo.tilt-8)}else if(yng){eo.lid+=2;eo.tilt-=2}
 if(Y.dog){if(!Y.fierce&&q.tilt==4&&!kit){eo.tilt-=3.5;eo.lid-=2}eo.rx+=Y.big||0;eo.ry+=Y.big||0}
 const mouth=q.mouth||(kit&&(o.mouth||'smirk')=='smirk'?'calm':o.mouth)||'smirk';
 const flop=Y.dog&&DOG.LOW[Y.ears];
 const head=(o.preEar||'')+(flop?'':ears)+cel(Y.dog&&DOG.HEAD[Y.head]||HEADS[o.head||'round'],Y.fur,(kit&&mark?g('translate(100 60) scale(.72) translate(-100 -60)',mark):mark||'')+P('M26 110Q100 152 174 110V142H26Z',Y.sh)+O(74,60,15,5,'#fff','opacity=".28" transform="rotate(-18 74 60)"'))
  +(Y.dog?DOG.brows():'')+(flop?ears:'')+(Y.topk&&!o.noears?DOG.top(stage):'')+(Y.dog&&!o.noears&&!o.hair?DOG.extra():'')+(Y.dog&&!o.noface?DOG.muzzle():'')+(o.under||'')+(q.glow?both(O(73,96,24,23,Y.eye[1],'opacity=".35"')):'')+eyes(eo)+(kit&&!q.shut&&!q.joy&&q.sw===undefined?O(69,89,6,7,'#fff')+O(121,89,6,7,'#fff')+O(80,107,3,3,'#fff')+O(132,107,3,3,'#fff'):'')+closed+sw
  +(o.noface&&!q.face?'':(Y.dog?DOG.NOSE(Y.nose)+DOG.mouth(mouth):NOSE(Y.nose)+(MOUTH[mouth]||MOUTH.calm)())+(kit||Y.n=='Goma'||Y.n=='Sakura'?both(O(54,115,7,3.6,'#ff8fb8','opacity=".6"')):''))
  +(o.nowhisk||Y.dog?'':whisk(Y.whisk||'#cdbfff'))+(yng&&!o.noears&&!o.hair&&!Y.dog?fringe(Y.tail[1]=='#ffffff'?Y.eye[0]:Y.tail[1]):'')+(o.front||'')+(kit&&!o.noears&&!o.hair&&!Y.topk?g('translate(0 13)',fluff(Y.fur)+P('M89 34H111V40H89Z',Y.fur)):'')+(leg&&o.crest!==0?S('M100 40L108 54L100 74L92 54Z','#fff6c8',2.4)+P('M100 44L105 54L100 69Z','#ffc93c')+both(P('M76 50L81 58L76 68L71 58Z','#ffd86b')):'')+q.hf;
 const hd=(1-bs*bh)*50;  // a smaller body, so the head sits lower
 const ht=`translate(${(q.hx).toFixed(2)} ${(q.br*1.2+q.hy+hd).toFixed(2)}) rotate(${q.hr.toFixed(2)} 100 130) translate(100 130) scale(${((kit?1.16:hs)*(Y.hw||1)).toFixed(4)} ${(hs*(Y.hh||1)).toFixed(4)}) translate(-100 -130)`;
 const arm=(ang,m)=>g(`translate(0 ${q.lay?hd:hd*.6})`+(m?' translate(200 0) scale(-1 1)':''),kit?g('translate(100 150) scale(.74) translate(-100 -150)'+(bs<1?' translate(-8 10)':''),raised(stand?G.arm:null,ang)):raised(stand?G.arm:null,ang));
 let up='';if(q.r2)up=arm(q.r2,0)+arm(q.r3===undefined?q.r2:q.r3,1);else if(q.raise)up=arm(q.raise,0);
 const beh=o.behind?g(`translate(${(q.hx*.4).toFixed(2)} ${(q.br*.8+hd*.8).toFixed(2)})`,o.behind):'';
 const lo=q.lay?hd:0,piv=(q.piv||184)+lo;const s=(q.noshadow?'':O(100+q.x*.6,186,52*bs*(1-Math.min(.5,-q.y/90)),7*bs,'#000','opacity=".3"'))+q.back
  +g(`translate(${q.x.toFixed(2)} ${q.y.toFixed(2)}) rotate(${q.rot.toFixed(2)} 100 ${piv}) translate(100 ${184+lo}) scale(${q.sx.toFixed(3)} ${q.sy.toFixed(3)}) translate(-100 ${-184-lo})`,
   beh+tl+g(bt,body+armS)+q.under+g(ht,head)+up)+q.front;
 if(K0)Object.assign(Y,K0);if(Y0)Object.assign(Y,Y0);
 return s}
// The box of one picture is 240 by 252. The feet stand on row 243.
const SCALE=[.74,.85,.93,.93];
const put=(stage,s)=>g(`translate(${(120-100*SCALE[stage]).toFixed(2)} ${(243-186*SCALE[stage]).toFixed(2)}) scale(${SCALE[stage]})`,s);
module.exports={light,ruff,eyes,draw,put,SCALE,swirl};
