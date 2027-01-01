// What is different in the dog's world: food, toys, a kennel, and what hangs on the walls. Used when DOG=1. The names stay those of the
// cat's things, because both versions share their numbers.
const {A,g,op,sin,cos,abs,TAU}=require('./rig.js');const {S,P,L,O,OI,both,star,INK}=A;
const bone=(x,y,s,r=0,c='#fff6e4')=>g(`translate(${x} ${y}) rotate(${r}) scale(${s})`,S('M-20 -5H20C18 -16 32 -18 33 -8C42 -8 42 8 33 8C32 18 18 16 20 5H-20C-18 16 -32 18 -33 8C-42 8 -42 -8 -33 -8C-32 -18 -18 -16 -20 -5Z',c,3/s)+P('M-20 1H20V5H-20ZM22 9Q30 14 33 8Q40 6 39 0Q36 4 31 4Q26 10 22 9Z','rgba(120,70,30,.22)'));
const kennel=(x,y)=>S(`M${x-26} ${y-44}H${x+26}V${y}H${x-26}Z`,'#c9854a',2.6)+[14,28].map(i=>L(`M${x-26} ${y-44+i}H${x+26}`,1.6,'#8f5a2c')).join('')+S(`M${x-15} ${y}V${y-20}Q${x-15} ${y-35} ${x} ${y-35}Q${x+15} ${y-35} ${x+15} ${y-20}V${y}Z`,'#3a2036',2.4)+S(`M${x-33} ${y-42}L${x} ${y-72}L${x+33} ${y-42}L${x+28} ${y-37}L${x} ${y-61}L${x-28} ${y-37}Z`,'#e8503f',2.6)+bone(x,y-46,.3);
const swap=s=>s.replace('M-9 -4L-10 -14L-3 -9M9 -4L10 -14L3 -9','M-7 -7Q-15 -12 -14 1M7 -7Q15 -12 14 1M-7 -7Q0 -11 7 -7').replace('>YORU<','>WOOF<').replace('>CATS ONLY<','>DOGS ONLY<').replace('>MEOW<','>WOOF<');
const SAY={carib:'Sun, sea, sausages.',moon:'One small step for a dog.',treehouse:'No squirrels allowed.',skate:'Four paws, one board.',desert:'So much sand to dig.',balloons:'Up, up and a-woof.',farm:'Hello, sheep!',icecave:'My nose is frozen.',sushi:'Just sniffing. Honest.',dojo:'I sniff in silence.',falls:'Can I jump in?',sunflower:'So much to sniff!',sea:'Bubbles! Chase them!',dino:'Big lizard. Big bones.',plane:'Head out of the window? No?',car:'Window down, ears out!',autumn:'Leaves! Jump in!',gamer:'One more round. Woof.'};
function scenes(T){for(const k of ['cyber','football','treehouse','skate']){const f=T[k].bg;T[k].bg=u=>swap(f(u))}for(const k in SAY)if(!T[k])throw new Error(k);else T[k].say=SAY[k]}
function things(X,FOODS,TOYS,h){
 const {plate,bowl,toy,wv,crumbs}=h;
 FOODS.fish=['Juicy bone',()=>plate(bone(100,176,1)+O(92,176,13,11,INK)+O(92,176,10.4,8.6,'#d9553f')+O(88,173,4,3,'#ff9a80')),['#fff6e4','#d9553f']];
 FOODS.sushi=['Sausages',()=>plate([[78,178,-12],[102,172,6],[124,179,18]].map(([x,y,r])=>g(`translate(${x} ${y}) rotate(${r})`,S('M-15 -7Q-20 0 -15 7Q0 12 15 7Q20 0 15 -7Q0 -12 -15 -7Z','#d9653f',2.6)+L('M-8 -6L-4 2M0 -7L4 1M8 -6L12 1',2,'#8f3420'))).join('')),['#d9653f','#ffb08a']];
 FOODS.milk=['Dog biscuits',()=>bowl('#5f9fe8',bone(84,166,.5,-24,'#e8b06c')+bone(116,166,.5,20,'#d99a52')+bone(100,160,.55,4,'#f0c080')),['#e8b06c','#f0c080']];
 TOYS.ball=['Tennis ball',u=>g(`rotate(${u*480})`,OI(0,0,15,15,'#c9f23f',2.8)+L('M-11 -10Q-2 0 -11 10M11 -10Q2 0 11 10',2.6,'#fff'))];
 TOYS.yarn=['Rope toy',u=>g(`rotate(${u*300})`,L('M-22 0Q-11 -7 0 0T22 0',13)+L('M-22 0Q-11 -7 0 0T22 0',8,'#ff7a5c')+L('M-16 -6L-11 2M-6 -5L-1 4M5 -3L10 6M15 -2L19 5',2.4,'#fff3d0')+both('')+[-1,1].map(d=>OI(d*18,0,6.5,7.5,'#5fd0ff',2.4)+L(`M${d*25} -5l${d*8} -4M${d*26} 0h${d*9}M${d*25} 5l${d*8} 4`,3,'#ff7a5c')).join(''))];
 TOYS.mouse=['Squeaky bird',u=>g(`rotate(${10*wv(u,.75)})`,S(`M-4 -4Q-16 ${-20-8*wv(u,.25)} -24 ${-12-8*wv(u,.25)}Q-20 0 -6 4Z`,'#3f8fe0',2.4)+S('M-20 6L-34 0L-31 8L-35 14L-18 12Q0 20 14 10Q24 2 18 -8Q8 -18 -4 -9Q-16 -4 -20 6Z','#5fb8ff',2.8)+S('M18 -5L30 0L17 4Z','#ffb02e',2.2)+O(9,-5,3.4,3.8,'#fff')+O(10,-5,2,2.4,INK)+S(`M2 2Q-8 ${16+8*wv(u,.25)} -18 ${10+6*wv(u,.25)}Q-14 -2 -2 -2Z`,'#8fd4ff',2.2))];
 TOYS.star=['Frisbee',u=>g(`rotate(${8*wv(u,.5)}) scale(1 .5)`,O(0,5,24,24,INK)+OI(0,0,23,23,'#ff5c8a',4)+O(0,0,15,15,'#ff9fbd')+star(0,0,12,'#fff'))];
 TOYS.fishy=['Good stick',u=>g(`rotate(${u*360})`,L('M-26 4L22 -5M4 -2L14 -16M-10 1L-16 12',10)+L('M-26 4L22 -5M4 -2L14 -16M-10 1L-16 12',5,'#a8703c')+L('M-20 2L8 -3',1.6,'#d9a55c')+S('M14 -16Q24 -26 28 -16Q24 -8 14 -16Z','#6fc85a',2))];
}
function late(X){  // after the others are there
 const set=(k,d,r,f,fit=1)=>{if(!X[k])throw new Error(k);X[k]={k,d,r,f,fit}};
 const box='M22 60H178V200H22ZM46 200V112Q46 66 100 66Q154 66 154 112V200Z';
 set('box',4,10,()=>`<path fill-rule="evenodd" d="${box}" fill="#c9854a" stroke="${INK}" stroke-width="3.4" stroke-linejoin="round"/>`+L('M24 92H46M154 92H176M24 124H44M156 124H176M24 156H44M156 156H176',2.4,'#8f5a2c')+P('M46 196H154V200H46Z','#8f5a2c')+S('M4 66L100 -14L196 66L184 78L100 10L16 78Z','#e8503f',3.4)+P('M100 -10L190 66L184 73L100 4Z','rgba(90,0,30,.22)')+S('M62 46H138V66H62Z','#fff6e8',2.4)+bone(100,56,.62)+S('M30 186H170V200H30Z','#a8703c',3));
 const f=X.coinflip.f;X.coinflip.f=u=>f(u).replace('M-20 -4L-18 -24L-8 -14H8L18 -24L20 -4Q18 18 0 20Q-18 18 -20 -4Z','M-10 -16Q-26 -22 -27 -2Q-26 10 -17 6Q-14 20 0 20Q14 20 17 6Q26 10 27 -2Q26 -22 10 -16Q0 -20 -10 -16Z').replace(/fill="#8b6bff"/,'fill="#c9854a"');
 const fl=(x,y,r)=>g(`translate(${x} ${y}) rotate(${r})`,S('M-9 0Q0 -7 9 0Q0 7 -9 0Z','#fff',1.8)+L('M-7 0H7',1.2,'#b9c4e0'));
 const {wv}=require('./acts.js');
 set('broke_yarn',3,10,u=>S('M34 196Q30 168 50 170Q76 162 92 176L84 184L96 190L88 198Z','#8fb0ff',3)+S('M166 196Q172 168 150 170Q126 160 112 178L120 184L110 190L116 198Z','#8fb0ff',3)+[[96,188,10],[108,192,9],[102,180,8]].map(a=>OI(a[0],a[1],a[2],a[2]*.7,'#fff',2.2)).join('')+[0,1,2,3,4,5,6,7].map(i=>{const q=(u/3+i/8)%1;return fl(20+i*23+9*sin(q*9+i),20+170*q,50*sin(q*7+i*2))}).join(''));
}
function acts(X,wv){  // instead of treading on a cushion it digs
 X.knead={k:'knead',d:3,r:12,f:u=>{const a=wv(u,.5);return {r2:84+26*a,r3:84-26*a,lid:3,tilt:0,mouth:'grin',hy:12+2*wv(u,.25),hr:5*wv(u,1),ty:14,tq:wv(u,.375),br:wv(u,1),
  front:S('M4 200Q20 168 56 176Q76 190 100 190Q124 190 144 176Q182 166 196 200Z','#8a5a34',3.2)+P('M62 184Q100 200 138 184L146 200H54Z','#5f3a20')+[[30,186],[170,186],[46,192],[156,194]].map(p=>O(p[0],p[1],3.4,2.4,'#b98a54')).join('')
   +[0,1,2,3,4,5,6,7,8,9].map(i=>{const q=(u/.75+i/10)%1,d=i%2?1:-1;return O(100+d*(18+72*q+i*2),182-110*q*(1-q)*(1+i%3*.4)+6*q,4.4-q*2,3.6-q*1.6,i%3?'#8a5a34':'#b98a54',`stroke="${INK}" stroke-width="1.6"`)}).join('')}}};
}
module.exports={kennel,scenes,things,late,acts,bone};
