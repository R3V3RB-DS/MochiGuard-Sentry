// The cat as a puppet: any coat, any outfit, any stage, any pose. Everything is drawn in a box of 200 by 200 with the feet at y 186.
const fs=require('fs');
// The drawings of the first outfits, loaded so that they give their parts instead of a finished cat, in the colours of the coat.
let src=fs.readFileSync(__dirname+'/../cats3.js','utf8').split('if(require.main===module)')[0].split('\n').filter(l=>!/^const (fs|svg|soft)=|^module|^const css/.test(l)).join('\n');
src=src.replace(/const fs=require[^\n]*\n/,'\n')
 .replace(/^const yo=.*$/m,'const yo=(o,c)=>({o:Object.assign({mouth:"smirk",mark:null},o),c:c||{}});')
 .replace(/^const SITC=(.*);$/m,'const SITC=()=>Y.dog?out.DOG.tail():$1;').replace(/^const STC=(.*);$/m,'const STC=()=>Y.dog?out.DOG.tail():$1;').replace(/^const HATEARS=(.*);$/m,'const HATEARS=()=>Y.dog?out.DOG.hatEars():$1;').replace(/^const YM=/m,'const YM=()=>Y.mark||\'\';const YM0=()=>')
 .replace(/:SITC\b/g,':SITC()').replace(/:STC\b/g,':STC()').replace(/([+:])HATEARS/g,'$1HATEARS()').replace(/\+YM\+/g,'+YM()+')
 .replace(/const comet=.*$/m,"const comet=(d,b)=>cel(d,Y.tail[0],P('M150 60H204V'+b+'H150Z',Y.tail[1])+P(`M150 ${b-3}H204V${b+15}H150Z`,Y.tail[2])+P('M124 184Q170 186 182 130L204 200H124Z',Y.sh));")
 .replace(/^const suit=/m,'const sitsuit=(c,inn)=>cel("M66 126C55 143 52 157 55 169Q78 176 100 176Q122 176 145 169C148 157 145 143 134 126Z",c,inn+P("M52 163Q100 176 148 163V182H52Z","rgba(20,0,50,.2)"),3);const suit=(c,inn)=>Y.wear?sitsuit(c,inn):suit0(c,inn);const suit0=')
 .replace(/^const arms=.*$/m,'const arms=(c,p)=>{G.arm=[c,p];return G.r2?"":G.raise?armL(c,p):both(armL(c,p))};');
const A={};new Function('out','require',src+'\nObject.assign(out,{INK,S,P,L,O,OI,both,cel,star,eye,shine,NOSE,MOUTH,whisk,EARS,HEADS,BODY,G,pearl,st,bolt,Y,SITC,STC,HATEARS,armL,arms,raised,suit,cup,flame,yo,F});')(A,require);
const DOG=require('./dogs.js')(A,A.Y,A.both);A.DOG=DOG;
const {INK,S,P,L,O,OI,both,cel,star,NOSE,MOUTH,whisk,EARS,HEADS,BODY,G,pearl,st,Y,SITC,STC,HATEARS,arms,suit,yo,F,raised}=A;
const sin=Math.sin,cos=Math.cos,abs=Math.abs,TAU=2*Math.PI;
const g=(t,s)=>`<g transform="${t}">${s}</g>`,op=(o,s)=>`<g opacity="${o}">${s}</g>`;
MOUTH.sad=()=>L('M100 113V117M89 124Q100 114 111 124',2.8);MOUTH.wavy=()=>L('M100 113V117M86 121Q91 116 96 121Q100 125 104 121Q109 116 114 121',2.8);
MOUTH.pout=()=>L('M100 113V116M90 122Q100 115 110 122',2.8)+both(O(57,114,9,6,'#ff7fae','opacity=".55"'));
MOUTH.hiss=()=>S('M80 117Q100 108 120 117Q121 134 100 135Q79 134 80 117Z','#8d2548',2.8)+P('M85 115.5L89 125L94 113.5Z','#fff')+P('M115 115.5L111 125L106 113.5Z','#fff')+P('M88 132Q100 124 112 132Q106 134 100 134Q94 134 88 132Z','#ff7f9c');
MOUTH.oh=()=>S('M100 114Q107 114 107 121Q107 128 100 128Q93 128 93 121Q93 114 100 114Z','#8d2548',2.8);
MOUTH.ouch=()=>L('M84 122L90 117L96 122L102 117L108 122L114 117',3);
MOUTH.yawn=()=>S('M100 111Q116 111 115 124Q114 137 100 137Q86 137 85 124Q84 111 100 111Z','#8d2548',2.8)+P('M91 133Q100 124 109 133Q105 136 100 136Q95 136 91 133Z','#ff7f9c')+P('M91 113.5L94 121L97 112.6ZM109 113.5L106 121L103 112.6Z','#fff');

