const INK='#2b1730';
const S=(d,f,w=3.2,x='')=>`<path d="${d}" fill="${f}" stroke="${INK}" stroke-width="${w}" stroke-linejoin="round" stroke-linecap="round" ${x}/>`;
const P=(d,f,x='')=>`<path d="${d}" fill="${f}" ${x}/>`;
const L=(d,w=2.6,c=INK)=>`<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round"/>`;
const O=(x,y,a,b,f,e='')=>`<ellipse cx="${x}" cy="${y}" rx="${a}" ry="${b}" fill="${f}" ${e}/>`;
const OI=(x,y,a,b,f,w=3)=>O(x,y,a,b,f,`stroke="${INK}" stroke-width="${w}"`);
const both=s=>s+`<g transform="translate(200 0) scale(-1 1)">${s}</g>`;
let n=0;
const cel=(d,f,inn='',w=3.2)=>{const i='k'+n++;return `<clipPath id="${i}"><path d="${d}"/></clipPath>${P(d,f)}<g clip-path="url(#${i})">${inn}</g>${S(d,'none',w)}`};
const star=(x,y,r,f)=>P(`M${x} ${y-r}Q${x+r*.15} ${y-r*.15} ${x+r} ${y}Q${x+r*.15} ${y+r*.15} ${x} ${y+r}Q${x-r*.15} ${y+r*.15} ${x-r} ${y}Q${x-r*.15} ${y-r*.15} ${x} ${y-r}Z`,f);
const HEAD='M40 92C38 66 62 48 100 48C138 48 162 66 160 92C160 120 134 134 100 134C66 134 40 120 40 92Z';
const EAR='M46 80C42 56 44 36 52 24C66 30 80 42 88 56Z';
const EARIN='M54 66C52 52 53 43 57 36C65 41 72 48 77 56Z';
const BODY='M66 126C56 144 54 164 60 180C76 187 124 187 140 180C146 164 144 144 134 126Z';

const EARS={normal:[EAR,EARIN],tall:['M46 82C38 52 38 28 46 10C64 20 80 38 90 58Z','M54 68C49 48 50 34 53 24C64 33 72 44 78 57Z'],small:['M40 74C36 56 40 40 48 32C62 36 74 46 80 58Z','M48 64C46 54 48 47 52 42C60 45 67 51 71 58Z']};
const HEADS={round:HEAD,spiky:'M42 84C44 62 66 48 100 48C134 48 156 62 158 84L168 92L159 100L166 112L152 116C142 128 122 134 100 134C78 134 58 128 48 116L34 112L41 100L32 92Z',
 chub:'M30 96C28 66 58 48 100 48C142 48 172 66 170 96C170 126 140 138 100 138C60 138 30 126 30 96Z'};
