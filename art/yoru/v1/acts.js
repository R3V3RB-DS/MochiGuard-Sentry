// What the cat does. u runs from 0 to d seconds, and every one ends where it began. r: pictures a second.
const {sin,cos,abs,TAU,A,g,op}=require('./rig.js');const {S,P,L,O,both,star,INK}=A;
const ez=x=>x<0?0:x>1?1:x*x*(3-2*x),on=(t,a,b,r=.25)=>ez((t-a)/r)*(1-ez((t-b+r)/r));
const wv=(u,p,f=0)=>sin((u/p+f)*TAU),blink=(u,...a)=>Math.max(0,...a.map(b=>1-abs(u-b)/.13));
const lids=(q,b)=>{q.lid=(q.lid===undefined?7:q.lid)+b*20;if(b>.55)q.shut=1;return q};
const plaster=(x,y,r,s=1)=>`<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">${S('M-15 -5.5H15Q20 -5.5 20 0Q20 5.5 15 5.5H-15Q-20 5.5 -20 0Q-20 -5.5 -15 -5.5Z','#ffd9b0',2.6)}${P('M-6 -5H6V5H-6Z','#fff3e2')}${[[-2.5,-2],[2.5,-2],[-2.5,2],[2.5,2]].map(p=>O(p[0],p[1],1,1,'#d99a6a')).join('')}</g>`;
const tuft=(x,y,r,s=1)=>`<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">${S('M-9 6L-7 -9L-1 0L4 -12L7 6Z',A.Y.fur,3)}</g>`;
const D=s=>g('scale(1.1364) translate(-32 -115.04)',s);   // drawn for the demo's screen of 240 by 320
const foam=(a,u,d)=>a.map(([x,y,q],i)=>O(x,y,q+1.6+.8*wv(u,d,i*.17),q+1.6+.8*wv(u,d,i*.17),INK)).join('')+a.map(([x,y,q],i)=>O(x,y,q+.8*wv(u,d,i*.17),q+.8*wv(u,d,i*.17),'#fff')+O(x+q*.25,y+q*.3,q*.6,q*.5,'#dff1ff')).join('');
const X={};const act=(k,d,r,f,o)=>{X[k]=Object.assign({k,d,r,f},o)};
act('idle',4,10,u=>lids({br:wv(u,2),tq:wv(u,2),hr:1.6*wv(u,4),lid:7},blink(u,2.9)));
act('look',4,10,u=>{const l=on(u,.4,1.7,.3),r=on(u,2,3.4,.3);return lids({br:wv(u,2),tq:wv(u,2),look:-7*l+7*r,hr:-5*l+6*r,hx:-3*l+3*r,eL:-6*l,eR:-6*r,lid:4,tilt:3},blink(u,1.85,3.7))});
act('happy',2,12,u=>{const h=abs(wv(u,2));return {y:-13*h,sy:1+.05*h-.05*(1-h),sx:1-.03*h+.03*(1-h),joy:1,mouth:'grin',tq:wv(u,.5),ty:11,hr:4*wv(u,2),br:0}});
act('eat',2,10,u=>({hy:9+4*wv(u,.4),mouth:wv(u,.4)>0?'oh':'calm',lid:9,tilt:1,tq:wv(u,1),ty:10,br:wv(u,2),face:1}));
act('play',3,12,u=>{const c=u%1.5,k=Math.max(0,1-abs(c<.75?c:c-1.5)/.24),x=c<.75?176-150*c/.75:26+150*(c-.75)/.75;return {raise:-26+k*52+.01,look:Math.max(-7,Math.min(7,(x-120)/12)),hr:(x-120)/14,hy:-3*k,hx:3*k,mouth:k>.4?'grin':'smirk',lid:3,tilt:1,eL:-5,eR:-5,ty:14,tq:wv(u,.75)}});
act('cheer',2,12,u=>{const h=abs(wv(u,2));return {r2:-14+12*wv(u,.5),r3:-14-12*wv(u,.5),y:-11*h,sy:1+.04*h,joy:1,mouth:'grin',tq:wv(u,.5),ty:9,hr:3*wv(u,1)}});
act('wave',2,10,u=>lids({raise:-8+18*wv(u,.5),mouth:'grin',lid:4,tilt:0,hr:5,tq:wv(u,1),ty:8,br:wv(u,2)},blink(u,1.5)));
act('alert',2,10,u=>{const l=on(u,.3,.9,.12),r=on(u,1.1,1.7,.12);return {lid:0,tilt:0,mouth:'oh',rx:16,ry:18,look:-7*l+7*r,hr:-3*l+3*r,eL:-9,eR:-9,hy:-4+wv(u,1),ty:2,tq:wv(u,1)}});
act('fight',1.6,15,u=>{const a=wv(u,1.6),l=Math.max(0,a),r=Math.max(0,-a);return {r2:-30+74*l,r3:-30+74*r,x:14*abs(a)-4,y:-7*abs(a),rot:5*a,hr:-4*a,lid:9,tilt:8,mouth:'grin',eL:16,eR:16,ty:16,tq:wv(u,.4),puff:.5}});
act('dizzy',2,10,u=>({sw:u*Math.PI,mouth:'ouch',hr:7*wv(u,2),hx:4*wv(u,2),hy:5,eL:20,eR:-6+5*wv(u,2),ty:3,tq:wv(u,2),hf:plaster(132,70,-28,.9),front:'',back:''}));
act('angry',1.6,10,u=>({lid:9,tilt:9,mouth:'hiss',face:1,hx:1.6*wv(u,.2),hy:3,eL:34,eR:34,ty:16,tq:wv(u,.4),puff:1,br:wv(u,.8)}));
act('sad',3,8,u=>lids({mouth:'sad',lid:6,tilt:-5,hy:5+wv(u,3),hr:3*wv(u,3),eL:20,eR:20,ty:3,tq:wv(u,3),br:wv(u,3)},blink(u,2.1)));
act('tired',3,8,u=>({shut:1,mouth:'calm',hy:8+4*wv(u,3),hr:6+2*wv(u,3),eL:12,eR:12,ty:2,tq:wv(u,3),br:wv(u,3)}));
act('dance',2,12,u=>{const a=wv(u,1);return {r2:-10+24*a,r3:-10-24*a,x:9*wv(u,2),rot:5*wv(u,2),y:-6*abs(wv(u,1)),hr:-8*wv(u,2),joy:u%1<.5?1:0,mouth:'grin',lid:4,ty:13,tq:a}});
act('scan',3,8,u=>({glow:1,lid:5,tilt:4,eL:-10+12*Math.max(0,wv(u,1.5)),eR:-10+12*Math.max(0,-wv(u,1.5)),look:6*wv(u,3),hr:3*wv(u,3),mouth:'calm',ty:4,tq:wv(u,1.5),br:wv(u,1.5)}));
act('hunt',2,10,u=>({glow:1,sy:.93,sx:1.03,hy:9+wv(u,1),hx:3*wv(u,2),lid:8,tilt:7,slit:7,rx:15.5,ry:16.5,look:5*wv(u,2),eL:6,eR:6,ty:9,tq:wv(u,.5),mouth:'smirk',x:2*wv(u,1)}));
// without clothes on
const bare={bare:1};
act('sleep',4,6,u=>({shut:1,mouth:'calm',hy:15+2.5*wv(u,4),hr:8,sy:.9+.012*wv(u,4),sx:1.05,eL:10,eR:10,ty:1,tq:wv(u,4),br:wv(u,4),
 hf:S('M52 58Q58 24 104 18Q150 14 164 52Q168 62 158 62Q150 50 140 50L146 58Q100 40 52 58Z','#5b6cff',3)+[[82,40],[108,32],[130,36]].map(a=>star(a[0],a[1],6,'#fff3a0')).join('')+O(162,64,8.5,8.5,'#fff',`stroke="${INK}" stroke-width="2.8"`)+S('M48 62Q100 38 150 62V72Q100 50 48 72Z','#fff',3),
 back:S('M-6 176Q-6 132 100 132Q206 132 206 176Q206 202 100 202Q-6 202 -6 176Z','#e8557f',3.4)+O(100,172,88,22,'#ffb0cc'),
 front:S('M-6 178Q40 196 100 196Q160 196 206 178Q206 204 100 204Q-6 204 -6 178Z','#ff8fb8',3.2)+[30,70,130,170].map(x=>O(x,195-abs(x-100)*.05,4,3,'#ffd0e2')).join(''),noshadow:1}),bare);
