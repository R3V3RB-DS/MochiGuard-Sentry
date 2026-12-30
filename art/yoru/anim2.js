const {INK,STC,BODY,EARS,Y,N,both,arms,SITC,cel,st,yo,MOUTH,YM,F,svg,css,soft,star,S,P,L,O}=require('./cats3.js');const fs=require('fs');
const stars=a=>`<svg class=bg viewBox="0 0 240 320">${a.map(([x,y,r,c])=>star(x,y,r,c||'#cfc4ff')).join('')}</svg>`;

// Moods: the same cat with another face and something on top
const PB={tail:SITC,body:cel('M62 132Q100 152 138 132L134 146L100 170L66 146Z','#241a5e',st([[86,149,4,'#ffd86b'],[114,149,4,'#ffd86b'],[100,157,5]]),3),front:st([[26,54,6,'#ffd86b'],[176,50,5]])};const md=o=>yo(Object.assign({},PB,o));MOUTH.sad=()=>L('M100 113V117M89 124Q100 114 111 124',2.8);MOUTH.wavy=()=>L('M100 113V117M86 121Q91 116 96 121Q100 125 104 121Q109 116 114 121',2.8);
F.sad=()=>md({mouth:'sad',eye:{lid:9,tilt:-5}});
F.angry=()=>md({mouth:'flat',eye:{lid:11,tilt:7}});
F.sleepy=()=>md({mouth:'calm',eye:{lid:21,tilt:0}});
F.hungry=()=>md({mouth:'sad',eye:{lid:4,tilt:-4}});
F.dirty=()=>md({mouth:'wavy',eye:{lid:9,tilt:2},front:[[60,118,9,6],[136,70,10,7],[84,160,9,6],[122,172,8,5],[66,66,6,4]].map(a=>O(...a,'#b98a4a','opacity=".9"')+O(a[0]+a[2],a[1]+4,2.6,2.4,'#b98a4a')).join('')+L('M30 70Q24 62 30 54Q36 46 30 38',3,'#a6b85a')+L('M172 60Q166 52 172 44Q178 36 172 28',3,'#a6b85a')});
F.poorly=()=>md({mouth:'wavy',eye:{lid:13,tilt:-3},front:O(60,114,9,5,'#ff7f9c','opacity=".75"')+O(140,114,9,5,'#ff7f9c','opacity=".75"')+S('M72 40Q100 30 128 40L130 56Q100 46 70 56Z','#d7f1ff',3)+L('M84 43V50M100 40V47M116 43V50',2,'#7fc4e8')});
const sky='background:linear-gradient(#141033,#2b2060 62%,#3a2b78 62%,#1d1648)';
// Icons, on a 32x32 field
const I={
 heart:S('M16 27C4 19 3 11 8 7C12 4 15 7 16 10C17 7 20 4 24 7C29 11 28 19 16 27Z','#ff6f9f',2.2),
 food:S('M4 15H28C28 23 23 27 16 27C9 27 4 23 4 15Z','#ff9d5c',2.2)+S('M7 15Q9 7 16 7Q23 7 25 15Z','#fff6e8',2.2)+L('M12 5Q10 3 12 1M19 5Q17 3 19 1',1.8),
 wash:S('M16 3C22 12 25 16 25 20A9 9 0 0 1 7 20C7 16 10 12 16 3Z','#5fd0ff',2.2)+O(13,20,2.4,3.4,'#fff'),
 sad:S('M8 20A6 6 0 0 1 9 9A8 8 0 0 1 24 10A5.500 5.500 0 0 1 24 20Z','#a9b6d8',2.2)+L('M10 24L9 28M16 24L15 28M22 24L21 28',2.4,'#4fa8ff'),
 ill:S('M13 5A3.500 3.500 0 0 1 20 5V18A6 6 0 1 1 13 18Z','#fff',2.2)+O(16.500,22.500,3.600,3.600,'#ff4d62')+L('M16.500 21V9',2.6,'#ff4d62'),
 jab:`<g transform="rotate(45 16 16)">${L('M16 24V33',2)}${S('M11 7H21V23H11Z','#e8f6ff',2.2)}${P('M12.200 13H19.800V21.800H12.200Z','#5ff0a8')}${L('M16 7V0M11 0H21M9 7H23',2.4)}</g>`,
 angry:L('M13 4V11Q13 13 11 13H4M19 4V11Q19 13 21 13H28M13 28V21Q13 19 11 19H4M19 28V21Q19 19 21 19H28',3.4,'#ff4d62'),
 zzz:L('M5 17H15L5 28H15M18 5H26L18 14H26',3.4,'#5b6cff'),
 heal:S('M4 13H12V5H20V13H28V20H20V28H12V20H4Z','#5ff0a8',2.2),
 play:O(16,16,11,11,'#ff6fc4','stroke="#2b1730" stroke-width="2.2"')+L('M7 12Q16 18 26 11M7 21Q15 14 24 23',1.8,'#ffe1f4'),
 hang:L('M16 13V11A3.400 3.400 0 1 0 12.600 7.600M16 13L5 21C3.500 23 4 24.500 6 24.500H26C28 24.500 28.500 23 27 21Z',2.6,'#5fe0cc'),
 room:S('M5 15L16 5L27 15V27H5Z','#8b7bff',2.2)+S('M13 27V19H19V27Z','#ffd86b',2),
 wifi:L('M5 13Q16 3 27 13M9.500 18Q16 12 22.500 18',3,'#8fb4ff')+O(16,23.500,2.600,2.600,'#8fb4ff'),
 nowifi:L('M5 13Q16 3 27 13M9.500 18Q16 12 22.500 18',3,'#8fb4ff')+O(16,23.500,2.600,2.600,'#8fb4ff')+L('M6 4L27 26',6,'#201c48')+L('M6 4L27 26',2.800,'#ff6b7d'),
 bt:L('M9 10L22 21L16 27V5L22 11L9 22',2.6,'#8fb4ff'),
 cam:S('M4 10H21V24H4Z','#5fe0cc',2)+S('M21 15L28 11V23L21 19Z','#5fe0cc',2)+O(12.500,17,3.600,3.600,'#14132c'),
 tag:O(16,16,11,11,'#ffc45c','stroke="#2b1730" stroke-width="2"')+O(16,16,4.500,4.500,'#14132c'),
 hack:S('M8 13Q8 5 16 5Q24 5 24 13V20Q24 27 16 27Q8 27 8 20Z','#ff6b7d',2)+L('M4 10L8 13M4 18H8M4 26L9 22M28 10L24 13M28 18H24M28 26L23 22',2.2,'#ff6b7d')+O(13,14,2,2.400,'#14132c')+O(19,14,2,2.400,'#14132c'),
 eye:O(16,16,13,9,'#ffd86b','stroke="#2b1730" stroke-width="2"')+O(16,16,2.800,7.500,'#14132c'),
 sweep:O(16,16,12,12,'none','stroke="#5ff0a8" stroke-width="2.4"')+O(16,16,6,6,'none','stroke="#5ff0a8" stroke-width="2"')+L('M16 16L25 8',2.8,'#5ff0a8'),
 list:L('M6 9H8M13 9H27M6 16H8M13 16H27M6 23H8M13 23H27',3,'#c9c4ff'),
 book:S('M4 7Q11 5 16 9Q21 5 28 7V25Q21 23 16 27Q11 23 4 25Z','#fff1d0',2.2)+L('M16 9V26',2),
 friends:O(11,12,5,5,'#ff8fd0')+O(22,12,5,5,'#8fd0ff')+P('M2 27Q3 18 11 18Q16 18 17 22Q18 18 22 18Q30 18 30 27Z','#c9c4ff'),
 cog:O(16,16,8,8,'none','stroke="#c9c4ff" stroke-width="4"')+L('M16 3V7M16 25V29M3 16H7M25 16H29M7 7L10 10M22 22L25 25M7 25L10 22M22 10L25 7',4,'#c9c4ff')};
