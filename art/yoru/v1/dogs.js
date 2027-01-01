// The dog: the same puppet, outfits and moves as the cat, with a head, ears, muzzle, tail and coats of its own. Any coat with dog:1 is one.
module.exports=(A,Y,both)=>{const {INK,S,P,L,O,cel,star,st,MOUTH}=A;
const g=(t,s)=>`<g transform="${t}">${s}</g>`;
const HEAD={slim:'M42 86C42 60 64 46 100 46C136 46 158 60 158 86C157 104 138 122 126 132Q114 139 100 139Q86 139 74 132C62 122 43 104 42 86Z'};
const N='rgba(10,3,45,.38)',N2='rgba(60,20,40,.26)';
// ---- ears, for each build: 0 puppy, 1 young, 2 grown, 3 legendary
const fold=k=>{const c=Y.fur,d=Y.ear||Y.tail[1];   // up, and the tip hangs over
 return k==0?cel('M40 86C30 66 32 50 46 44C60 46 72 54 80 66Z',c,'')+cel('M46 43C30 40 16 50 14 72C22 82 34 82 44 74C52 66 56 54 58 46Q52 43 46 43Z',d,P('M10 66Q30 84 56 60V90H10Z',Y.sh))
  :cel('M46 82C40 56 44 38 56 30C70 34 82 44 90 58Z',c,P('M56 70C54 56 56 48 62 42C70 46 76 52 80 60Z',Y.inear))+cel('M57 29C42 22 24 30 20 54C28 66 42 66 52 57C62 50 68 42 70 35Q64 30 57 29Z',d,P('M14 50Q36 68 70 42V76H14Z',Y.sh))};
const flop=k=>{const d=Y.ear||Y.tail[1];           // hanging beside the face
 return cel(k==0?'M66 50C44 40 24 54 17 80C12 102 18 122 32 125C46 124 49 104 51 88C53 72 60 60 66 50Z':'M68 48C46 34 24 46 16 74C9 100 14 128 30 132C46 131 48 108 50 90C52 72 60 60 68 48Z',d,P('M6 104Q30 128 60 92V140H6Z',Y.sh)+P('M50 46C36 48 26 62 23 80C34 66 44 58 60 52Z','rgba(255,255,255,.22)'))};
const point=k=>cel(k==0?'M42 84C30 66 34 46 46 40C60 42 74 52 82 64Z':k==1?'M45 82C36 54 38 24 48 10C66 20 82 38 90 58Z':'M44 82C34 56 36 30 48 16C68 24 84 40 92 58Z',Y.fur,P(k==0?'M48 74C42 64 43 54 48 50C56 52 64 58 69 64Z':'M53 68C47 50 48 36 53 28C66 34 74 44 79 56Z',Y.inear)+(Y.eartip||''));
const K=(k,s)=>k==0?g('translate(46 78) scale(.82) translate(-46 -78)',s):s;
const tall=k=>K(k,cel('M50 78C42 50 44 18 56 -8C72 8 86 34 92 58Z',Y.fur,P('M58 66C52 44 53 24 59 8C70 22 78 40 82 56Z',Y.inear)));                       // cropped, straight up
const bat=k=>K(k,cel('M44 76C30 50 30 20 44 8C60 6 78 28 88 56Z',Y.fur,P('M52 66C42 46 41 28 48 19C60 20 70 38 77 54Z',Y.inear)));                          // wide and round at the top
const big=k=>K(k,cel('M44 80C24 50 22 18 34 0C56 6 80 32 92 58Z',Y.fur,P('M52 67C38 46 34 26 40 14C56 22 70 40 78 56Z',Y.inear)));
const rose=k=>g('translate(58 62) scale(.84) translate(-58 -62)',cel('M58 56C46 40 28 38 16 48C14 56 20 62 28 62C26 70 32 76 42 78Q54 72 64 60Z',Y.ear||Y.tail[1],P('M22 52Q36 50 46 66L30 72Z',Y.sh)));      // small, laid back
const button=k=>K(k,cel('M60 44C44 36 28 44 26 64C28 78 38 86 46 88C54 78 60 64 66 52Z',Y.ear||Y.tail[1],P('M22 72Q44 80 62 56V92H22Z',Y.sh)));
const puffs=(a,c,sh)=>a.map(p=>O(p[0],p[1],p[2]+1.700,p[2]+1.700,INK)).join('')+a.map(p=>O(p[0],p[1],p[2],p[2],c)).join('')+a.map(p=>L(`M${p[0]-p[2]*.45} ${p[1]+p[2]*.1}q${p[2]*.4} ${p[2]*.55} ${p[2]*.8} 0`,1.7,sh)).join('');
const curls=k=>K(k,puffs([[42,66,13],[33,80,14],[28,97,15],[32,115,14],[44,106,10]],Y.ear||Y.fur,Y.curl));
const top=k=>puffs([[66,46,13],[134,46,13],[82,36,15],[118,36,15],[100,30,17],[100,46,14]],Y.fur,Y.curl);
const prick=k=>K(k,cel('M46 80C38 52 40 26 52 10C70 22 84 40 92 58Z',Y.fur,P('M54 67C49 48 50 34 56 23C68 33 75 44 80 56Z',Y.inear)));
const long=k=>K(k,puffs([[42,120,11],[28,122,11],[34,108,12]],Y.ear||Y.fur,Y.sh)+cel('M66 52C44 44 24 60 20 84C16 104 22 120 34 122C48 120 50 102 52 88C54 72 60 62 66 52Z',Y.ear||Y.tail[1],P('M10 100Q32 116 60 88V130H10Z',Y.sh)+L('M36 74Q30 92 34 108M44 70Q40 88 42 104',2,Y.sh)));
const silk=k=>K(k,cel('M46 78C36 56 38 32 50 20C66 28 80 42 90 58Z',Y.fur,P('M54 68C48 50 50 38 55 31C66 38 74 46 79 56Z',Y.inear)))+cel('M52 62C34 74 26 96 30 122C36 118 38 122 40 130C44 122 48 122 52 128C52 110 54 90 62 76Z',Y.fur,P('M26 100Q44 112 60 90V136H26Z',Y.sh));
const anten=k=>K(k,cel('M46 76L42 34L56 26L86 54Z',Y.fur,P('M53 64L50 40L57 36L74 53Z',Y.inear)))+L('M49 31V14',3)+O(49,11,6,6,INK)+O(49,11,4.2,4.2,Y.eye[0]);
const EAR={flop,prick,long,silk,anten,point,fold,tall,bat,big,rose,button,curls},LOW={flop:1,rose:1,button:1,curls:1,long:1,silk:1};
const ear=k=>(EAR[Y.ears]||fold)(k);
// hats and hoods: the same ears where they come out from under it
const hatEars=()=>Y.wear?'':both(LOW[Y.ears]?ear(2):g('translate(50 54) scale(.8) translate(-50 -66)',ear(2)));
// ---- a thick tail that curls up over the back
const T1='M128 180C154 186 176 172 184 150C192 128 184 106 164 102C146 100 136 116 144 128C150 136 162 134 163 124C170 130 166 146 154 152C144 156 134 156 124 160Z';
const TAIL={
 curl:()=>cel(T1,Y.tail[0],P('M176 158C196 128 184 98 160 100C140 102 134 118 144 129C150 136 162 134 163 124C172 128 170 142 176 158Z',Y.tail[1])+P('M124 186Q168 190 184 150L204 196H124Z',Y.sh))+L('M176 150L170 146M181 138L174 136',2.2),
 long:()=>cel('M112 150C130 136 168 134 184 146C196 156 196 172 188 181H112Z',Y.tail[0],P('M112 168H200V190H112Z',Y.sh)+P('M112 176H200V190H112Z',Y.belly))+cel('M170 184C168 172 174 166 182 166C191 166 194 174 192 185C186 188 176 188 170 184Z',Y.paw,'',3)+L('M179 181V185M185 181V185',2)+cel('M184 152C194 150 202 140 200 124C206 130 212 148 196 162Z',Y.tail[0],''),
 shag:()=>cel('M126 180C150 192 178 184 190 164C198 148 196 130 188 116C184 122 180 122 176 118C178 128 172 132 166 130C168 142 160 146 154 144C156 156 146 162 124 160Z',Y.tail[0],P('M124 186Q168 194 194 150L204 196H124Z',Y.sh)+P('M186 110H204V150Q190 134 176 140Z',Y.tail[1])),
 bot:()=>L('M128 176Q150 178 158 158Q164 142 158 130',9)+L('M128 176Q150 178 158 158Q164 142 158 130',3.6,'#c4d0e4')+S('M150 128L166 134L170 114L160 118L156 104L146 116Z',Y.tail[1],2.6),
 stub:()=>cel('M128 176C136 178 148 174 154 164C158 154 148 148 142 154C138 160 134 162 126 162Z',Y.tail[0],P('M128 180L160 160V184Z',Y.sh)),
 whip:()=>cel('M128 182C158 188 178 172 180 150C181 134 174 124 180 110C172 114 166 126 168 140C170 158 156 168 126 168Z',Y.tail[0],P('M160 100H190V130H160Z',Y.tail[1])+P('M124 188Q168 190 184 150L204 196H124Z',Y.sh)),
 bush:()=>cel('M128 182C158 192 184 176 188 148C190 126 182 108 166 98C168 108 162 112 156 110C160 120 154 126 148 126C154 142 146 156 124 162Z',Y.tail[0],P('M150 90H196V128Q170 116 150 134Z',Y.tail[1])+P('M124 188Q168 194 190 146L204 196H124Z',Y.sh)),
 pom:()=>L('M128 176Q156 176 164 140',10)+L('M128 176Q156 176 164 140',4.6,Y.fur)+puffs([[156,128,11],[174,130,11],[165,116,13]],Y.fur,Y.curl)};
const tail=()=>(TAIL[Y.dt]||TAIL.curl)();
// ---- the face
const MUZ={
 std:()=>O(100,117,27,17.500,Y.muzzle)+O(100,106,16,14,Y.muzzle),
 long:()=>P('M90 84H110Q116 104 124 114Q124 134 100 135Q76 134 76 114Q84 104 90 84Z',Y.muzzle),
 mask:()=>P('M100 88Q126 90 130 112Q130 134 100 135Q70 134 70 112Q74 90 100 88Z',Y.muzzle)+L('M84 91Q100 84 116 91',2.4,Y.fold||Y.sh)+L('M90 85Q100 80 110 85',2.200,Y.fold||Y.sh),
 shag:()=>S('M100 98Q82 98 74 108Q68 122 72 138L80 132L84 146L92 137L100 149L108 137L116 146L120 132L128 138Q132 122 126 108Q118 98 100 98Z',Y.muzzle,2.4),
 bot:()=>S('M78 104H122Q130 104 130 112V126Q130 134 122 134H78Q70 134 70 126V112Q70 104 78 104Z',Y.muzzle,2.6)+both(O(76,110,1.8,1.8,INK)+O(76,128,1.8,1.8,INK)),
 jowl:()=>S('M100 104Q74 100 66 118Q62 138 80 139Q92 139 100 128Q108 139 120 139Q138 138 134 118Q126 100 100 104Z',Y.muzzle,2.8)+L('M86 93Q100 86 114 93',2.4,Y.fold||Y.sh)+L('M90 86.500Q100 81 110 86.500',2.2,Y.fold||Y.sh)};
const muzzle=()=>(MUZ[Y.muz]||MUZ.std)();
const NOSE=c=>S('M90 104Q90 99 100 99Q110 99 110 104Q110 110 100 113Q90 110 90 104Z',c,2.2)+O(96,102.500,3.4,1.7,'#fff','opacity=".75"');
const lick='M103 119H114Q116 134 108.500 134Q101 134 103 119Z';
const M={smirk:()=>S(lick,'#ff7f9c',2.4)+L('M108.500 121V128',1.8,'#d94f78')+L('M100 113V118Q93 124 84 118M100 118Q108 124 117 117',2.8),
 calm:()=>L('M100 113V118Q93 123 86 118M100 118Q107 123 114 118',2.8),
 flat:()=>L('M100 113V118M88 121Q94 117 100 118Q106 117 112 121',2.8),
 grin:()=>S('M81 116Q100 122 119 116Q119 136 100 136Q81 136 81 116Z','#8d2548',2.6)+S('M90 126Q100 120 110 126Q112 142 100 142Q88 142 90 126Z','#ff7f9c',2.2)+L('M100 126V134',1.8,'#d94f78')+P('M83 117.500L87 124L91 119ZM117 117.500L113 124L109 119Z','#fff')};
const extra=()=>(Y.tuft?S('M84 48Q90 34 100 40Q108 32 116 46Q110 54 100 52Q92 56 84 48Z',Y.fur,2.6):'')+(Y.bow?both(S('M100 38L80 28Q76 38 80 48Z',Y.bow,2.6))+O(100,38,5,5,INK)+O(100,38,3,3,'#fff'):'');
const brows=()=>Y.brow?both(O(76,72,6,4.200,Y.brow)):'';
// a bulldog's teeth stick out from below
const JM={smirk:()=>L('M84 127Q100 119 116 127',2.8)+S('M88 125.500L90.500 118.500L94 123.500Z','#fff',1.6)+S('M112 125.500L109.500 118.500L106 123.500Z','#fff',1.6)};JM.calm=JM.flat=JM.smirk;
const mouth=(m)=>(Y.muz=='jowl'&&JM[m]||M[m]||MOUTH[m]||M.calm)();
// ---- coats
// hw, hh: how wide and high the head is. bw, bh: the body. All of them drawn on the same bones, so every outfit and move fits.
const eyes2=(c,x=18,y=17,a=.9)=>both(O(74,95,x,y,c));
const D=[
 {n:'Bruno',s:'Bulldog',hw:1.13,hh:.95,bw:1.2,bh:.9,ears:'rose',muz:'jowl',dt:'stub',fur:'#c98a54',belly:'#fff6ea',muzzle:'#fff6ea',inear:'#ffb9a8',eye:['#d9822c','#ffe08a'],nose:'#33212c',tail:['#c98a54','#c98a54','#fff'],scarf:'#e8543f',ear:'#a86c3c',fold:'#8a5434',fierce:1,mark:P('M88 44H112L108 92H92Z','#fff6ea'),sh:N2},
 {n:'Remy',s:'French bulldog',hw:1.04,hh:.96,bw:1.06,bh:.86,ears:'bat',muz:'mask',dt:'stub',fur:'#6f7488',belly:'#f4f4fb',muzzle:'#4a4d60',inear:'#ffb0c4',eye:['#e0a02c','#ffee9a'],nose:'#1f1c2a',tail:['#6f7488','#6f7488','#fff'],scarf:'#ff6f9f',fold:'#2f3042',mouthc:1,mark:P('M95 46H105L103 78H97Z','#f4f4fb'),sh:N},
 {n:'Dash',s:'Greyhound',hw:.8,hh:1.02,bw:.8,bh:1.14,head:'slim',ears:'rose',muz:'long',dt:'whip',fur:'#98a2b8',belly:'#ffffff',muzzle:'#ffffff',inear:'#ffb9c4',eye:['#8b5cf6','#e4ccff'],nose:'#262436',tail:['#98a2b8','#98a2b8','#fff'],scarf:'#35c4d6',ear:'#737d96',mark:P('M96 44H104L108 92H92Z','#ffffff'),sh:N},
 {n:'Rex',s:'Doberman',hw:.87,hh:1.02,bw:.92,bh:1.1,head:'slim',ears:'tall',muz:'long',dt:'stub',fur:'#2b2834',belly:'#c4763a',muzzle:'#c4763a',inear:'#7a5666',eye:['#e8542c','#ffc46a'],nose:'#121018',tail:['#2b2834','#2b2834','#fff'],scarf:'#e8324f',brow:'#c4763a',mark:'',fierce:1,sh:'rgba(0,0,10,.4)'},
 {n:'Hoshi',s:'Shiba',ears:'point',dt:'curl',fur:'#ef9a3a',belly:'#fff0d2',muzzle:'#fff0d2',inear:'#ffd9c0',eye:['#3a7bff','#a8ecff'],nose:'#3b2030',tail:['#ef9a3a','#fff0d2','#5fe0ff'],scarf:'#e8433f',brow:'#fff0d2',mark:both(P('M34 100C48 92 58 106 72 112L100 140H34Z','#fff0d2')),sh:N2},
 {n:'Kita',s:'Husky',ears:'point',dt:'bush',fur:'#4f6488',belly:'#ffffff',muzzle:'#ffffff',inear:'#ffb9c8',eye:['#1f9dff','#c8f6ff'],nose:'#262436',tail:['#4f6488','#ffffff','#a8d4ff'],scarf:'#1f9dff',brow:'#ffffff',mark:both(P('M36 92C46 70 78 64 97 80L100 140H36Z','#fff'))+P('M94 46H106L103 80H97Z','#fff'),lid:'#e9eef8',sh:N},
 {n:'Biscuit',s:'Corgi',hw:1.06,hh:.94,bw:1.08,bh:.78,ears:'big',dt:'stub',fur:'#f0a04c',belly:'#ffffff',muzzle:'#ffffff',inear:'#ffc4b0',eye:['#8a4a24','#f0b46a'],nose:'#2e1c26',tail:['#f0a04c','#f0a04c','#fff'],scarf:'#3aa86a',mark:P('M100 44Q92 60 92 90L80 104H120L108 90Q108 60 100 44Z','#fff'),sh:N2},
 {n:'Honey',s:'Labrador',ears:'button',dt:'whip',fur:'#f2cf8a',belly:'#fff4d8',muzzle:'#fff0cc',inear:'#ffc9a0',eye:['#8a4f28','#e8b070'],nose:'#3a2430',tail:['#f2cf8a','#f2cf8a','#fff'],scarf:'#3f8fe8',ear:'#d9a658',mark:'',sh:N2},
 {n:'Fifi',s:'Poodle',hw:.92,hh:.98,bw:.9,bh:1.02,ears:'curls',topk:1,muz:'long',dt:'pom',fur:'#ffe9f2',belly:'#ffffff',muzzle:'#fff8fb',inear:'#ffb9d4',eye:['#c0498f','#ffc8ea'],nose:'#4a2a40',tail:['#ffe9f2','#ffe9f2','#fff'],scarf:'#b48bff',ear:'#ffd3e6',curl:'#e8a4c4',mark:'',sh:'rgba(150,40,110,.2)'},
 {n:'Domino',s:'Dalmatian',ears:'flop',dt:'whip',fur:'#f8f8ff',belly:'#ffffff',muzzle:'#ffffff',inear:'#ffb9c4',eye:['#2f8fe8','#a8f0ff'],nose:'#1f1c2a',tail:['#f8f8ff','#f8f8ff','#fff'],scarf:'#e8324f',ear:'#2f2c3c',mark:[[70,62,7,6],[92,54,5,4.500],[118,58,8,6],[136,70,5,6],[146,92,4,5],[52,78,5,5],[58,118,5,4],[140,120,5,4],[100,72,4,3.6]].map(a=>O(...a,'#2f2c3c')).join(''),bm:[[62,146,5,6],[136,140,6,5],[134,164,4,5],[66,168,4,4]].map(a=>O(...a,'#2f2c3c')).join(''),sh:'rgba(40,40,110,.2)'},
 {n:'Waffles',s:'Pug',hw:1.1,hh:.96,bw:1.08,bh:.82,ears:'button',muz:'mask',dt:'curl',fur:'#ecc794',belly:'#fff0d8',muzzle:'#3a2c38',inear:'#5a4450',eye:['#6b3a20','#d99a5a'],nose:'#16101a',tail:['#ecc794','#ecc794','#fff'],scarf:'#ff9f2e',ear:'#3a2c38',fold:'#a87a50',mark:both(O(72,98,21,20,'#7a5a4c')),lid:'#7a5a4c',lit:1,sh:N2},
 {n:'Pretzel',s:'Dachshund',hw:.86,hh:.94,bw:1.04,bh:.76,head:'slim',ears:'flop',muz:'long',dt:'long',fur:'#8a4a30',belly:'#e8a868',muzzle:'#d99258',inear:'#e8a888',eye:['#e0a02c','#ffe89a'],nose:'#241620',tail:['#8a4a30','#8a4a30','#fff'],scarf:'#5fc46a',ear:'#5e2f24',brow:'#e8a868',mark:'',sh:N2},
 {n:'Major',s:'German shepherd',hw:.98,bw:1,bh:1.06,ears:'prick',muz:'long',dt:'bush',fur:'#b9793f',belly:'#e8bf8a',muzzle:'#33262c',inear:'#7a4a40',eye:['#d98a24','#ffe08a'],nose:'#120e16',tail:['#b9793f','#33262c','#fff'],scarf:'#3f8f5a',brow:'#e8bf8a',mark:P('M30 40H170V74Q136 66 112 76L100 92L88 76Q64 66 30 74Z','#33262c'),bm:P('M130 120H160V180H128Z','#33262c'),sh:N2},
 {n:'Skye',s:'Border collie',ears:'fold',dt:'shag',fur:'#262434',belly:'#ffffff',muzzle:'#ffffff',inear:'#c98fa0',eye:['#2f9e8f','#b0ffe0'],nose:'#33212c',tail:['#262434','#ffffff','#fff'],scarf:'#3fb8f0',ear:'#3a3750',mark:P('M100 44Q88 60 92 92L78 104H122L108 92Q112 60 100 44Z','#fff'),sh:'rgba(0,0,10,.4)'},
 {n:'Sunny',s:'Golden retriever',hw:1.02,ears:'flop',dt:'shag',fur:'#e8a84a',belly:'#fff0cc',muzzle:'#fbe3b4',inear:'#ffc9a0',eye:['#7a4424','#e0a868'],nose:'#33202a',tail:['#e8a84a','#fbe3b4','#fff'],scarf:'#e8543f',ear:'#cf8a34',mark:'',tuft:1,sh:N2},
 {n:'Ruby',s:'Cocker spaniel',hw:.96,ears:'long',topk:0,dt:'stub',fur:'#c2562e',belly:'#e88a58',muzzle:'#d97848',inear:'#ffb090',eye:['#8a4a1e','#ffc070'],nose:'#2e161a',tail:['#c2562e','#c2562e','#fff'],scarf:'#ffcf5c',ear:'#99401f',mark:'',tuft:1,sh:N2},
 {n:'Scout',s:'Beagle',ears:'flop',dt:'whip',fur:'#d98a4a',belly:'#ffffff',muzzle:'#ffffff',inear:'#ffb9a8',eye:['#7a4a28','#e8b070'],nose:'#2e1c26',tail:['#3a2c34','#ffffff','#fff'],scarf:'#4fa85a',ear:'#a85c2c',mark:P('M96 44H104L108 92H92Z','#fff'),bm:P('M130 118H160V182H126Z','#3a2c34')+P('M40 118H70V150H56Z','#3a2c34'),sh:N2},
 {n:'Taco',s:'Chihuahua',hw:1,hh:.94,bw:.74,bh:.74,head:'slim',ears:'bat',dt:'whip',fur:'#e0ae7c',belly:'#fff0dc',muzzle:'#fff0dc',inear:'#ffb0b0',eye:['#4a2a24','#c07a50'],nose:'#33202a',tail:['#e0ae7c','#e0ae7c','#fff'],scarf:'#ff5c8a',big:2.5,mark:'',sh:N2},
 {n:'Teddy',s:'Yorkshire terrier',hw:.94,bw:.86,bh:.86,ears:'silk',muz:'shag',dt:'stub',fur:'#c98a48',belly:'#e8b878',muzzle:'#e0a660',inear:'#ffb9a0',eye:['#4a2e24','#b87848'],nose:'#241620',tail:['#4f5a78','#4f5a78','#fff'],scarf:'#4f5a78',mark:'',bow:'#ff4f8f',sh:N2},
 {n:'Jack',s:'Jack Russell',hw:.94,bw:.88,bh:.92,ears:'fold',dt:'stub',fur:'#ffffff',belly:'#ffffff',muzzle:'#ffffff',inear:'#ffc0c0',eye:['#5a3420','#c88850'],nose:'#2a1a24',tail:['#ffffff','#ffffff','#fff'],scarf:'#2f7fe8',ear:'#b0662e',mark:both(P('M36 40H90Q92 70 88 96Q74 122 36 116Z','#c97a3a')),lid:'#c97a3a',sh:'rgba(60,40,120,.22)'},
 {n:'Bruiser',s:'Rottweiler',hw:1.1,bw:1.16,bh:1.02,ears:'button',dt:'stub',fur:'#26222c',belly:'#b86a30',muzzle:'#c07238',inear:'#7a5060',eye:['#b8641e','#ffc060'],nose:'#0f0c14',tail:['#26222c','#26222c','#fff'],scarf:'#ffb02e',ear:'#3a3442',brow:'#c07238',mark:'',fierce:1,sh:'rgba(0,0,10,.4)'},
 {n:'Tank',s:'Staffie',hw:1.12,hh:.96,bw:1.12,bh:.96,ears:'rose',dt:'whip',fur:'#5a6a8c',belly:'#eef2ff',muzzle:'#7a8ab0',inear:'#ffb0bc',eye:['#3f9ed0','#c8f4ff'],nose:'#1e2030',tail:['#5a6a8c','#5a6a8c','#fff'],scarf:'#ff7a3c',ear:'#43506e',mark:P('M94 46H106L102 72H98Z','#eef2ff'),sh:N},
 {n:'Bolt',s:'Robot dog',ears:'anten',muz:'bot',dt:'bot',fur:'#8fa0be',belly:'#5a6a88',muzzle:'#c8d4e8',inear:'#3a4660',eye:['#00b8ff','#d0fbff'],nose:'#ff4f6a',tail:['#8fa0be','#3fe8ff','#5fe0ff'],scarf:'#ff4f6a',paw:'#c8d4e8',mark:P('M99 46H101V90H99Z','#4f5c7a')+S('M84 54H116V68H84Z','#26304a',1.8)+P('M88 58H93V64H88ZM97.500 58H102.500V64H97.500ZM107 58H112V64H107Z','#5ff0a8')+both(O(50,84,2,2,'#4f5c7a')+O(52,112,2,2,'#4f5c7a')),bm:both(O(74,140,2,2,'#4f5c7a'))+S('M88 158H112V174H88Z','#3a4660',2)+P('M92 162H96V170H92ZM98 164H102V170H98ZM104 161H108V170H104Z','#3fe8ff'),fierce:1,sh:N},
 {n:'Fang',s:'Cyber wolf',hw:1.02,bh:1.06,ears:'prick',muz:'long',dt:'bush',fur:'#1c1a38',belly:'#4a3aa0',muzzle:'#3a2f7c',inear:'#ff3fa4',eye:['#ff1f8a','#ffc0e8'],nose:'#3fe8ff',tail:['#1c1a38','#3fe8ff','#fff'],scarf:'#ff3fa4',mark:P('M100 46L110 66L100 86L90 66Z','#3fe8ff')+both(P('M36 100L62 108L38 112ZM40 116L64 114L48 126Z','#3fe8ff')+L('M58 60L74 70',3,'#ff3fa4')),lid:'#2c2858',fierce:1,sh:'rgba(0,0,20,.4)'}];
const MOVES=['idle','look','happy','cheer','wave','alert','fight','angry','sad','dance','hunt','yawn'];  // on a play date
// What a visiting dog can wear on another animal's card: the outfits drawn for it, by their number in FITS, and collars. A collar is one
// drawing with a colour for each number, and the numbers go on after those of the outfits. Only add at the ends.
const WEAR=['h_gamer','h_car','h_castle','h_winter','pirate','hero'];
const COLLARS=[['collar',['Red','#e8324f'],['Blue','#2f8fe8'],['Green','#3aa86a'],['Pink','#ff6fae'],['Purple','#8b5cf6'],['Gold','#ffc23c','#ff5c6d'],['Orange','#ff8a2e'],['Black','#2b2a3a']],
 ['spikes',['Black spiked','#2b2a3a'],['Red spiked','#d8283c'],['Purple spiked','#7a3fe0'],['Neon spiked','#19d3e8'],['White spiked','#f4f4ff'],['Gold spiked','#f0b52e']]];
for(const c of D){c.dog=1;c.paw=c.paw||c.belly}
return {D,MOVES,WEAR,COLLARS,LOW,HEAD,top,extra,ear,hatEars,tail,muzzle,NOSE,mouth,brows,M}};
