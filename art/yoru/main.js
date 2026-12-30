const {SITC,cel,st,yo,MOUTH,YM,F,svg,css,soft,star,S,P,L,O}=require('./cats3.js');const fs=require('fs');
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
const leg=[['heart','Happy'],['food','Hungry'],['wash','Dirty'],['sad','Sad: play!'],['ill','Poorly'],['zzz','Sleepy'],['angry','Angry: off duty']];
const signs=`<div class=scr><div class=ttl>Above Yoru's head</div><div class=lg>${leg.map(([k,t],i)=>`<div><div class=pic>${svg(['plain','hungry','dirty','sad','poorly','sleepy','angry'][i],43)}<em>${ic(k,24)}</em></div><b>${t}</b></div>`).join('')}</div></div>`;
const br=(n,v,c)=>`<div class=br><i>${n}</i><u><s style="width:${v*10}%;background:${c}"></s></u><i>${v}</i></div>`;
const btns=(a)=>`<div class=btn>${a.map(([k,t,c])=>`<b class="${c||''}">${ic(k,30)}<i>${t}</i></b>`).join('')}</div>`;
const care=`<div class=scr>${`<div style="position:absolute;left:4px;top:8px">${svg('poorly',106)}</div>`}<div class=brs><h3>Yoru</h3>${br('Happy',6,'#ffc45c')}${br('Food',3,'#ff8a5c')}${br('Clean',8,'#5fd0ff')}${br('Energy',5,'#5ff0a8')}</div>${btns([['food','Feed'],['wash','Wash'],['play','Play'],['zzz','Sleep'],['jab','Injection','on'],['hang','Outfits']])}<div class=nav style="grid-template-columns:1fr"><b>Back</b></div></div>`;
const pop=main('plain','',{x:`<div class=dim></div><div class=card style="top:62px;height:196px"><div style="text-align:center;padding-top:12px">${ic('nowifi',46)}</div><div class=pt style="top:62px">Not connected to WiFi</div><div class=pq style="top:90px;font-size:14px;line-height:19px">Yoru is still on guard<br>and still scanning.</div><div class=yn style="top:142px;grid-template-columns:1fr"><b class=y>OK</b></div></div>`});
const menu=`<div class=scr><div class=ttl>Menu</div>${btns([['eye','Hunt','on'],['tag','Trackers','on'],['sweep','Full sweep'],['wifi','Nearby'],['list','Log'],['play','Games'],['friends','Friends'],['book','Learn'],['cog','Settings']]).replace('class=btn','class="btn mn"')}<div class=nav style="grid-template-columns:1fr"><b>Back</b></div></div>`;
const html=`<meta charset=utf8><style>${css}body{margin:0;width:760px;background:#10161f;font-family:Nunito;color:#e9ecf5}main{padding:22px 24px;display:grid;grid-template-columns:1fr 1fr;gap:22px 24px}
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
.dim{position:absolute;inset:0;background:#08061ccc}</style>${soft}<main>${[['Main screen',main('plain','')],['Yoru needs something',main('hungry','food')],['What the bubble says',signs],['Tap Yoru',care],['Away from your WiFi',pop],['Double tap',menu]].map(([t,s])=>`<div><h2>${t}</h2><div class=w>${s}</div></div>`).join('')}</main>`;
fs.writeFileSync(__dirname+'/m.html',html);
(async()=>{const b=await require('playwright').chromium.launch();const p=await b.newPage({viewport:{width:760,height:900},deviceScaleFactor:2});await p.goto('file:///tmp/cats/m.html');await p.evaluate(()=>document.fonts.ready);await p.screenshot({path:__dirname+'/main.png',fullPage:true});await b.close()})()