const ic=(k,w)=>`<svg class=ic viewBox="-1 -1 34 34" width="${w}" height="${w}">${I[k]}</svg>`;
const shield=(col,mark)=>`<svg class=shd viewBox="0 0 32 32" width=28 height=28>${S('M16 2L28 6V15C28 23 22 28 16 30C10 28 4 23 4 15V6Z',col,2.2)}${mark}</svg>`;
const ok=shield('#3fd890',L('M10 16L14.500 20.500L22.500 11.500',3.2,'#0d2a20')),no=shield('#7c7a96',L('M11 11L21 21M21 11L11 21',3.2,'#1c1a30'));
const cloud=(k,x=150,y=26)=>`<svg class=bg viewBox="0 0 240 320">${O(x-14,y+50,4,3.600,'#fff')+O(x-8,y+42,5.600,5,'#fff')}${O(x+18,y+18,25,23,'#fff')}</svg><div style="position:absolute;left:${x+2}px;top:${y+2}px">${ic(k,32)}</div>`;
const cnt=[['hack','0'],['tag','1'],['cam','0'],['bt','9'],['wifi','5']];
const strip=(on)=>`<div class=strip>${cnt.map(([k,v],i)=>`<b>${ic(k,20)}<i>${v}</i></b>`).join('')}</div>`;
const main=(k,b,o={})=>`<div class=scr style="${sky}">${stars([[20,96,4],[214,150,3],[26,170,3],[60,52,4,'#ffd86b'],[104,30,3]])}${o.no?no:ok}<div class=ab>${o.t||'On guard'}</div>
<div class=cat style="top:66px">${svg(k,206)}</div>${b?cloud(b,136,20):''}${strip()}${o.x||''}</div>`;
const css2=`<meta charset=utf8><style>${css}body{margin:0;width:760px;background:#10161f;font-family:Nunito;color:#e9ecf5}main{padding:22px 24px;display:grid;grid-template-columns:1fr 1fr;gap:22px 24px}
h2{font:600 24px Fredoka;color:#ffc45c;margin:0 0 8px;text-align:center}.w{width:344px;height:458px;border-radius:16px;border:3px solid #3b4664;overflow:hidden;position:relative}.scr{position:absolute;left:0;top:0;width:240px;height:320px;zoom:1.4333;background:#14132c;overflow:hidden}
.scr i,.scr u,.scr s,.scr em{font-style:normal;text-decoration:none}.bg{position:absolute;left:0;top:0;width:240px;height:320px}.k{overflow:visible}.cat{position:absolute;left:0;width:240px;text-align:center}
.cnt{position:absolute;left:6px;right:6px;top:6px;display:grid;grid-template-columns:repeat(3,1fr);gap:4px}.cnt div{background:#201c48;border:1px solid #3a3474;border-radius:7px;text-align:center;line-height:1;padding:4px 0}.cnt b{font:600 15px Fredoka;display:block}.cnt i{font-size:10px;color:#b9b6dc}
.app{position:absolute;right:8px;top:206px;width:32px;height:32px;border-radius:9px;background:#201c48;border:1.5px solid #5fe0cc;display:grid;place-items:center}
.bars{position:absolute;left:8px;right:8px;top:246px;display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.bar i{font-size:10.5px;color:#d6d3f2;display:block;line-height:1.2}.bar u{display:block;height:6px;border-radius:3px;background:#0d0b22;overflow:hidden}.bar s{display:block;height:6px;border-radius:3px}
.nav{position:absolute;left:6px;right:6px;bottom:6px;display:grid;grid-template-columns:repeat(3,1fr);gap:5px}.nav b{font:600 14px Fredoka;text-align:center;padding:9px 0;border-radius:9px;background:#2d2766;border:1px solid #6d57d6}
.ttl{position:absolute;top:7px;width:240px;text-align:center;font:600 18px Fredoka;color:#fff}.tabs{position:absolute;top:35px;left:8px;right:8px;display:grid;grid-template-columns:repeat(3,1fr);gap:5px}.tabs b{font-size:12px;text-align:center;padding:4px 0;border-radius:7px;background:#201c48;color:#b9b6dc}.tabs .on{background:#6d57d6;color:#fff}
.stage{position:absolute;top:64px;left:8px;right:8px;height:150px;border-radius:10px;background:radial-gradient(circle at 50% 45%,#4a3a9c,#1b1840 75%);overflow:hidden}.ar{position:absolute;top:122px;width:26px;height:30px;font:600 28px/26px Fredoka;color:#5fe0cc;text-align:center}
.nm{position:absolute;top:216px;width:240px;text-align:center;font:600 15px Fredoka;color:#ffc45c}.ths{position:absolute;top:237px;left:7px;right:7px;display:grid;grid-template-columns:repeat(5,1fr);gap:4px}.th{height:42px;border-radius:7px;background:#201c48;border:1.5px solid #3a3474;text-align:center;position:relative;box-sizing:border-box}.th.on{border-color:#ffc45c}.lk svg{opacity:.3}.th em{position:absolute;left:0;right:0;top:12px;font:600 12px Fredoka}
.gold{position:absolute;bottom:6px;left:8px;right:8px;height:29px;border-radius:9px;background:#ffc45c;color:#2b1730;font:600 15px/29px Fredoka;text-align:center}.ok{position:absolute;top:238px;width:240px;text-align:center;line-height:1.25}.ok b{font:600 15px Fredoka;color:#5ff0a8;display:block}.ok i{font-size:12px;color:#cfccec}
.tags{position:absolute;top:221px;left:0;width:240px;display:grid;grid-template-columns:1fr 1fr;text-align:center}.tags b{font:600 14px Fredoka;color:#ffc45c}
.ic{display:block}.card .ic{margin:0 auto}.ic,.shd{overflow:visible}.shd{position:absolute;left:8px;top:8px}.ab{position:absolute;left:41px;top:13px;font:600 13px Fredoka;color:#d8fbe9}
.strip{position:absolute;left:6px;right:6px;bottom:6px;height:34px;border-radius:11px;background:#14102fcc;border:1px solid #5546a0;display:grid;grid-template-columns:repeat(5,1fr);align-items:center}.strip b{display:flex;gap:4px;align-items:center;justify-content:center;font:600 15px Fredoka}.strip i{font-style:normal}.strip b+b{border-left:1px solid #3d3478}
.lg{position:absolute;top:38px;left:8px;right:8px;display:grid;grid-template-columns:1fr 1fr;gap:5px}.lg>div:last-child{grid-column:1/3}.lg>div{height:64px;border-radius:10px;background:#201c48;border:1px solid #3a3474;text-align:center}.lg b{font:600 12px/14px Fredoka;color:#ffc45c}.pic{height:46px;position:relative}.pic em{position:absolute;right:4px;top:4px;background:#fff;border-radius:50%;padding:3px}
.brs{position:absolute;left:112px;right:10px;top:12px}.brs h3{margin:0 0 5px;font:600 18px Fredoka;color:#ffc45c}.br{display:grid;grid-template-columns:42px 1fr 12px;gap:5px;align-items:center;font-size:12px;line-height:19px}.br i{font-style:normal}.br u{height:8px;border-radius:4px;background:#0d0b22;overflow:hidden}.br s{display:block;height:8px;border-radius:4px}
.btn{position:absolute;left:8px;right:8px;top:122px;display:grid;grid-template-columns:repeat(3,1fr);gap:7px}.btn b{height:68px;border-radius:11px;background:#201c48;border:1.5px solid #4a3f90;display:grid;justify-items:center;align-content:center;gap:3px}.btn i{font:600 13px Fredoka}.btn .on{border-color:#ffc45c;background:#3a2c5c}.mn{top:40px}
.card{position:absolute;left:10px;right:10px;top:26px;height:268px;border-radius:14px;background:#201c48;border:2px solid #6d57d6}.pt{position:absolute;top:9px;width:100%;text-align:center;font:600 17px Fredoka;color:#ffc45c}.pq{position:absolute;top:154px;width:100%;text-align:center;font-size:15px;font-weight:700}.yn{position:absolute;top:184px;left:12px;right:12px;display:grid;grid-template-columns:1fr 1fr;gap:8px}.yn b{font:600 17px Fredoka;text-align:center;padding:9px 0;border-radius:9px;background:#2d2766;border:1px solid #6d57d6}.yn .y{background:#ffc45c;color:#2b1730;border-color:#ffc45c}.nt{position:absolute;bottom:9px;width:100%;text-align:center;font-size:13px;color:#b9b6dc}
.dim{position:absolute;inset:0;background:#08061ccc}.sk{position:absolute;right:8px;top:8px;font:600 13px Fredoka;color:#fff;background:#0006;border-radius:8px;padding:4px 9px}.say{position:absolute;left:22px;right:22px;background:#fff;color:#2b1730;font:600 18px/40px Fredoka;text-align:center;border-radius:13px;border:3px solid #2b1730}
.info{position:absolute;top:178px;width:240px;text-align:center;font-size:13px;color:#ffd3da}.res{position:absolute;top:176px;left:14px;right:14px;display:grid;grid-template-columns:1fr 1fr;gap:8px}.res div{background:#201c48;border:1px solid #4a3f90;border-radius:9px;padding:3px 8px;gap:4px;display:flex;justify-content:space-between;align-items:center}.res i{font-style:normal;font-size:13px}.res b{font:600 17px Fredoka}
.note{position:absolute;top:214px;left:14px;right:14px;text-align:center;font-size:13px;line-height:18px}.note b{color:#5ff0a8}</style>`;