// lid: how far the upper lid comes down. tilt: slope towards the nose. All drawn for the left eye and mirrored.
function eye(c,f,o){const id='g'+n++,k='e'+n++,x=o.x||73,y=96,rx=o.rx||14,ry=o.ry||15,l=o.lid,t=o.tilt;
 const lidL=`M${x-rx-3} ${y-ry+l-t}Q${x-2} ${y-ry+l-5} ${x+rx+2} ${y-ry+l+t}`;
 return `<linearGradient id="${id}" x1="0" y1="0" x2="0" y2="1"><stop offset="0.1" stop-color="${c[0]}"/><stop offset="0.9" stop-color="${c[1]}"/></linearGradient><clipPath id="${k}"><ellipse cx="${x}" cy="${y}" rx="${rx}" ry="${ry}"/></clipPath>`
 +`<g clip-path="url(#${k})">${O(x,y,rx,ry,o.white||'#fff')}${O(x+1.5+(o.look||0),y+1,rx-2.2,ry-1.6,`url(#${id})`)}${O(x+1.5+(o.look||0),y+1,o.slit||4,ry*.62,INK)}${P(lidL+`L${x+rx+4} ${y-ry-8}L${x-rx-5} ${y-ry-8}Z`,f)}</g>`
 +L(lidL,4.4)+L(`M${x-rx+3} ${y+ry-3}Q${x} ${y+ry+1.5} ${x+rx-3} ${y+ry-3}`,1.8)}
const shine=(x,o)=>{const l=o.lid;return O(x-4,90+l*.45,4,4.4,'#fff')+O(x+6,104,2.2,2.2,'#fff','opacity=".9"')};
function eyes(c,f,o){const x=o.x||73;return eye(c,f,o)+`<g transform="translate(200 0) scale(-1 1)">${eye(c,f,Object.assign({},o,{look:-(o.look||0)}))}</g>`+shine(x+1,o)+shine(201-x-2,o)}
const NOSE=c=>P('M95 108Q100 105.500 105 108Q103.500 112.500 100 113.500Q96.500 112.500 95 108Z',c);
const MOUTH={
 smirk:()=>L('M100 113V117Q95 122 88 119M100 117Q108 124 117 115',2.8)+S('M108 120.500L110.800 127L113.600 118.800Z','#fff',1.8),
 grin:()=>S('M84 116Q100 122 116 116Q114 130 100 130Q86 130 84 116Z','#8d2548',2.6)+P('M86 117.500Q100 123 114 117.500L113 121Q100 126 87 121Z','#fff')+P('M92 128Q100 123 108 128Q104 129.500 100 129.500Q96 129.500 92 128Z','#ff7f9c'),
 flat:()=>L('M100 113V116M90 119Q95 116 100 116Q105 116 110 119',2.8)+both(S('M92.500 118L95 123.500L97 117Z','#fff',1.6)),
 calm:()=>L('M100 113V117Q95 121 89 118M100 117Q105 121 111 118',2.8)};
const whisk=c=>both(L('M44 106L27 103M45 113L29 116',2,c));
const SITTAIL='M130 172C160 178 176 156 168 132C165 122 176 116 182 124C194 146 178 190 134 186Z';
const G={};
function cat(c,o){if(G.mouth&&!o.noface)o=Object.assign({},o,{mouth:G.mouth});const tl=o.tail;if(G.tail&&tl)o=Object.assign({},o,{tail:`<g transform="rotate(${G.tail} 130 182)">${tl}</g>`});G.up='';
 const e=EARS[o.ears||'normal'];
 const one=G.raise&&!o.stand;const paw=(one?x=>x:both)(cel('M66 182C64 168 72 162 82 162C92 162 96 170 95 184C86 188 74 188 66 182Z',c.paw,P('M60 178H100V192H60Z',c.sh),3)+L('M77 180V185M85 180V185',2));
 const legs=both(cel('M76 160C72 170 68 176 68 183C74 188 92 188 97 183L98 160Z',c.paw,P('M60 178H100V192H60Z',c.sh),3)+L('M78 181V185M86 181V185',2))
  +cel('M74 126C64 144 66 160 72 170C86 176 114 176 128 170C134 160 136 144 126 126Z',c.fur,P('M60 122H140V142Q100 152 60 142Z',c.sh)+O(100,162,18,18,c.belly));
 const sit=cel(BODY,c.fur,P('M56 122H146V146Q100 156 56 146Z',c.sh)+O(100,170,24,26,c.belly)+P('M132 126Q138 160 130 190H160V120Z',c.sh));
 return O(100,186,52,7,'#000','opacity=".3"')+(o.behind||'')+(o.tail||cel(SITTAIL,c.fur,P('M150 122L200 110L196 142L160 140Z',c.tip)+P('M130 176Q170 186 186 140L200 200L130 200Z',c.sh)))
 +(o.whole||((o.stand?legs:sit)+(o.body||'')+(o.stand?'':paw)))+(o.arms||'')
 +(o.preEar||'')+(o.noears?'':both(cel(e[0],c.fur,P(e[1],c.inear)+(o.eartip||''))))
 +cel(HEADS[o.head||'round'],c.fur,P('M26 110Q100 152 174 110V142H26Z',c.sh)+(o.mark||'')+O(74,60,15,5,'#fff','opacity=".28" transform="rotate(-18 74 60)"'))
 +(o.under||'')+eyes(c.eye,o.lidc||c.fur,Object.assign({lid:5,tilt:3},o.eye,G.eye))+(G.joy||G.shut?both(O(74,95,21,20,c.fur)+(G.joy?L('M60 100Q73 82 86 100',4.500):L('M59 97Q73 108 87 97',4.500))):'')
 +(o.noface?'':NOSE(c.nose)+MOUTH[o.mouth||'calm']()+(c.blush?both(O(o.head==='chub'?48:55,115,7,3.6,c.blush,'opacity=".6"')):''))
 +(o.nowhisk?'':whisk(c.whisk||'#cdbfff'))+(o.front||'')+(G.raise?raised(o.stand&&G.arm||null,G.raise):'')}
const pearl=(x,y,r)=>OI(x,y,r,r,'#7a4356',2.6)+O(x-r*.32,y-r*.36,r*.34,r*.24,'#e8b3a6');
const st=a=>a.map(p=>star(p[0],p[1],p[2],p[3]||'#fff')).join('');
const bolt=(x,y,s,f,r=0)=>`<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">${S('M4 -16L-9 3H-1L-4 16L10 -4H2Z',f,3)}</g>`;
const N='rgba(10,3,45,.38)';

const Y={fur:'#4a3a9c',sh:N,belly:'#7a66d8',paw:'#7a66d8',inear:'#8f6bff',eye:['#ff9d3c','#fff08a'],nose:'#c9b6ff'};
const YM=P('M100 44L108 62L100 80L92 62Z','#ffd86b')+st([[76,66,4.5],[124,66,4.5]]);
const comet=(d,b)=>cel(d,'#6d57d6',P('M150 60H204V'+b+'H150Z','#ffd86b')+P(`M150 ${b-3}H204V${b+15}H150Z`,'#5fe0ff')+P('M124 184Q170 186 182 130L204 200H124Z',N));
const SITC=comet('M130 176C162 178 172 152 164 122C160 104 170 88 186 80C182 92 186 98 194 100C186 106 184 116 188 134C192 170 168 192 132 188Z',121)+st([[178,158,5],[166,176,3.5]]);
const STC=comet('M122 170C150 178 166 160 162 134C159 116 168 102 184 94C180 106 184 112 192 114C184 120 182 130 185 146C187 172 162 190 122 183Z',133)+st([[174,158,4.5]]);
const HATEARS=both(cel('M50 54C44 38 44 24 50 13C64 19 76 28 82 40Z',Y.fur,P('M56 45C53 35 53 28 56 22C64 27 70 32 74 38Z',Y.inear)));
const armL=(c,p)=>cel('M73 134C60 140 53 151 55 162C61 168 72 164 75 158L81 142Z',c,P('M48 155H79V171H48Z',p||Y.paw),3);
const arms=(c,p)=>{G.arm=[c,p];return G.raise?armL(c,p):both(armL(c,p))};
function raised(a,r){const col=a?a[0]:Y.fur,pw=a&&a[1]||Y.paw;return `<g transform="rotate(${r} 136 150)">${cel('M126 150C124 138 134 118 146 104C158 96 170 104 166 118C160 134 150 150 142 158C134 162 128 158 126 150Z',col,P('M134 90H180V122H142Z',pw),3)}${O(153,111,4.500,4,'#c9b6ff')}</g>`}
const suit=(c,inn)=>cel('M70 128C63 146 64 160 69 170C86 177 114 177 131 170C136 160 137 146 130 128Z',c,inn,3);
const cup=(x,y,straw)=>`<g transform="translate(${x} ${y})">${S('M0 0H24L20 28H4Z','#e9c39a',2.8)}${P('M1.500 1.500H22.500L21.700 7H2.300Z','#fff6e8')}${[[8,23],[14,24],[11,18],[17,19]].map(p=>O(p[0],p[1],2.6,2.6,'#3b1d2c')).join('')}${L('M14 0L18 -16',6)}${L('M14 0L18 -16',3,straw)}</g>`;
const flame=(x,y,s,c)=>`<g transform="translate(${x} ${y}) scale(${s})">${S('M0 16C-12 16 -14 2 -5 -6C-4 -1 -1 -2 0 -16C10 -8 15 4 10 11C7 15 4 16 0 16Z',c,3)}${P('M0 13C-6 12 -6 5 0 -1C6 5 6 12 0 13Z','#fff')}</g>`;
const smirk={mouth:'smirk',eye:{lid:7,tilt:4},mark:YM};
const yo=(o,c)=>cat(Object.assign({},Y,c||{}),Object.assign({},smirk,o));
const F={
plain:()=>yo({tail:SITC,body:cel('M62 132Q100 152 138 132L134 146L100 170L66 146Z','#241a5e',st([[86,149,4,'#ffd86b'],[114,149,4,'#ffd86b'],[100,157,5]]),3),front:st([[26,54,6,'#ffd86b'],[176,50,5]])}),
thunder:()=>yo({head:'spiky',mouth:'grin',tail:cel('M130 184L160 168L148 158L176 136L162 128L192 92L190 124L200 130L180 150L190 158L160 184L134 190Z','#35d6ff',P('M130 186L166 168L156 158L186 138L176 128L196 100L204 200H130Z','rgba(20,40,200,.32)')),
 eartip:P('M36 18H70L62 40L40 46Z','#35d6ff'),mark:P('M104 44L86 68H98L94 84L114 60H102L110 44Z','#ffd86b')+both(P('M30 90L52 94L30 99Z','#35d6ff')+P('M32 108L52 106L36 116Z','#35d6ff')),
 body:cel('M72 130L80 140L88 133L94 145L100 135L106 145L112 133L120 140L128 130L132 136L122 156L112 148L100 164L88 148L78 156L68 136Z','#35d6ff',P('M100 128H136V170H100Z','rgba(20,40,200,.28)'),3),front:bolt(20,56,.8,'#ffd86b',-14)+bolt(180,48,.62,'#ffd86b',16)}),
ninja:()=>yo({stand:1,noface:1,nowhisk:1,mark:'',eye:{lid:8,tilt:4,ry:14},
 behind:cel('M82 132C54 120 40 138 22 126C12 120 6 122 2 116C2 134 14 144 30 146C14 150 12 160 4 164C28 170 58 160 82 146Z','#ff4f8f',P('M82 142Q40 158 2 140V175H82Z','rgba(80,0,90,.3)')),tail:STC,
 body:suit('#241a5e',P('M72 128L104 172H94L64 132ZM128 128L112 150L108 144L122 128Z','#4b3a9e')+P('M60 156H140V165H60Z','#ff4f8f'))+OI(100,160.5,5,5,'#ffd86b',2.4),arms:arms('#241a5e'),
 under:cel('M40 104Q70 116 100 102Q130 116 160 104C156 124 130 134 100 134C70 134 44 124 40 104Z','#241a5e',P('M40 122Q100 146 160 122V140H40Z',N)+L('M100 104V122',2,'#4b3a9e'),3.2)+cel('M41 74Q100 46 159 74L160 84Q100 58 40 84Z','#241a5e','',3)+S('M82 58Q100 53 118 58L117 73Q100 68 83 73Z','#d9dcf5',2.8)+star(100,64,7,'#e8a300'),
 front:cel('M66 130Q100 148 134 130L136 141Q100 160 64 141Z','#ff4f8f',P('M64 140Q100 158 136 140V160H64Z','rgba(80,0,90,.3)'),3)}),
hacker:()=>yo({stand:1,tail:STC,eye:{lid:9,tilt:2},
 preEar:cel('M30 98C26 58 56 34 100 34C144 34 174 58 170 98C170 128 146 142 100 142C54 142 30 128 30 98Z','#17153a',P('M26 112Q100 160 174 112V146H26Z','rgba(0,0,0,.3)')),
 body:suit('#17153a',P('M60 160H140V167H60Z','#5ff0c8')+P('M82 152H118L114 164H86Z','#2f2a6b'))+L('M91 138V152M109 138V150',2.6,'#5ff0c8'),
 arms:cup(142,136,'#5ff0c8')+arms('#17153a'),front:L('M38 84C38 44 62 28 100 28C138 28 162 44 162 84',10)+L('M38 84C38 44 62 28 100 28C138 28 162 44 162 84',4.4,'#5ff0c8')+both(cel('M26 82C26 74 44 74 46 82L47 108C44 116 28 116 26 108Z','#2f2a6b',P('M24 98H50V120H24Z','rgba(0,0,0,.3)'))+OI(36,95,5,8,'#5ff0c8',2.4))}),
galaxy:()=>yo({tail:SITC,mouth:'flat',eye:{lid:9,tilt:2},
 mark:O(62,62,34,18,'#8b5cf6','opacity=".75" filter="url(#soft)"')+O(140,60,34,18,'#ff6fc4','opacity=".55" filter="url(#soft)"')+O(100,126,46,10,'#4fd8ff','opacity=".35" filter="url(#soft)"')+YM+st([[56,76,3],[144,78,3.5],[60,58,3]]),
 body:`<g opacity=".95">${O(78,162,18,14,'#ff6fc4','opacity=".6" filter="url(#soft)"')}${O(122,158,18,16,'#4fd8ff','opacity=".5" filter="url(#soft)"')}</g>`+st([[76,150,4],[122,152,5,'#ffd86b'],[100,162,4],[130,168,3]]),
 front:pearl(26,50,6)+pearl(174,40,7)+pearl(20,72,4.5)+st([[180,62,4,'#ffd86b']])},{fur:'#33277d'}),
ronin:()=>yo({stand:1,noears:1,mouth:'calm',mark:'',eye:{lid:9,tilt:4},behind:L('M34 176L170 118',11)+L('M34 176L170 118',5.5,'#d99a55')+L('M136 124L144 142',9)+L('M136 124L144 142',4,'#ffd86b'),tail:STC,
 body:suit('#27204f',P('M78 126L100 154L122 126H112L100 142L88 126Z','#ece8ff')+P('M60 156H140V166H60Z','#e8452f'))+S('M96 156L88 174L97 172L101 176L104 158Z','#e8452f',2.6),arms:arms('#27204f'),
 front:L('M117 82L131 118',2.6,'#ffb6c8')+cel('M20 74C40 58 72 30 100 16C128 30 160 58 180 74C150 84 50 84 20 74Z','#e2b06a',P('M100 10L186 80H120Z','rgba(110,50,20,.3)')+L('M100 18L58 79M100 18L84 81M100 18L116 81M100 18L142 79',1.8,'#a86a34')+L('M62 46Q100 58 138 46M40 62Q100 76 160 62',1.8,'#a86a34'),3.4)+L('M86 27Q100 33 114 27',4,'#e8452f')+HATEARS}),
boba:()=>{let a='',b='';for(let i=0;i<14;i++){const t=i/14*Math.PI*2,p=pearl(100+60*Math.cos(t),22+12*Math.sin(t),6+1.5*Math.sin(t));if(Math.sin(t)<0)a+=p;else b+=p}
 return yo({stand:1,behind:a,tail:STC,body:suit('#fff3df',P('M78 140H122L128 180H72Z','#8a5140'))+L('M80 141L72 129M120 141L128 129',4,'#8a5140')+pearl(100,156,6),arms:cup(142,136,'#ff7fc0')+arms('#fff3df'),front:b})},
samurai:()=>yo({stand:1,tail:STC,mark:'',eye:{lid:8,tilt:4},body:suit('#3a4be0',P('M60 144Q100 158 140 144V151Q100 165 60 151Z','#ffcf5c')+P('M62 160H138V165H62Z','#ffcf5c'))+OI(100,146,7,7,'#ffcf5c',2.6),arms:arms('#3a4be0'),
 front:cel('M44 78C44 48 66 32 100 32C134 32 156 48 156 78Q100 58 44 78Z','#3340c4',P('M118 30L160 40V84H128Z','rgba(20,10,70,.35)')+P('M60 58Q72 40 96 37Q78 46 70 62Z','rgba(255,255,255,.35)')+L('M80 35Q74 50 73 68M120 35Q126 50 127 68',2.2))+both(cel('M46 70C32 66 24 72 26 84C34 90 44 86 50 80Z','#5a6bff','',3))+S('M42 80Q100 56 158 80L156 70Q100 46 44 70Z','#ffcf5c',3)+both(S('M97 56C82 50 70 34 66 6C78 22 90 32 101 36Z','#ffcf5c',3)+P('M92 47C82 40 75 30 71 18C80 30 88 36 96 39Z','#fff0b8'))+OI(100,46,9,9,'#7ff2e6',3)+O(97,43,3,2.2,'#fff')}),
shrine:()=>yo({tail:SITC,mouth:'calm',eye:{lid:6,tilt:2},behind:flame(26,58,1,'#6fe3ff')+flame(178,48,.85,'#6fe3ff')+flame(18,124,.7,'#b68cff'),mark:P('M100 46C93 56 93 66 100 76C107 66 107 56 100 46ZM85 54C81 59 82 66 87 70C90 65 90 59 85 54ZM115 54C119 59 118 66 113 70C110 65 110 59 115 54Z','#ff5a78'),
 body:cel('M60 134Q100 154 140 134L141 146Q100 168 59 146Z','#d8324f',P('M58 144Q100 164 142 144V170H58Z','rgba(60,0,60,.3)'),3)+both(S('M70 150L62 158L70 162L60 172L74 170L70 162L79 158L76 153Z','#fff',2.4))+OI(100,156,11,11,'#ffcf5c')+L('M90 156H110',2.4)+O(100,161,2.6,2.6,INK)+L('M100 161V166',2.2)}),
astronaut:()=>yo({stand:1,tail:STC,behind:cel('M58 128H142V172H58Z','#9aa6cc','',3),body:suit('#f2f4ff',P('M60 160H140V167H60Z','#ff9d3c')+P('M84 142H116V156H84Z','#c5cdea'))+O(92,149,3,3,'#ff4f6d')+O(100,149,3,3,'#ffd86b')+O(108,149,3,3,'#5ff0c8'),arms:arms('#f2f4ff'),nowhisk:1,
 front:`<ellipse cx="100" cy="80" rx="80" ry="68" fill="#8fe3ff" fill-opacity=".16" stroke="${INK}" stroke-width="8"/><ellipse cx="100" cy="80" rx="80" ry="68" fill="none" stroke="#f2f4ff" stroke-width="3.6"/>`+L('M38 62Q46 36 72 26',5,'rgba(255,255,255,.75)')+L('M33 76L34 71',5,'rgba(255,255,255,.75)')}),
detective:()=>yo({stand:1,noears:1,tail:STC,mark:'',eye:{lid:7,tilt:3},body:suit('#8a5a3c',P('M96 126H104V178H96Z','rgba(50,20,10,.35)')+P('M60 158H140V165H60Z','#5b3727'))+O(91,150,2.4,2.4,INK)+O(109,150,2.4,2.4,INK)+cel('M64 130Q100 148 136 130L144 148Q100 164 56 148Z','#a8734c',L('M70 130L64 152M86 136L82 158M100 138V160M114 136L118 158M130 130L136 152',1.6,'#6f4730'),3),
 arms:L('M150 152L166 168',9)+L('M150 152L166 168',4.4,'#5b3727')+`<circle cx="164" cy="136" r="17" fill="#bff0ff" fill-opacity=".45" stroke="${INK}" stroke-width="7"/><circle cx="164" cy="136" r="17" fill="none" stroke="#ffcf5c" stroke-width="3.2"/>`+L('M154 132Q157 125 164 124',3,'#fff')+arms('#8a5a3c').replace('scale(-1 1)','scale(-1 1) translate(-6 -2)'),
 front:HATEARS+cel('M44 76C44 46 66 30 100 30C134 30 156 46 156 76Q100 58 44 76Z','#a8734c',L('M60 40V80M80 30V80M100 28V80M120 30V80M140 40V80M40 46H160M40 60H160',1.6,'#6f4730')+P('M118 28L160 38V84H130Z','rgba(50,20,10,.25)'))+cel('M40 80Q100 54 160 80Q150 86 140 82Q100 66 60 82Q50 86 40 80Z','#8a5a3c','',3)+S('M88 28Q100 16 112 28Q106 36 100 30Q94 36 88 28Z','#8a5a3c',3)}),
dragon:()=>yo({stand:1,noears:1,nowhisk:1,mouth:'grin',mark:'',eye:{lid:6,tilt:4},tail:cel('M122 168C152 178 168 158 164 134L156 132L176 108L190 136L180 137C184 166 160 190 122 184Z','#22b8a0',P('M150 100H200V137H150Z','#ffd86b')+P('M124 184Q166 188 180 140V200H124Z','rgba(0,40,70,.3)')),
 behind:both(cel('M70 138C48 116 26 118 10 128C18 132 20 138 18 146C26 144 32 148 34 156C42 152 50 154 56 160Z','#ff8a4a',P('M70 150Q30 140 10 134V170H70Z','rgba(120,0,40,.25)'))),
 body:suit('#22b8a0',O(100,158,20,24,'#ffe9a8')+L('M82 148H118M80 158H120M82 168H118',2.2,'#d9b24a')),arms:arms('#22b8a0'),
 front:both(cel('M62 40C50 34 44 20 48 6C56 16 68 22 80 28Z','#ffe9a8','',3))+S('M90 26L100 6L110 26Z','#ff8a4a',3)
 +`<path fill-rule="evenodd" d="M100 24C52 24 26 56 28 94C30 126 58 144 100 144C142 144 170 126 172 94C174 56 148 24 100 24ZM100 60C130 60 152 74 152 98C152 120 130 133 100 133C70 133 48 120 48 98C48 74 70 60 100 60Z" fill="#22b8a0" stroke="${INK}" stroke-width="3.2"/>`
 +both(S('M70 67L76 78L82 63Z','#fff',2.2)+O(66,46,8,9,'#fff')+O(68,47,4,6,INK)+O(66,44,1.8,2.2,'#fff'))+L('M86 40V42M114 40V42',3.4,'#0f7f70')}),
};
const fs=require('fs'),css=fs.readFileSync('/home/user/mochiguard/firmware/web/fonts.css','utf8');
const soft='<svg style="position:absolute;width:0;height:0"><filter id=soft x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation=6 /></filter></svg>';
const svg=(k,w,vb='0 -8 200 206')=>`<svg class=k viewBox="${vb}" width="${w}">${F[k]()}</svg>`;
module.exports={G,BODY,EARS,Y,N,STC,arms,both,SITC,cel,st,yo,MOUTH,YM,F,svg,css,soft,star,S,P,L,O,INK};
if(require.main===module){
const list=[['plain','Yoru','Just the cat'],['thunder','Thunder','From Rai'],['ninja','Shadow ninja','From Kage'],['hacker','Hacker','From Pixel'],['galaxy','Galaxy fur','From Goma'],['ronin','Ronin','From Jin'],['boba','Boba barista','New'],['samurai','Samurai','New'],['shrine','Shrine guardian','New'],['astronaut','Astronaut','New'],['detective','Detective','New'],['dragon','Dragon onesie','New']];
const html=`<meta charset=utf8><style>${css}body{margin:0;width:760px;background:#10161f;font-family:Nunito;color:#e9ecf5}main{padding:20px;display:grid;grid-template-columns:repeat(3,1fr);gap:14px}
.c{background:radial-gradient(circle at 50% 40%,#3b2d68,#1c2534 70%);border:1px solid #35405a;border-radius:18px;text-align:center;padding:12px 4px 14px}.k{overflow:visible}h2{font:600 24px Fredoka;color:#ffc45c;margin:4px 0 0}p{margin:0;font-size:17px;color:#5fe0cc}</style>${soft}<main>${list.map(([k,n,t])=>`<div class=c>${svg(k,196)}<h2>${n}</h2><p>${t}</p></div>`).join('')}</main>`;
if(require.main===module){
fs.writeFileSync(__dirname+'/c3.html',html);
(async()=>{const b=await require('playwright').chromium.launch();const p=await b.newPage({viewport:{width:760,height:900},deviceScaleFactor:2});await p.goto('file:///tmp/cats/c3.html');await p.evaluate(()=>document.fonts.ready);await p.screenshot({path:__dirname+'/outfits.png',fullPage:true});await b.close()})()}
}