act('bath',5,8,u=>{const f=1,h=3*wv(u,1.25);return {joy:u<3?1:0,shut:u>=3&&u<4?1:0,lid:5,tilt:-1,mouth:u<3?'grin':'calm',hr:u>=3&&u<4?14*sin((u-3)*TAU*5):h,eL:u>=3&&u<4?16*sin((u-3)*TAU*5):0,eR:u>=3&&u<4?-16*sin((u-3)*TAU*5):0,hy:-abs(h)*.8,ty:3,tq:wv(u,2.5),noshadow:1,
 hf:g('translate(100 56) scale(.92) translate(-100 -56)',foam([[70,58,12],[90,48,15],[112,47,16],[132,57,12],[101,34,12]],u,2.5)),
 front:D(tub+foam([[24,202,9],[40,197,12],[58,200,10],[74,203,8],[166,203,8],[182,199,11],[200,196,13],[217,202,9]],u,2.5)+duck(42,182+2*wv(u,2.5),6*wv(u,2.5)))}},bare);
const tub=S('M46 270Q38 284 30 284Q26 278 34 266ZM194 270Q202 284 210 284Q214 278 206 266Z','#ffc45c',3)+S('M22 212H218Q214 276 178 276H62Q26 276 22 212Z','#fff',3.6)+P('M190 214H216Q212 274 178 274H150Q184 262 190 214Z','#d5e2f2')+P('M34 224Q38 256 56 264Q42 246 42 224Z','#eef6ff')+S('M14 202H226Q232 202 232 208Q232 214 226 214H14Q8 214 8 208Q8 202 14 202Z','#fff',3.4)+P('M12 208H228Q228 212 224 212H16Q12 212 12 208Z','#d5e2f2');
const duck=(x,y,q)=>g(`translate(${x} ${y}) rotate(${q})`,S('M-15 -2Q-17 11 0 11Q17 11 15 -7Q9 0 2 -3Q-6 -6 -15 -2Z','#ffd83c',2.4)+O(-6,-11,10.4,9.6,INK)+O(-6,-11,8.6,7.8,'#ffd83c')+S('M-14 -11L-22 -8L-13 -6Z','#ff8a3c',1.8)+O(-8,-13,1.7,1.9,INK));
const sick=O(58,114,10,5.5,'#ff7f9c','opacity=".75"')+O(142,114,10,5.5,'#ff7f9c','opacity=".75"')+S('M70 42Q100 30 130 42L132 60Q100 48 68 60Z','#d7f1ff',3)+L('M84 45V53M100 42V50M116 45V53',2,'#7fc4e8');
act('poorly',3,10,u=>({lid:13,tilt:-4,mouth:'wavy',hy:6+wv(u,3),hx:.9*wv(u,.3),hr:4+2*wv(u,3),eL:22,eR:22,ty:2,tq:wv(u,3),br:wv(u,1.5),hf:sick}),bare);
act('jab',4,10,u=>{const g1=u>2.4,ow=u>1.3&&u<1.9,jx=u<1.3?250-70*ez((u-.3)/.7)-7*ez((u-1.15)/.15):173+90*ez((u-1.8)/.4),pl=ez((u-1.3)/.4);
 return Object.assign(g1?{joy:1,mouth:'grin',y:-6*abs(sin((u-2.4)*6)),ty:9,tq:wv(u,1),front:plaster(140,152,-20,.8)}:{lid:ow?0:13,tilt:-4,shut:ow?1:0,mouth:ow?'ouch':'wavy',hy:ow?-4:5,hr:ow?-6:4,eL:ow?-6:22,eR:ow?-6:22,ty:2,hf:sick},
 u>.25&&u<2.25?{front:D(g(`translate(${jx} 236)`,L('M0 0H16',3)+L('M0 0H16',1.4,'#e8f6ff')+S('M16 -9H52V9H16Z','#e8f6ff',2.6)+P(`M18 -7H${50-30*pl}V7H18Z`,'#5ff0a8')+L(`M52 0H${74-20*pl}M${74-20*pl} -9V9M52 -13V13`,3.4))+(ow?star(172,236,14,'#fff'):''))}:{})},bare);