// ---- coats. All of them share one outline, so on the card they share one drawing with colours of their own.
const N='rgba(10,3,45,.38)',N2='rgba(30,20,80,.26)';
const dia=(c,s)=>P('M100 44L108 62L100 80L92 62Z',c)+(s?st([[76,66,4.5,s],[124,66,4.5,s]]):'');
const stripes=c=>both(P('M36 88L58 92L37 98ZM36 104L56 105L40 113Z',c))+P('M96 46H104L101 70H99ZM80 47H88L88 64H86ZM112 47H120L114 64H112Z',c);
const bands=c=>P('M52 138L70 144L52 150ZM50 156L68 160L50 166ZM148 138L130 144L148 150ZM150 156L132 160L150 166Z',c);
const COATS=[
 {n:'Yoru',s:'Night sky cat',fur:'#4a3a9c',belly:'#7a66d8',inear:'#8f6bff',eye:['#ff9d3c','#fff08a'],nose:'#c9b6ff',tail:['#6d57d6','#ffd86b','#5fe0ff'],mark:dia('#ffd86b','#fff')},
 {n:'Rai',s:'Thunder cat',fur:'#28409c',belly:'#4f86e8',inear:'#35d6ff',eye:['#1f9dff','#c8f6ff'],nose:'#9fe8ff',tail:['#2f5fd0','#35d6ff','#ffe25a'],mark:P('M106 44L84 66H98L92 84L116 60H102L114 44Z','#35d6ff')},
 {n:'Kage',s:'Shadow cat',fur:'#352a5c',belly:'#5b4a92',inear:'#c38bff',eye:['#ff5fd2','#ffd0f4'],nose:'#c9b6ff',tail:['#3f3270','#c38bff','#ff4f8f'],mark:P('M100 48Q88 58 92 72Q82 62 88 48ZM100 48Q112 58 108 72Q118 62 112 48Z','#c38bff')},
 {n:'Pixel',s:'Computer cat',fur:'#6a55cf',belly:'#a694f4',inear:'#c9b6ff',eye:['#12c9a0','#c8ffd9'],nose:'#e0d4ff',tail:['#6a55cf','#5ff0c8','#5ff0c8'],mark:P('M88 47H94V60H88ZM97 47H103V70H97ZM106 47H112V60H106Z','#5ff0c8')},
 {n:'Goma',s:'Galaxy cat',fur:'#332878',belly:'#5a47bd',inear:'#ff8fd0',eye:['#8b5cf6','#ff9fe0'],nose:'#ff9fd0',tail:['#4b3aa6','#ff9fe0','#5fe0ff'],mark:O(62,60,28,14,'#8b5cf6','opacity=".7"')+O(140,58,28,14,'#ff6fc4','opacity=".55"')+st([[100,58,7,'#ffd86b'],[72,64,4],[128,66,4],[54,76,3],[147,78,3]]),bm:st([[70,150,4],[130,154,4,'#ffd86b'],[66,166,3],[134,168,3]])},
 {n:'Jin',s:'Wandering cat',fur:'#8c4a35',belly:'#d99a72',inear:'#ffb45c',eye:['#e8452f','#ffc35c'],nose:'#f2c9b0',tail:['#8c4a35','#f2c9a0','#c96a44'],mark:P('M92 46H108L104 62H96Z','#d99a72')+L('M117 74L131 122',3,'#ffd0c4')},
 {n:'Tora',s:'Tiger cat',fur:'#f08c2e',belly:'#ffe2b0',inear:'#ffc9a0',eye:['#2f9e4f','#d9ff8a'],nose:'#ff8f9c',tail:['#f08c2e','#4a2432','#ffe2b0'],mark:stripes('#4a2432'),bm:bands('#4a2432'),sh:N2},
 {n:'Yuki',s:'Snow cat',fur:'#e6ecfb',belly:'#ffffff',inear:'#ffb9d4',eye:['#2f8fe8','#a8f0ff'],nose:'#ff9fb8',tail:['#dbe4fa','#a8d4ff','#ffffff'],mark:P('M100 50L103 58L111 54L107 62L115 65L107 68L111 76L103 72L100 80L97 72L89 76L93 68L85 65L93 62L89 54L97 58Z','#a8d4ff'),sh:'rgba(60,70,150,.22)',whisk:'#8f9cc8'},
 {n:'Kuro',s:'Midnight panther',fur:'#24232f',belly:'#3f3d52',inear:'#5a5672',eye:['#3fd07a','#e4ff8a'],nose:'#7a7694',tail:['#24232f','#4a475f','#24232f'],mark:P('M86 46Q100 58 114 46Q108 66 100 70Q92 66 86 46Z','#353345'),sh:'rgba(0,0,10,.45)'},
 {n:'Sakura',s:'Blossom cat',fur:'#ff9ec4',belly:'#ffe3ee',inear:'#ff6f9f',eye:['#d9488f','#ffd0ea'],nose:'#e8557f',tail:['#ff9ec4','#ffffff','#ff6f9f'],mark:[0,72,144,216,288].map(a=>g(`translate(100 62) rotate(${a})`,P('M0 0Q-7 -8 0 -15Q7 -8 0 0Z','#fff'))).join('')+O(100,62,3,3,'#ffd86b'),sh:'rgba(150,30,110,.24)'},
 {n:'Sora',s:'Sky cat',fur:'#58b2ee',belly:'#e4f7ff',inear:'#bfeaff',eye:['#2f5fd0','#8fe0ff'],nose:'#fff',tail:['#58b2ee','#ffffff','#a8e0ff'],mark:O(100,60,14,7,'#fff')+O(90,63,8,5,'#fff')+O(111,63,9,5,'#fff'),sh:'rgba(20,40,140,.25)'},
 {n:'Hana',s:'Calico cat',fur:'#fff3e2',belly:'#ffffff',inear:'#ffb9c4',eye:['#d98a2c','#ffe68a'],nose:'#ff8f9c',tail:['#fff3e2','#3f3038','#f0964a'],mark:P('M30 40H88Q90 72 66 82Q44 84 30 100Z','#f0964a')+P('M170 40H116Q112 62 130 70Q152 74 170 92Z','#3f3038'),bm:P('M50 130H78Q80 152 56 160H50Z','#3f3038')+P('M150 140H128Q124 160 150 172Z','#f0964a'),sh:'rgba(110,60,90,.22)',whisk:'#a99aa8'},
 {n:'Mika',s:'Siamese cat',fur:'#f2e2c8',belly:'#fff4e2',paw:'#6b4a44',inear:'#a87a70',eye:['#2f7fe8','#a8e4ff'],nose:'#4a3230',tail:['#6b4a44','#54383a','#6b4a44'],mark:O(100,104,44,36,'#6b4a44')+O(100,72,16,22,'#6b4a44'),lid:'#6b4a44',ear:'#6b4a44',sh:'rgba(90,40,60,.22)',whisk:'#c9b0a0'},
 {n:'Hono',s:'Fire cat',fur:'#cf3a2e',belly:'#ffa04c',inear:'#ffb35c',eye:['#ff8a1e','#fff3a0'],nose:'#ffd0a0',tail:['#e2502e','#ffd84c','#ff9a3c'],mark:P('M100 82Q84 78 88 62Q92 66 94 60Q94 50 102 42Q102 54 110 58Q116 74 100 82Z','#ffb02e')+P('M100 80Q93 76 97 68Q100 62 104 68Q107 76 100 80Z','#fff08a')},
 {n:'Matcha',s:'Tea garden cat',fur:'#7fb45c',belly:'#e4f2c4',inear:'#d9f0a8',eye:['#5a4a2c','#d9c47a'],nose:'#4f7a3c',tail:['#7fb45c','#e4f2c4','#5a8f40'],mark:g('translate(100 64)',P('M0 -18Q14 -8 0 14Q-14 -8 0 -18Z','#4f8a3a')+L('M0 -14V12',1.8,'#a8d47c')),sh:'rgba(20,50,40,.28)'},
 {n:'Zombi',s:'Zombie cat',fur:'#6f9f94',belly:'#a8c9b8',inear:'#c98fb0',eye:['#c9e84c','#fbffd0'],nose:'#4a6a70',tail:['#6f9f94','#a8c9b8','#8f6f9c'],mark:P('M116 44Q142 48 152 66Q136 76 122 66Q114 56 116 44Z','#8f6f9c')+L('M66 56L90 68M70 52L66 62M78 56L74 67M86 60L82 71',2.4,'#3a3050'),bm:L('M60 158L76 164M63 154L61 164M70 157L68 168',2.4,'#3a3050')},
 {n:'Kin',s:'Golden cat',fur:'#f0b52e',belly:'#ffe996',inear:'#fff0b0',eye:['#8b3fd8','#f0b8ff'],nose:'#fff3c4',tail:['#f0b52e','#fff6c8','#ff9a2e'],mark:star(100,62,15,'#fff')+st([[74,68,5,'#fff6c8'],[126,68,5,'#fff6c8']]),sh:'rgba(150,50,20,.28)',whisk:'#fff3c4'},
 {n:'Robo',s:'Robot cat',fur:'#8a9ab8',belly:'#c4d0e4',inear:'#5fe0ff',eye:['#00b8ff','#d0fbff'],nose:'#ff5c6d',tail:['#8a9ab8','#ff5c6d','#5fe0ff'],mark:P('M99 46H101V82H99Z','#4f5c7a')+S('M90 54H110V66H90Z','#2f3a58',1.6)+P('M93 57H96V63H93ZM98.500 57H101.500V63H98.500ZM104 57H107V63H104Z','#5ff0a8')+O(56,78,2.6,2.6,'#4f5c7a')+O(144,78,2.6,2.6,'#4f5c7a'),bm:O(64,150,2.4,2.4,'#4f5c7a')+O(136,150,2.4,2.4,'#4f5c7a'),sh:'rgba(20,20,70,.3)'},
 {n:'Tux',s:'Smart cat',fur:'#2b2a3a',belly:'#ffffff',paw:'#ffffff',inear:'#ff9fb8',eye:['#e8b02e','#fff3a0'],nose:'#ff8fa8',tail:['#2b2a3a','#ffffff','#2b2a3a'],mark:P('M100 60Q112 84 124 104Q134 130 100 136Q66 130 76 104Q88 84 100 60Z','#fff')},
 {n:'Umi',s:'Mermaid cat',fur:'#2fae9e',belly:'#c4fbe8',inear:'#ff9fc4',eye:['#e0559c','#ffe0f4'],nose:'#ffb0c8',tail:['#2fae9e','#b48bff','#7ff2d8'],mark:both([[60,58],[74,52],[66,68]].map(p=>L(`M${p[0]-6} ${p[1]}Q${p[0]} ${p[1]+7} ${p[0]+6} ${p[1]}`,2.4,'#b9fbe8')).join(''))+star(100,60,9,'#ffd0e8')},
 {n:'Neon',s:'Neon city cat',fur:'#2446b8',belly:'#38b6f0',inear:'#ff3fa4',eye:['#ff1f8a','#ffb0e0'],nose:'#ff6fb8',tail:['#2446b8','#ff3fa4','#3fe8ff'],mark:P('M100 44L108 58L118 50L114 68L126 66L108 82L100 72L92 82L74 66L86 68L82 50L92 58Z','#3fe8ff')+both(P('M36 92L58 96L42 101ZM40 108L58 106L48 116Z','#ff3fa4')),bm:both(P('M54 142L70 147L54 152Z','#3fe8ff')),whisk:'#9ff4ff'},
 {n:'Vex',s:'Laser eye cat',fur:'#241d4f',belly:'#1f8a9c',inear:'#ff2f74',eye:['#ff1836','#ff9a6c'],nose:'#ff5c8a',tail:['#241d4f','#24c4c9','#ff2f74'],mark:L('M100 46V58L88 68M100 58L112 68M76 54V64L66 70M124 54V64L134 70',2.6,'#24c4c9')+both(O(88,69,2.8,2.8,'#24c4c9')+O(66,71,2.8,2.8,'#24c4c9')),bm:L('M60 144H72L78 150M140 144H128L122 150',2.4,'#24c4c9'),whisk:'#7fe8ea'},
 {n:'Echo',s:'Data ghost cat',fur:'#123a3c',belly:'#1f6a5c',inear:'#5fffa8',eye:['#18e07a','#eaffd0'],nose:'#8affc4',tail:['#123a3c','#5fffa8','#c8ffe4'],mark:[[74,52,3],[84,48,5],[94,46,3],[104,46,6],[114,48,3],[124,52,4]].map(([x,y,n])=>[...Array(n)].map((_,i)=>P(`M${x-1.6} ${y+i*5}h3.4v3.2h-3.4Z`,i==n-1?'#e4ffe8':'#5fffa8')).join('')).join(''),bm:[[60,146],[60,152],[138,146],[138,152],[138,158]].map(([x,y])=>P(`M${x} ${y}h3.4v3.2h-3.4Z`,'#5fffa8')).join(''),whisk:'#a8ffd4'},
 {n:'Blade',s:'Steel street cat',fur:'#3b3f52',belly:'#d5dae8',inear:'#7a5f7c',eye:['#1f9dff','#ffe25a'],nose:'#ff8fa0',tail:['#3b3f52','#20222e','#8b93ac'],mark:P('M100 46L116 48L110 70L100 82L90 70L84 48Z','#20222e')+P('M100 54L106 58L100 74L94 58Z','#8b93ac')+both(P('M38 86L60 90L46 96ZM40 102L58 102L48 112Z','#20222e'))+O(100,116,24,14,'#d5dae8'),bm:bands('#20222e'),whisk:'#c3cade'},
];
for(const c of COATS){c.sh=c.sh||N;c.paw=c.paw||c.belly}
if(process.env.DOG)COATS.splice(0,COATS.length,...DOG.D);
const wear=i=>{for(const k of Object.keys(Y))delete Y[k];Object.assign(Y,typeof i=='object'?i:COATS[i])};

module.exports={A,G,Y,COATS,wear,F,g,op,sin,cos,abs,TAU,N};