F.fight=()=>yo({stand:1,tail:STC,mouth:'grin',eye:{lid:9,tilt:6},body:cel('M62 132Q100 152 138 132L134 146L100 170L66 146Z','#241a5e',st([[86,149,4,'#ffd86b'],[114,149,4,'#ffd86b'],[100,157,5]]),3)});
const px=a=>a.map(([x,y,w,c])=>`<rect x="${x}" y="${y}" width="${w}" height="${w*.6}" fill="${c}"/>`).join('');
// The hacker bug: a spiky blob with too many legs. The copycat: a hotspot with a mask.
const bug=w=>`<svg class=k viewBox="0 0 200 200" width="${w}">${O(100,182,60,8,'#000','opacity=".3"')}${[[38,120,10,100],[34,146,4,150],[44,164,18,184],[162,120,190,100],[166,146,196,150],[156,164,182,184]].map(a=>L(`M${a[0]} ${a[1]}Q${(a[0]+a[2])/2} ${a[1]-14} ${a[2]} ${a[3]}`,9)+L(`M${a[0]} ${a[1]}Q${(a[0]+a[2])/2} ${a[1]-14} ${a[2]} ${a[3]}`,4,'#c2274f')).join('')}
${S('M100 22L116 48L142 32L146 62L174 66L162 96L178 124L156 142L148 172L118 170L100 184L82 170L52 172L44 142L22 124L38 96L26 66L54 62L58 32L84 48Z','#e23a5c',5)}${P('M44 142L22 124Q100 160 178 124L156 142L148 172L118 170L100 184L82 170L52 172Z','rgba(60,0,40,.35)')}
${P('M58 88L94 104Q90 122 74 122Q58 118 58 88Z','#fff36b')+P('M142 88L106 104Q110 122 126 122Q142 118 142 88Z','#fff36b')+O(79,110,4.500,6,INK)+O(121,110,4.500,6,INK)}${L('M56 84L96 102M144 84L104 102',5)}${S('M66 134H134L128 154L118 142L108 156L100 142L92 156L82 142L72 154Z','#fff',3)}${L('M84 46Q74 22 58 18M116 46Q126 22 142 18',5)}${O(58,18,6,6,'#fff36b')+O(142,18,6,6,'#fff36b')}</svg>`;
const at=(h,x,y,r=0,f='')=>`<div style="position:absolute;left:${x}px;top:${y}px;transform:rotate(${r}deg)${f}">${h}</div>`;
const night='background:linear-gradient(#2a0c2c,#4a1440 62%,#2a0b30 62%)';
const v=(s,z='')=>`<svg class=bg viewBox="0 0 240 320" style="${z}">${s}</svg>`;
const alert=`<div class=scr style="background:linear-gradient(#b3152f,#6d0b22)"><div style="position:absolute;top:14px;width:240px">${`<svg viewBox="0 0 32 32" width=54 height=54 style="display:block;margin:0 auto">${S('M16 3L30 28H2Z','#fff',2.2)}${L('M16 12V19M16 24V24.100',3.6,'#c3162f')}</svg>`}</div><div class=ttl style="top:72px;font-size:23px">Keyboard attack</div><div class=pq style="top:106px;line-height:20px;font-size:14px">An unknown keyboard is trying<br>to connect. Don't accept it<br>on your computer.</div><div class=info>Seen now &middot; very close</div>
<div class=yn style="top:222px;grid-template-columns:1fr 1fr"><b>Hunt it</b><b>Allow</b></div><div class=yn style="top:268px;grid-template-columns:1fr"><b class=y>OK</b></div></div>`;