const mud=[[60,118,9,6],[136,70,10,7],[66,66,6,4],[124,122,7,4]].map(a=>O(...a,'#b98a4a')+O(a[0]+a[2],a[1]+4,2.6,2.4,'#b98a4a')).join(''),mud2=[[78,150,9,6],[126,164,8,5],[92,172,6,4]].map(a=>O(...a,'#b98a4a')).join('');
const stink=(u,d)=>[[26,58],[174,50],[14,96]].map(([x,y],i)=>op((.55+.4*wv(u,d,i/3)).toFixed(2),L(`M${x} ${y}q${-7+3*wv(u,d,i/3)} -8 0 -16q7 -8 0 -16`,3.4,'#a6b85a'))).join('');
const flies=(u,d)=>[0,1,2].map(i=>{const q=(u/d+i/3)*TAU;return O(100+cos(q)*82,70+sin(q*2)*26,3,3,INK)+O(98+cos(q)*82,67.5+sin(q*2)*26,3.4,2,'#c9c4ff')}).join('');
act('dirty',3,8,u=>lids({lid:9,tilt:-2,mouth:'wavy',hy:3+wv(u,3),hr:3*wv(u,3),eL:14,eR:14,ty:4,tq:wv(u,1.5),br:wv(u,3),hf:mud,under:mud2,front:stink(u,3)+flies(u,3)},blink(u,2.2)),bare);
act('sulk',1.6,10,u=>({lid:9,tilt:9,mouth:'hiss',hx:1.5*wv(u,.2),hy:4,eL:34,eR:34,ty:16,tq:wv(u,.4),puff:1,br:wv(u,.8),hf:mud,under:mud2,front:stink(u,1.6)+flies(u,1.6)}),bare);
act('yawn',3,10,u=>{const k=on(u,.5,2.3,.4);return {shut:k>.4||u>2.3&&u<2.6?1:0,mouth:k>.4?'yawn':'calm',hy:-6*k+2,hr:-7*k,eL:22*k,eR:22*k,sy:1+.06*k,sx:1-.03*k,ty:3+9*k,tq:wv(u,1.5),lid:12}},bare);
act('groom',3,10,u=>{const k=on(u,.3,2.8,.3);return {raise:-36+26*k+10*k*wv(u,.5)+.01,shut:k>.5?1:0,hr:13*k,hx:9*k,hy:4*k+2*k*wv(u,.5,.25),mouth:'calm',eR:14*k,ty:6,tq:wv(u,1.5),lid:9}},bare);
act('sneeze',2.4,10,u=>{const w=ez(u/.9)*(u<1?1:0),b=on(u,1,1.6,.12);return {shut:w>.4||b>.2?1:0,mouth:b>.2?'hiss':w>.3?'oh':'calm',hy:-7*w+9*b,hr:-6*w+3*b,eL:-8*w+26*b,eR:-8*w+26*b,sy:1+.05*w-.06*b,ty:4+10*b,tq:wv(u,.8),lid:8,front:b>.05?[0,1,2,3,4,5].map(i=>{const a=-.5+i*.62,r=(u-1)*90;return op((1-(u-1)/.6).toFixed(2),O(100+cos(a+.3)*r,126+sin(a)*r*.6,4,3.4,'#d9f7ff'))}).join(''):''}},bare);
module.exports={X,ez,on,wv,blink,plaster,foam,D,tuft,sick};
require('./acts2.js');
if(process.env.DOG)require('./dogworld.js').acts(X,wv);
