// Draws the clips of the memory card, frame by frame. Used by firmware/tools/make_pack.py.
//   PACK=1 node pack.js OUTPUT_FOLDER [part parts]
const fs=require('fs'),D=require('./demo.js');const {Q,CSS,css,soft,themeHome,YO,blink,home,hearts,bubble}=D;
const FPS=15,sin=Math.sin;
const scene=t=>{const s=Q.find(s=>s.t==t);if(!s)throw Error('no scene '+t);return s};
const C=[];const own=(id,name,d,f,css='base')=>C.push({id,name,d,css,f});
const from=(id,name,t,d)=>{const s=scene(t);own(id,name,d||s.d,s.f,s.css)};
// Turning times fit the length exactly, so the picture runs on without a jump.
const calm=u=>{const b=Math.max(0,1-Math.abs(u-1.3)/.13,1-Math.abs(u-3.9)/.13);return {lid:7+b*20,shut:b>.6?1:0,bz:2.5,tz:2.5,look:u>2&&u<2.9?-6:0}};
own('idle','On guard',5,u=>home({cat:YO(u,calm(u))}));
own('happy','Happy',3,u=>home({cat:YO(u,{joy:1,mouth:'grin',hy:-Math.abs(sin(u*Math.PI*2))*4,ty:9,tz:1,bz:1.5}),over:hearts(u)}));
from('feed','Feeding','Feed it');
from('bath','Bath time','Bath time');
from('play','Playing','Play with it');
from('poorly','Injection','Poorly? Give an injection');
{const s=scene('Then Yoru fights it off');own('fight','Fighting a hacker',s.d,u=>s.f(u).replace('class=say style="top:252px"','class=say style="top:226px"'))}
from('nap','Taking a nap','Tired, but still on guard');
from('angry','Refusing to guard','...and it stops guarding');
for(const k of ['cyber','blossom','sea','carib','grave','gamer'])own('t-'+k,require('./themes2.js').T[k].n,5,u=>themeHome(k,u,{quiet:1,bz:2.5,tz:2.5}),'base@'+k);
(async()=>{const out=process.argv[2],part=+process.argv[3]||0,parts=+process.argv[4]||1;fs.mkdirSync(out,{recursive:true});
 fs.writeFileSync(out+'/clips.json',JSON.stringify(C.map(c=>({id:c.id,name:c.name,fps:FPS,frames:Math.round(c.d*FPS)}))));
 const b=await require('playwright').chromium.launch(),p=await b.newPage({viewport:{width:240,height:320}});
 await p.setContent(`<meta charset=utf8><style>${css}</style><style id=c></style><style>body{margin:0!important;width:240px!important;height:320px;background:#141033!important;overflow:hidden;font-family:Nunito;color:#e9ecf5}.scr{zoom:1!important}</style>${soft}<div style="font:600 10px Fredoka">a</div><div style="font:700 10px Nunito">a</div><div id=r style="position:absolute;left:0;top:0;width:240px;height:320px"></div>`);
 await p.evaluate(()=>document.fonts.ready);
 for(let k=part;k<C.length;k+=parts){const c=C[k];await p.evaluate(c=>{document.getElementById('c').textContent=c},CSS[c.css]);
  for(let i=0;i<Math.round(c.d*FPS);i++){D.reset();const h=c.f(i/FPS);await p.evaluate(h=>{document.getElementById('r').innerHTML=h},h);
   await p.screenshot({path:`${out}/${c.id}_${String(i).padStart(3,'0')}.png`,clip:{x:0,y:34,width:240,height:252}})}}
 await b.close()})();