const FPS=15,ez=x=>x<0?0:x>1?1:x*x*(3-2*x),on=(t,a,b,r=.25)=>ez((t-a)/r)*(1-ez((t-b+r)/r)),TAU=2*Math.PI;
MOUTH.pout=()=>L('M100 113V116M90 122Q100 115 110 122',2.8)+both(O(57,114,9,6,'#ff7fae','opacity=".55"'));
MOUTH.hiss=()=>S('M80 117Q100 108 120 117Q121 134 100 135Q79 134 80 117Z','#8d2548',2.8)+P('M85 115.500L89 125L94 113.500Z','#fff')+P('M115 115.500L111 125L106 113.500Z','#fff')+P('M88 132Q100 124 112 132Q106 134 100 134Q94 134 88 132Z','#ff7f9c');
MOUTH.oh=()=>S('M100 114Q107 114 107 121Q107 128 100 128Q93 128 93 121Q93 114 100 114Z','#8d2548',2.8);
MOUTH.ouch=()=>L('M84 122L90 117L96 122L102 117L108 122L114 117',3);
I.grump=L('M7 20Q9 9 15 14Q21 19 13 21Q8 20 14 11Q21 4 25 12Q27 18 21 22',2.8,'#6b5fa8');
I.bang=L('M16 5V19',5.500,'#ff4d62')+O(16,26,3.200,3.200,'#ff4d62');
const cap=[[0,2.6,'Cross: look after me!'],[2.6,5.4,'Angry: refuses to guard'],[5.4,7.4,'Something is out there...'],[7.4,9.2,'Heavy attack: alert first'],[9.2,12.4,'Yoru fights back'],[12.4,15.6,'A bit beaten up'],[15.6,18,'Shakes it off, feels better'],[18,20,'Still on guard']];
const DUR=20;
const swirl=(x,r)=>{let d='';for(let i=0;i<=40;i++){const q=i/40*TAU*2.2+r,m=i/40*12;d+=(i?'L':'M')+(x+Math.cos(q)*m).toFixed(1)+' '+(96+Math.sin(q)*m).toFixed(1)}return O(x,96,15,15.500,'#fff')+L(d,3)+`<ellipse cx="${x}" cy="96" rx="15" ry="15.5" fill="none" stroke="${INK}" stroke-width="3.6"/>`};
const plaster=(x,y,r,s=1)=>`<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">${S('M-15 -5.500H15Q20 -5.500 20 0Q20 5.500 15 5.500H-15Q-20 5.500 -20 0Q-20 -5.500 -15 -5.500Z','#ffd9b0',2.600)}${P('M-6 -5H6V5H-6Z','#fff3e2')}${[[-2.5,-2],[2.5,-2],[-2.5,2],[2.5,2]].map(p=>O(p[0],p[1],1,1,'#d99a6a')).join('')}</g>`;
const tuft=(x,y,r,s=1)=>`<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">${S('M-9 6L-7 -9L-1 0L4 -12L7 6Z',Y.fur,3)}</g>`;
function pose(t,q){
 const o=Object.assign({lid:7,tilt:4,mouth:'smirk',shut:0,joy:0,look:0,eL:0,eR:0,ty:5,tz:2.5,hx:0,hy:0,hr:0,by:0,back:'',front:'',hf:'',sw:null,puff:0,rx:14,ry:15},q);
 const br=Math.sin(t*TAU/(o.bz||2.5));
 const paw=both(cel('M66 182C64 168 72 162 82 162C92 162 96 170 95 184C86 188 74 188 66 182Z',Y.paw,P('M60 178H100V192H60Z',Y.sh),3)+L('M77 180V185M85 180V185',2));
 const pf=o.puff>.05?both([[58,140,-60],[55,160,-75]].map(a=>tuft(a[0],a[1],a[2],o.puff*1.1)).join('')):'';
 const sit=pf+`<g transform="translate(100 184) scale(${1+br*.006+o.puff*.07} ${1+br*.014}) translate(-100 -184)">${cel(BODY,Y.fur,P('M56 122H146V146Q100 156 56 146Z',Y.sh)+O(100,170,24,26,Y.belly)+P('M132 126Q138 160 130 190H160V120Z',Y.sh))}${PB.body}</g>`;
 const e=EARS.normal,ear=cel(e[0],Y.fur,P(e[1],Y.inear));
 const ears=`<g transform="rotate(${-o.eL} 62 70)">${ear}</g><g transform="translate(200 0) scale(-1 1) rotate(${-o.eR} 62 70)">${ear}</g>`;
 const closed=(o.shut||o.joy)?both(O(74,95,21,20,Y.fur)+(o.joy?L('M60 100Q73 82 86 100',4.500):L('M59 97Q73 108 87 97',4.500))):'';
 const sw=o.sw===null?'':both(O(74,93,21,20,Y.fur))+swirl(73,o.sw)+swirl(127,-o.sw);
 return yo({behind:o.back,tail:`<g transform="translate(134 182) rotate(${o.ty*Math.sin(t*TAU/o.tz)}) scale(${1+o.puff*.18}) translate(-134 -182)">${SITC}</g>`,whole:sit+paw,
  arms:`<g transform="translate(${o.hx} ${br*1.2+o.hy}) rotate(${o.hr} 100 130)">`,noears:1,preEar:ears,mouth:o.mouth,eye:{lid:o.lid,tilt:o.tilt,look:o.look,rx:o.rx,ry:o.ry},front:closed+sw+o.hf+'</g>'+o.front});
}
const bk=(t,a)=>Math.max(...a.map(b=>Math.max(0,1-Math.abs(t-b)/.13)));
const hurt=plaster(132,70,-28,.9)+plaster(56,121,20,.6)+tuft(92,52,-8,.8)+tuft(112,53,16,.6)+L('M146 118L156 113M148 123L158 121',2.200,'#c9b6ff');
function yoru(t){
 if(t<2.6){const away=on(t,.5,2.4,.3),bl=bk(t,[.4]),tap=Math.max(0,Math.sin(t*TAU/.5));
  return pose(t,{lid:9+bl*20,tilt:6,mouth:'pout',look:-6*away,hr:-7*away,hx:-4*away,eL:6,eR:6,ty:3+6*tap,tz:1,shut:on(t,1.1,2.3,.2)>.7?1:0})}
 if(t<5.4){const k=on(t,2.7,5.3,.35),sh=k*Math.sin(t*TAU*7.3)*1.500;
  const puffs=[0,.5].map(d=>{const u=((t+d)%1);return both(O(20-u*16,70-u*22,5+u*7,4+u*6,'#fff',`opacity="${(1-u)*.8*k}"`))}).join('');
  return pose(t,{lid:9,tilt:9,mouth:'hiss',hx:sh,hy:3*k,eL:34*k,eR:34*k,ty:16,tz:.45,puff:k,front:puffs,bz:.8})}
 if(t<7.4){const k=ez((t-5.5)/.12),lk=on(t,6.1,6.6,.12)*-7+on(t,6.6,7.2,.12)*7;
  return pose(t,{lid:0,tilt:0,mouth:'oh',rx:16,ry:18,look:lk,eL:-8*k,eR:-8*k,hy:-5*k*Math.exp(-(t-5.5)*2)-1,ty:1,tz:3})}
 if(t<15.6){const d=Math.sin(t*TAU/1.6);const orb=[0,1,2,3].map(i=>{const q=t*TAU/1.5+i*TAU/4;return{q,s:star(100+Math.cos(q)*62,22+Math.sin(q)*13,7+Math.sin(q)*2,i%2?'#5fe0ff':'#ffd86b')}});
  return pose(t,{sw:t*5,mouth:'ouch',hr:d*7,hx:d*4,hy:5,eL:20,eR:-6+d*5,ty:3,tz:3,back:orb.filter(o=>Math.sin(o.q)<0).map(o=>o.s).join(''),hf:hurt,front:orb.filter(o=>Math.sin(o.q)>=0).map(o=>o.s).join('')})}
 if(t<18){const sh=on(t,15.7,16.5,.15),j=on(t,16.8,18,.2);
  return pose(t,{shut:sh>.3?1:0,joy:j>.5?1:0,mouth:j>.5?'grin':'calm',hr:sh*Math.sin(t*TAU*4)*13,eL:sh*14*Math.sin(t*TAU*4),eR:-sh*14*Math.sin(t*TAU*4),hy:j?-Math.abs(Math.sin(t*TAU/.75))*3:2,ty:6+6*j,tz:.8,hf:plaster(132,70,-28,.9),
   front:j>.1?[0,1,2,3].map(i=>{const u=(t*.8+i*.25)%1;return `<g transform="translate(${[24,172,44,160][i]} ${120-u*80}) scale(${.55})" opacity="${1-u}">${S('M-12 -4H-4V-12H4V-4H12V4H4V12H-4V4H-12Z','#5ff0a8',3)}</g>`}).join(''):''})}
 const w=on(t,18.2,19.8,.2);return pose(t,{lid:7+bk(t,[18.7,19.6])*22,shut:bk(t,[18.7,19.6])>.6?1:0,tilt:5,hy:-2*w,ty:6,hf:plaster(132,70,-28,.9)});
}
function brawl(t){ // 9.2 to 12.4
 const u=t-9.2,jump=ez(u/.7),hit=u>.75&&u<2.5,k=hit?Math.sin(t*TAU*5):0,x=-70+jump*78-(u>2.5?(u-2.5)*30:0),flash=u>2.35&&u<2.5;
 const lunge=hit?Math.max(0,Math.sin((u-.75)*TAU/.58))*30:0,bx=122+(hit?Math.max(0,-Math.sin((u-.75)*TAU/.58))*-26:0)+(u>2.5?(u-2.5)*260:0);
 return `<div class=scr style="zoom:1;${night}">${hit?v([0,45,90,135,180,225,270,315].map(a=>`<path d="M122 142L116 -140L134 -140Z" fill="#ff6fc4" opacity=".2" transform="rotate(${a+t*60} 122 142)"/>`).join('')):''}
 ${v(px([[20,70,16,'#ff4d7a'],[44,84,9,'#5fe0ff'],[200,60,14,'#ff4d7a'],[186,82,8,'#5fe0ff'],[160,36,10,'#ffd86b']].map(([a,b,w,c],i)=>[a+Math.sin(t*5+i)*6,b+Math.cos(t*4+i)*5,w,c])))}
 ${at(bug(116),bx,88+k*2,u>2.5?(u-2.5)*400:k*3)}${at(svg('fight',122),x+lunge,86-Math.sin(jump*Math.PI)*44-lunge*.4,lunge*.5-6*(1-jump))}
 ${hit&&lunge>18?v(star(130,136,34+k*6,'#ffd86b')+star(130,136,18,'#fff')+L('M104 78Q174 104 170 200',9,'#5fe0ff')+L('M104 78Q174 104 170 200',3.500,'#fff')):''}
 ${hit&&bx<104?v(star(74,142,26,'#ff4d7a')+star(74,142,13,'#fff')):''}<div class=say style="top:252px">${u<.8?'Not in my house!':u<2.5?'Comet claw!':'Gotcha!'}</div>${flash?'<div style="position:absolute;inset:0;background:#fff;opacity:.85"></div>':''}</div>`}
