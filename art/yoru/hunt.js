const {BODY,EARS,Y,N,both,arms,SITC,cel,st,yo,MOUTH,YM,F,svg,css,soft,star,S,P,L,O}=require('./cats3.js');const fs=require('fs');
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
.dim{position:absolute;inset:0;background:#08061ccc}.bub{position:absolute;background:#fff;color:#2b1730;font:600 12px Fredoka;padding:4px 8px;border-radius:9px;z-index:3}.card{position:absolute;left:10px;right:10px;top:26px;height:268px;border-radius:14px;background:#201c48;border:2px solid #6d57d6}.pt{position:absolute;top:9px;width:100%;text-align:center;font:600 17px Fredoka;color:#ffc45c}.pq{position:absolute;top:154px;width:100%;text-align:center;font-size:15px;font-weight:700}.yn{position:absolute;top:184px;left:12px;right:12px;display:grid;grid-template-columns:1fr 1fr;gap:8px}.yn b{font:600 17px Fredoka;text-align:center;padding:9px 0;border-radius:9px;background:#2d2766;border:1px solid #6d57d6}.yn .y{background:#ffc45c;color:#2b1730;border-color:#ffc45c}.nt{position:absolute;bottom:9px;width:100%;text-align:center;font-size:13px;color:#b9b6dc}
.mv{position:absolute;left:6px;right:6px;top:236px;display:grid;grid-template-columns:repeat(4,1fr);gap:4px}.mv b{font:600 10.5px/12px Fredoka;background:#0f2430;border:1px solid #3f8088;border-radius:7px;text-align:center;height:28px;display:grid;place-items:center}.mv .on{border-color:#ffc45c;color:#ffc45c}
.ban{position:absolute;left:8px;right:8px;top:5px;height:42px;border-radius:11px;background:#201c48;border:2px solid #ffc45c;text-align:center}.ban b{display:block;font:600 15px/20px Fredoka;color:#ffc45c;margin-top:2px}.ban i{font-style:normal;font-size:12px;line-height:14px;color:#5ff0a8;font-weight:700}</style>`;

const portal=(x,y)=>`<svg class=bg viewBox="0 0 240 320"><g transform="translate(${x} ${y})">${O(0,0,34,66,'#120a30')}<ellipse rx=34 ry=66 fill="none" stroke="#8b5cf6" stroke-width=9 /><ellipse rx=34 ry=66 fill="none" stroke="#5fe0ff" stroke-width=3.500 stroke-dasharray="46 14" /><ellipse rx=22 ry=48 fill="none" stroke="#ff6fc4" stroke-width=2.400 stroke-dasharray="30 18" /></g></svg>`;
const teal='background:linear-gradient(#0f2a3a,#1d4a55 58%,#123038 58%)';
const W=(s,b='')=>`<div class=scr style="zoom:1;${b||'background:transparent'}">${s}</div>`;
const v=s=>`<svg class=bg viewBox="0 0 240 320">${s}</svg>`;
const ask=on=>`<div class=dim></div><div class=card><div class=pt>A Sentry is nearby!</div><div style="position:absolute;left:54px;top:34px">${svg('dragon',108)}</div><div class=pq>Can Yoru play with Miso?</div><div class=yn><b class=y style="${on?'background:#5ff0a8;border-color:#5ff0a8;transform:scale(.94)':''}">${on?'Yes!':'Yes'}</b><b>No</b></div><div class=nt>Not today</div></div>`;
const ttl=t=>W(`<div class=ttl style="top:9px;left:34px;width:200px"><span style="background:#1d1140e6;padding:1px 12px 3px;border-radius:11px">${t}</span></div>`);
const ban=(a,b)=>W(`<div class=ban><b>${a}</b><i>${b}</i></div>`);


const R=(x,y,w,h,c)=>P(`M${x} ${y}h${w}v${h}h${-w}Z`,c);
// One room: walls, a window with weather in it, a floor, and things on top
const win=(sky,inside)=>S('M72 30H168V112H72Z',sky,3.5)+inside+L('M120 32V110M74 72H166',2.5)+S('M64 110H176V118H64Z','#8a5a8f',2.5);
const city=P('M74 98h12v-14h10v16h12v-24h14v18h12v-10h12v14h10v-8h10v20H74z','#28306e')+[[82,102],[104,96],[116,86],[134,98],[150,100]].map(p=>P(`M${p[0]} ${p[1]}h3v3h-3z`,'#ffd86b')).join('');
const room=(w1,w2,fl,x)=>v(R(0,0,240,238,w1)+[0,2,4,6].map(i=>R(i*40-10,0,40,238,w2)).join('')+x+R(0,238,240,82,fl)+R(0,238,240,4,'#1d1036'));
const rug=(a,b)=>v(O(120,268,108,20,a)+O(120,268,92,15,b));
const flakes=[[82,46],[96,64],[110,42],[128,58],[146,44],[158,66],[90,84],[138,84],[154,92],[104,92]].map(p=>O(p[0],p[1],2.4,2.4,'#fff')).join('');
const tree=L('M206 214V238',7,'#8a5a3a')+[[206,120,20],[206,146,27],[206,174,34]].map(([x,y,r])=>S(`M${x} ${y-22}L${x+r} ${y+30}H${x-r}Z`,'#2f9e6e',2.8)).join('')+star(206,98,11,'#ffd86b')+[[198,136,'#ff6f9f'],[214,146,'#ffd86b'],[194,168,'#5fe0ff'],[216,176,'#ff6f9f'],[190,196,'#ffd86b'],[206,192,'#b99bff'],[224,198,'#5fe0ff']].map(a=>O(a[0],a[1],4,4,a[2])).join('');
const gift=(x,y,c,d)=>S(`M${x} ${y}h26v22h-26Z`,c,2.4)+L(`M${x+13} ${y}v22M${x} ${y+9}h26`,3,d);
const garl=(cs)=>L('M0 34Q60 58 120 34Q180 58 240 34',2,'#1d1140')+[20,50,80,150,185,215].map((x,i)=>O(x,46,4.5,6,cs[i%cs.length])).join('');
const pump=(x,y,r)=>O(x-r*.5,y,r*.7,r*.8,'#e8742c')+O(x+r*.5,y,r*.7,r*.8,'#e8742c')+O(x,y,r*.65,r*.86,'#ff9440')+L(`M${x} ${y-r*.8}q1 -7 6 -8`,4,'#3f8f5a')+P(`M${x-r*.6} ${y-r*.1}l${r*.35} ${-r*.35}l${r*.2} ${r*.4}ZM${x+r*.6} ${y-r*.1}l${-r*.35} ${-r*.35}l${-r*.2} ${r*.4}Z`,'#ffe27a')+P(`M${x-r*.6} ${y+r*.2}Q${x} ${y+r*.8} ${x+r*.6} ${y+r*.2}L${x+r*.3} ${y+r*.3}L${x} ${y+r*.2}L${x-r*.3} ${y+r*.3}Z`,'#ffe27a');
const bat=(x,y,k)=>P(`M${x} ${y}q${4*k} ${-6*k} ${7*k} ${-2*k}q${7*k} ${-8*k} ${16*k} 0q${-7*k} 0 ${-9*k} ${6*k}q${-5*k} ${-3*k} ${-7*k} ${3*k}h${-14*k}q${-2*k} ${-6*k} ${-7*k} ${-3*k}q${-2*k} ${-6*k} ${-9*k} ${-6*k}q${9*k} ${-8*k} ${16*k} 0q${3*k} ${-4*k} ${7*k} ${2*k}Z`,'#140c2a');
const rain=[78,90,102,114,128,140,152,162].map((x,i)=>L(`M${x} ${38+i%3*12}l-3 11M${x} ${74+i%3*9}l-3 11`,1.8,'#8fb4ff')).join('');
const plant=(x,y)=>S(`M${x-12} ${y-20}h24l-4 22h-16Z`,'#ff8fb8',2.4)+L(`M${x} ${y-20}Q${x-16} ${y-48} ${x-20} ${y-34}M${x} ${y-20}V${y-54}M${x} ${y-20}Q${x+16} ${y-48} ${x+20} ${y-34}`,5,'#3fbf8a');
const post=(x,y)=>R(x-6,y-76,12,76,'#d9a55c')+[0,1,2,3,4,5].map(i=>L(`M${x-6} ${y-70+i*12}l12 5`,2,'#a87838')).join('')+S(`M${x-22} ${y-4}h44v8h-44Z`,'#8a5a8f',2.4)+S(`M${x-20} ${y-86}h40v12h-40Z`,'#5fe0cc',2.4);
const paper=(x)=>S(`M${x} 26h58v128h-58Z`,'#f6ead2',3)+L(`M${x+29} 28v124M${x+2} 58h54M${x+2} 90h54M${x+2} 122h54`,2.5,'#6b3f2a');
const ship=S('M30 76Q30 28 78 28H162Q210 28 210 76Q210 124 162 124H78Q30 124 30 76Z','#0a0e2e',5)+[[52,60],[74,104],[96,44],[150,108],[186,58],[190,98],[130,40]].map(p=>star(p[0],p[1],3,'#fff')).join('')+O(130,64,0,0,'#fff')+O(72,62,9,9,'#ffd0a0');
const say=(t,o={})=>`<div class="sb" style="${o.s||''}">${t}</div>`;
const scr=(bg,k,w,mood,t,o={})=>`<div class=scr>${bg}${ok}<div class=ab style="background:#1d1140cc;padding:0 8px;border-radius:8px;left:38px">${o.a||'On guard'}</div><div class=cat style="top:${o.y||100}px">${svg(k,w)}</div>${mood?cloud(mood,166,42):''}${t?say(t,o):''}${o.x||''}${strip()}</div>`;
const plain=v(R(0,0,240,238,'#2b2060')+[[20,140,4],[222,150,3],[30,190,3],[60,30,4],[104,26,3],[210,26,4]].map(a=>star(a[0],a[1],a[2],'#cfc4ff')).join('')+R(0,238,240,82,'#1d1648'));

const face=(k,w,x,y)=>`<div style="position:absolute;left:${x}px;top:${y}px">${svg(k,w)}</div>`;
const nightbg=v(R(0,0,240,320,'#1b1546')+[[20,60,4],[214,50,4],[30,190,3],[222,170,3]].map(a=>star(a[0],a[1],a[2],'#cfc4ff')).join(''));
const T=t=>`<div class=ttl>${t}</div>`;
const btn=t=>`<div class=gold>${t}</div>`;
const coin=(o)=>v(O(120,132,62,62,'#8a5a1e')+O(120,128,62,62,'#ffc45c','stroke="#2b1730" stroke-width="4"')+O(120,128,51,51,'#ffdf8e','stroke="#d99a3a" stroke-width="3"')+(o||'')+L('M36 96Q26 128 36 160M204 96Q214 128 204 160M22 108Q16 128 22 148M218 108Q224 128 218 148',3,'#ffd86b'));

const sub=t=>`<div style="position:absolute;top:32px;width:240px;text-align:center;font-size:13px;color:#d6d3f2">${t}</div>`;
const tile=(k,n)=>`<div style="height:62px;border-radius:12px;background:#201c48;border:1.5px solid #4a3f90;display:grid;justify-items:center;align-content:center;gap:4px">${ic(k,28)}<span style="font:600 14px Fredoka">${n}</span></div>`;
const cnt2=(k,n)=>`<div style="display:grid;justify-items:center;gap:2px">${ic(k,22)}<b style="font:600 15px Fredoka">${n}</b></div>`;
const scan=`<div class=scr>${nightbg}${T('Scanning for everything')}${v([88,66,44].map((r,i)=>`<circle cx=120 cy=134 r=${r} fill=none stroke="#5ff0a8" stroke-width=2.5 opacity="${.35+i*.2}"/>`).join('')+P('M120 134L183 73A88 88 0 0 1 207 120Z','#5ff0a8','opacity=".28"')+O(168,94,5,5,'#ffc45c')+O(74,100,5,5,'#8fb4ff')+O(66,168,5,5,'#ff6b7d')+O(180,176,5,5,'#8fb4ff'))}${face('plain',88,76,88)}<div style="position:absolute;left:10px;right:10px;top:234px;display:grid;grid-template-columns:repeat(5,1fr);background:#201c48;border-radius:12px;padding:6px 0">${cnt2('hack',1)}${cnt2('tag',2)}${cnt2('cam',1)}${cnt2('bt',7)}${cnt2('wifi',4)}</div><div style="position:absolute;left:30px;right:30px;top:296px;height:9px;border-radius:5px;background:#0d0b22;overflow:hidden"><u style="display:block;height:9px;width:65%;background:#5ff0a8"></u></div></div>`;
const line=(k,n,t,b,c,o)=>`<div style="height:48px;border-radius:11px;background:#201c48;border:1.5px solid ${b?'#4a3f90':'#2d2858'};display:grid;grid-template-columns:38px 1fr 50px;align-items:center;${o?'opacity:.5':''}"><span style="display:grid;place-items:center">${ic(k,22)}</span><span style="line-height:1.2"><b style="font:600 14px Fredoka;display:block">${n}</b><span style="font-size:11.5px;color:${c}">${t}</span></span><span style="display:flex;gap:3px;align-items:flex-end;height:22px">${[1,2,3,4,5].map(x=>`<u style="width:6px;height:${5+x*3.2}px;border-radius:2px;background:${x<=b?'#5ff0a8':'#3a3474'}"></u>`).join('')}</span></div>`;
const chip=(k,on)=>`<b style="display:grid;place-items:center;height:28px;border-radius:9px;background:${on?'#6d57d6':'#201c48'};border:1px solid #4a3f90;font:600 13px Fredoka">${k=='All'?k:ic(k,18)}</b>`;
const live=`<div class=scr>${nightbg}${T('Here right now')}<div style="position:absolute;left:8px;right:8px;top:36px;display:grid;grid-template-columns:repeat(6,1fr);gap:4px">${chip('All',1)}${['hack','tag','cam','bt','wifi'].map(k=>chip(k)).join('')}</div><div style="position:absolute;left:8px;right:8px;top:69px;display:grid;gap:3px">${line('hack','Pwnagotchi','Heard 2 s ago',4,'#5ff0a8')}${line('tag','AirTag','Heard 1 s ago',3,'#5ff0a8')}${line('cam','Flock camera','Heard 4 s ago',2,'#5ff0a8')}${line('wifi','CafeGuest','Heard 1 s ago',1,'#5ff0a8')}</div>${btn('Scan again')}</div>`;
const hot=`<div class=scr>${nightbg}${T('Hunting: AirTag')}${sub('Heard 1 s ago')}${v(O(120,146,86,86,'none','stroke="#2d2858" stroke-width="13"')+`<circle cx=120 cy=146 r=86 fill=none stroke="#ff8a5c" stroke-width=13 stroke-linecap=round stroke-dasharray="410 600" transform="rotate(-90 120 146)"/>`)}${face('plain',104,68,86)}<div style="position:absolute;top:240px;width:240px;text-align:center;font:600 22px Fredoka;color:#ff8a5c">Hot!</div><div style="position:absolute;top:265px;width:240px;text-align:center;font-size:13px;color:#d6d3f2">Getting warmer</div>${btn('Stop')}</div>`;
const listen=`<div class=scr>${nightbg}${T('Hunting: Tile')}${sub('Last heard 2 min ago')}${face('plain',132,54,70)}<div class=sb style="left:49px;top:57px">Shh, listening&hellip;</div><div style="position:absolute;top:214px;width:240px;text-align:center;font:600 17px Fredoka;color:#ffc45c">Not in range just now</div><div style="position:absolute;top:240px;left:16px;right:16px;text-align:center;font-size:13px;line-height:17px;color:#d6d3f2">I\u2019ll tell you as soon as I hear it. Walk around slowly.</div>${btn('Stop')}</div>`;
const P1=[['1. Hunt scans everything',scan],['2. Tap what is here now',live],['3. Follow the signal',hot],['From a counter, out of range',listen]];
const extra=`<style>.lft:after{left:-8px!important;bottom:10px!important;transform:rotate(135deg)!important}.sb{position:absolute;left:12px;top:44px;min-width:92px;max-width:142px;box-sizing:border-box;background:#fff;color:#2b1730;border:2.5px solid #2b1730;border-radius:14px;padding:6px 11px 7px;font:600 15px/18px Fredoka;text-align:center;z-index:4}.sb:after{content:"";position:absolute;left:56px;bottom:-9px;width:13px;height:13px;background:#fff;border-right:2.5px solid #2b1730;border-bottom:2.5px solid #2b1730;transform:rotate(45deg)}</style>`;
fs.writeFileSync(__dirname+'/u.html',css2+extra+soft+`<main>${P1.map(([t,s])=>`<div><h2 style="font-size:21px">${t}</h2><div class=w>${s}</div></div>`).join('')}</main>`);
(async()=>{const b=await require('playwright').chromium.launch();const p=await b.newPage({viewport:{width:760,height:900},deviceScaleFactor:2});await p.goto('file:///tmp/cats/u.html');await p.evaluate(()=>document.fonts.ready);await p.screenshot({path:__dirname+'/hunt.png',fullPage:true});await b.close()})()