const say=(k,x,y,s)=>s<.04?'':`<div style="position:absolute;inset:0;transform:scale(${s});transform-origin:128px 72px">${cloud(k,x,y)}</div>`;
function frame(t){
 let scr;
 if(t>=7.4&&t<9.2)scr=alert.replace('<div class=scr style="','<div class=scr style="zoom:1;')+(t<7.8&&Math.floor(t*7.5)%2?'<div style="position:absolute;left:0;top:0;width:240px;height:320px;background:#ff3355;opacity:.55"></div>':'');
 else if(t>=9.2&&t<12.4)scr=brawl(t);
 else{F.now=()=>yoru(t);
 const bub=[['grump',.4,2.4],['angry',2.9,5.2],['bang',5.6,7.3],['heal',16.6,17.9]].map(([k,a,b])=>say(k,136,20,on(t,a,b,.2))).join('');
 const s=(t>5.7)?strip().replace('<i>0</i>','<i style="color:#ff6b7d">1</i>'):strip();
 scr=`<div class=scr style="zoom:1;${sky}">${stars([[20,96,3+Math.sin(t*3)],[214,150,2.500+Math.cos(t*2)],[26,170,3],[60,52,3.500+Math.sin(t*2+1),'#ffd86b'],[104,30,3]])}${t>2.6&&t<5.4?no+'<div class=ab style="color:#c5c3da">Not guarding</div>':ok+'<div class=ab>On guard</div>'}<div class=cat style="top:66px">${svg('now',206)}</div>${t<12.4||t>15.6?bub:''}${s}</div>`}
 return css2+soft+`<body style="margin:0;background:#141033">${scr}`}
(async()=>{const b=await require('playwright').chromium.launch();const p=await b.newPage({viewport:{width:240,height:320}});fs.rmSync(__dirname+'/fr2',{recursive:true,force:true});fs.mkdirSync(__dirname+'/fr2');
 const one=process.argv[2]; const N0=DUR*FPS;
 fs.writeFileSync(__dirname+'/a2.html','<meta charset=utf8><style>'+'</style>');
 for(let i=0;i<N0;i++){ if(one&&!one.split(',').includes(String(i)))continue;
  await p.setContent('<meta charset=utf8>'+frame(i/FPS).replace(/^<meta charset=utf8>/,''),{waitUntil:'load'}); if(i<2||one)await p.evaluate(()=>document.fonts.ready); await p.screenshot({path:`${__dirname}/fr2/${String(i).padStart(4,'0')}.png`})}
 const q=await b.newPage({viewport:{width:720,height:110}});
 for(const [a,,t] of cap){await q.setContent(css2+`<body style="margin:0;width:720px;background:#10161f"><div style="font:600 34px/110px Fredoka;color:#ffc45c;text-align:center">${t}</div>`);await q.evaluate(()=>document.fonts.ready);await q.screenshot({path:`${__dirname}/fr2/c${a}.png`})}
 fs.writeFileSync(__dirname+'/fr2/cap.json',JSON.stringify(cap));await b.close()})()
