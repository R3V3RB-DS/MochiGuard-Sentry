// Puts the clips together into card files, and writes src/core/art.h, which holds the numbers and names the program uses.
// node pack.js names            only writes art.h. DOG=1 makes the scripts work for the dog version, and writes art_dog.h
// node pack.js CLIPS OUT        makes OUT/sentry.pak, sentry2.pak and so on
// node pack.js CLIPS FILE small makes one small file for tests. With GUESTS it is a guests.pak: GUESTS=1 node pack.js CLIPS guests.pak '^dog_' for
//                              dogs on the cat's card, DOG=1 GUESTS=2 node pack.js CLIPS guests.pak '^cat_' for cats on the dog's
const fs=require('fs');const zlib=require('zlib');const {COATS,A:{DOG:{D:DOGS,WEAR,COLLARS}}}=require('./rig.js');const IS=!!+process.env.DOG;const {cutOf,drop}=IS?require('./dress.js'):{};const {FITS}=require('./fits.js');const AC=require('./acts.js').X;const {T,SP}=require('./scenes.js');const {X:FX,FOODS,TOYS,FO}=require('./fx.js');
const themes=Object.keys(T),scenes=Object.keys(SP),acts=Object.keys(AC),fx=Object.keys(FX),fits=['bare',...FITS.map(f=>f[0])];
const fitStage=['bare',...FITS].map((f,i)=>i<2?15:f[2]===undefined?12:1<<f[2]);
const CAT=112;  // where the numbers of the collars start, with some room for more outfits before it
const cap=s=>s.split('_').map(w=>w[0].toUpperCase()+w.slice(1)).join('');
const guests=+process.env.GUESTS||0;let h=0;for(const c of [themes,scenes,acts,fx,fits,(IS?DOGS:COATS).map(c=>c.n),...IS?['dog']:[]].join('|'))h=(Math.imul(h,31)+c.charCodeAt(0))>>>0;
const id=n=>{const a=n.split('_');const k=a[0];if(k=='bg'||k=='ov')return 0x02000000|themes.indexOf(a[1])<<8|(k=='ov'?1:0);
 if(k=='sp'||k=='so')return 0x03000000|scenes.indexOf(a.slice(1).join('_'))<<8|(k=='so'?1:0);
 if(k=='fx')return 0x04000000|fx.indexOf(a.slice(1,-1).join('_'))<<8|+a[a.length-1];
 const worn=f=>{const i=COLLARS.findIndex(c=>c[0]==f);return i<0?fits.indexOf(f):CAT+COLLARS.slice(0,i).reduce((n,c)=>n+c.length-1,0)};
 if(k=='pup')return 0x01000000|+a[1]<<16|+a[2]<<8|acts.indexOf(a[3]);
 if(k=='wear')return 0x07000000|worn(a.slice(1,-3).join('_'))<<16|(+a[a.length-2]<<2|+a[a.length-3])<<8|acts.indexOf(a[a.length-1]);
 if(k=='dog')return 0x05000000|+a[1]<<16|worn(a.slice(2,-2).join('_'))<<9|+a[a.length-2]<<8|acts.indexOf(a[a.length-1]);
 return (guests?4+guests:1)<<24|fits.indexOf(a.slice(1,-2).join('_'))<<16|+a[a.length-2]<<8|acts.indexOf(a[a.length-1])};
const q=s=>JSON.stringify(s.replace(/<br>/g,' '));const c565=c=>{const n=parseInt(c.slice(1),16);return '0x'+((n>>19&31)<<11|(n>>10&63)<<5|n>>3&31).toString(16).toUpperCase().padStart(4,'0')};
const CATF=`constexpr uint32_t cat(int fit, int stage, Act a) { return stage > 2 && !(kFitStage[fit] == 15 || kFitStage[fit] == 8) ? cat(fit, 2, a) : 0x01000000u | uint32_t(fit) << 16 | uint32_t(stage) << 8 | uint32_t(a); }`;
const GUESTD=`// Another animal on a play date, from guests.pak. kind: 1 for a dog. Each breed is a drawing of its own. Outfits and moves by these numbers, size 0 or 1.
constexpr uint32_t guest(int kind, int breed, int fit, int size, Act a) { return uint32_t(4 + kind) << 24 | uint32_t(breed % kDogs) << 16 | uint32_t(fit << 1 | size) << 8 | uint32_t(a); }`;
const GUESTC=`// A cat on a play date, from guests.pak. Its coat is a palette of the clip. All outfits, size 0 or 1, those of a legend in size 3.
constexpr uint32_t guest(int, int, int fit, int size, Act a) { return 0x06000000u | uint32_t(fit) << 16 | uint32_t(size) << 8 | uint32_t(a); }`;
const SCALE=[.74,.85,.93,.93];  // how much smaller each stage is drawn, see put in rig2.js
const DOGF=!IS?'':`// A dog is two clips: the breed without clothes (sizes 0 to 2, a legend is as big as a grown dog), and on top of it what it wears.
constexpr uint32_t pup(int breed, int stage, Act a) { return 0x01000000u | uint32_t(breed) << 16 | uint32_t(stage > 2 ? 2 : stage) << 8 | uint32_t(a); }
// drawing: an outfit or the drawing of a collar. cut: clothes are there for slim dogs (0) and all others (1), see art/yoru/v1/dress.js.
constexpr uint32_t wear(int drawing, int stage, int cut, Act a) { return 0x07000000u | uint32_t(drawing) << 16 | uint32_t(cut << 2 | stage) << 8 | uint32_t(a); }
static constexpr uint8_t kCut[kDogs] = {${DOGS.map(cutOf).join(', ')}};
static constexpr int8_t kDrop[kDogs][4] = {${DOGS.map(d=>'{'+[0,1,2,3].map(s=>Math.round(drop(d,s)*SCALE[s])).join(', ')+'}').join(', ')}};  // how far down its clothes go, for each stage
static constexpr int kBreedAt = 128;  // where the breeds start in the list of what a card file holds, after the outfits`;
const ABOUT=['Big heart, loud snore','Small, round and proud','Fast. Blink and gone','Sharp ears, soft heart','Fox face, clever mind','Talks back. Loves snow','Short legs, big plans','Your best friend, always','Fancy and fearless','Counts its own spots','Snorts when it laughs','Long dog, longer naps','Born to guard','Clever. Maybe too clever','Sunshine with a tail','Ears like velvet','Follows every smell','Tiny, but the boss','Hair goals, big bark','Never, ever sits still','Gentle giant','All muscle, all cuddles','Runs on batteries','Howls at the router'];
function names(){const L=(n,l)=>`enum class ${n} : uint8_t { ${l.map(cap).join(', ')} };\n`;
 const LOOKS=IS?DOGS.map((d,i)=>Object.assign({},d,{n:d.s,s:ABOUT[i]})):COATS;
 const foods=Object.entries(FOODS),toys=Object.entries(TOYS),foes=Object.entries(FO);
 fs.writeFileSync(__dirname+'/../../../firmware/src/core/'+(IS?'art_dog.h':'art.h'),`// Made by ${IS?'DOG=1 ':''}art/yoru/v1/pack.js. The numbers of everything on the memory card, and what it is called.
#pragma once
${IS?'// The dog version. Moves, things and outfits have the same numbers as in art.h.':'#ifdef SENTRY_DOG\n#include "art_dog.h"\n#else'}
#include <cstdint>

namespace mc {
namespace cast {

static constexpr uint32_t kArt = 0x${h.toString(16).toUpperCase()};
static constexpr uint32_t kGuests = 0x47535431;  // the art number of every guests.pak
static constexpr int kDogs = ${DOGS.length};
static constexpr const char* kDog[kDogs] = {${DOGS.map(d=>q(d.s)).join(', ')}};
${L('Act',acts)}${L('Fx',fx)}${L('Set',scenes)}
struct Coat { const char *name, *about; uint16_t fur, shine; };
static constexpr int kCoats = ${LOOKS.length};${IS?'  // the breeds':''}
static constexpr Coat kCoat[kCoats] = {
${LOOKS.map(c=>`    {${q(c.n)}, ${q(c.s)}, ${c565(c.fur)}, ${c565(c.eye[0])}},`).join('\n')}
};

static constexpr int kFits = ${fits.length};  // 0 is no clothes at all, for sleep and the bath
static constexpr const char* kFit[kFits] = {${[['','Nothing'],...FITS].map(f=>q(f[1])).join(', ')}};
// Which stages of the cat wear it, a bit each. Those with both 4 and 8 are drawn on the grown cat only.
static constexpr uint8_t kFitStage[kFits] = {${fitStage.join(', ')}};

// The five colours of a theme's screens: background, card, raised card, main colour, second colour.
struct Theme { const char *name, *line; uint16_t colour[5]; bool over; int8_t hat; };
static constexpr int kThemes = ${themes.length};
static constexpr Theme kTheme[kThemes] = {
${themes.map(k=>`    {${q(T[k].n)}, ${q(T[k].say)}, {${T[k].c.map(c565).join(', ')}}, ${T[k].over(20.5)||T[k].over(23)?'true':'false'}, ${fits.indexOf('h_'+k)}},`).join('\n')}
};

static constexpr int kFoods = ${foods.length}, kToys = ${toys.length}, kFoes = ${foes.length};
static constexpr const char* kFood[kFoods] = {${foods.map(f=>q(f[1][0])).join(', ')}};
static constexpr const char* kToy[kToys] = {${toys.map(f=>q(f[1][0])).join(', ')}};
static constexpr const char* kFoe[kFoes] = {${foes.map(f=>q(f[1][0])).join(', ')}};

${IS?DOGF:CATF}
${IS?GUESTC:GUESTD}
// Collars are the outfit numbers from kCollarAt on: one drawing for each kind, and its colours have a number each.
struct Collar { const char* name; uint8_t drawing, colour; };
static constexpr int kCollarAt = ${CAT}, kCollars = ${COLLARS.reduce((n,c)=>n+c.length-1,0)};
static constexpr Collar kCollar[kCollars] = {${(()=>{let n=0;return COLLARS.map(c=>{const d=n+CAT;return c.slice(1).map((v,i)=>{n++;return `{${q(v[0])}, ${d}, ${i}}`}).join(', ')}).join(', ')})()}};
// What a visiting dog can be seen in. The others show as the one that looks most like it, or as its bandana (1).
static constexpr uint8_t kDogWear[] = {1, ${WEAR.map(f=>fits.indexOf(f)).join(', ')}};
constexpr uint32_t place(int theme) { return 0x02000000u | uint32_t(theme) << 8; }
constexpr uint32_t over(int theme) { return place(theme) | 1; }
constexpr uint32_t set(Set s) { return 0x03000000u | uint32_t(s) << 8; }
constexpr uint32_t fx(Fx f, int stage) { return 0x04000000u | uint32_t(f) << 8 | uint32_t(stage); }  // stage 0 for those that are not the cat's own
constexpr Fx food(int i) { return Fx(int(Fx::${cap('food_'+foods[0][0])}) + i); }
constexpr Fx toy(int i) { return Fx(int(Fx::${cap('toy_'+toys[0][0])}) + i); }
constexpr Fx foe(int i) { return Fx(int(Fx::${cap('foe_'+foes[0][0])}) + 2 * i); }
constexpr Fx beaten(int i) { return Fx(int(foe(i)) + 1); }
constexpr bool bare(Act a) { return a >= Act::${cap(acts.find(a=>AC[a].bare))} && a <= Act::${cap(acts.filter(a=>AC[a].bare).pop())}; }

}  // namespace cast
}  // namespace mc
${IS?'':'#endif\n'}`)}
function make(files,out,testLen=262144){files=files.map(f=>({n:f.n,i:id(f.n),p:f.p,s:f.s})).sort((a,b)=>a.i-b.i);for(let k=0;k<files.length;k++)if(files[k].i<0||k&&files[k].i==files[k-1].i)throw new Error('number '+files[k].n);
 const S=512,up=n=>Math.ceil(n/S);let at=1+up(files.length*8);const test=at;at+=testLen/S;const fd=fs.openSync(out,'w');const dir=Buffer.alloc(up(files.length*8)*S,255),fit=Buffer.alloc(32);
 let r=12345;const noise=Buffer.alloc(testLen);for(let i=0;i<testLen;i++){r=(Math.imul(r,1103515245)+12345)>>>0;noise[i]=r>>>16}fs.writeSync(fd,noise,0,testLen,test*S);
 files.forEach((f,k)=>{const b=fs.readFileSync(f.p),v=[...Array(8)].map((_,i)=>b.readInt32LE(i*4)),pal=484*v[6],start=up(16+pal)*S;const h=Buffer.alloc(16);const op=/^(bg|sp)_/.test(f.n)?1:0;
  h[0]=v[0];h[1]=v[1];h[2]=v[2];h[3]=v[3];h[4]=v[6];h[5]=v[5];h[6]=Math.ceil(v[3]/16);h[7]=op;h.writeUInt16LE(v[4],8);h.writeUInt32LE(start,12);
  const len=up(start+b.length-32-pal)*S,o=Buffer.alloc(len);h.copy(o);b.copy(o,16,32,32+pal);b.copy(o,start,32+pal);fs.writeSync(fd,o,0,len,at*S);
  dir.writeUInt32LE(f.i>>>0,k*8);dir.writeUInt32LE(at,k*8+4);at+=len/S;const t=f.i>>>24,w=(f.i>>16&255)+(IS&&t==1?128:0);if(t==(IS?7:1)||IS&&t==1)fit[w>>3]|=1<<(w&7)});
 fs.writeSync(fd,dir,0,dir.length,S);const hd=Buffer.alloc(S);hd.write('SNTRYPK3');[files.length,test,testLen,zlib.crc32(noise),at,guests?0x47535431:h].forEach((v,i)=>hd.writeUInt32LE(v>>>0,8+i*4));fit.copy(hd,32);fs.writeSync(fd,hd,0,S,0);fs.closeSync(fd);
 console.log(out,files.length,'clips',(at*S/1048576).toFixed(1)+' MB')}
module.exports={id,themes,scenes,acts,fx,fits};
if(require.main===module){names();const [,,dir,out,small]=process.argv;if(dir!='names'){
 let l=fs.readdirSync(dir).filter(f=>f.endsWith('.clip')).map(f=>({n:f.slice(0,-5),p:dir+'/'+f,s:fs.statSync(dir+'/'+f).size}));
 if(small){const re=new RegExp(small=='small'?'^(cat_(plain|bare|runner)_2_(idle|look|eat|fight|sleep|bath)|bg_(cyber|cozy)|sp_(bathroom|den)|so_bathroom|ov_blossom|fx_(hearts|legend|food_ramen)_2|fx_(foe_bug|sign_food)_0)$':small);make(l.filter(f=>re.test(f.n)),out,4096)}
 else{const MAX=+process.env.MAX||400e6;const KINDS=IS?[...DOGS.map((d,i)=>'pup '+i),...fits,...COLLARS.map(c=>c[0])]:fits,kind=n=>n.startsWith('pup_')?'pup '+n.split('_')[1]:n.split('_').slice(1,IS?-3:-2).join('_');const core=l.filter(f=>IS?!/^(pup|wear)_/.test(f.n):!f.n.startsWith('cat_')||/^cat_(bare|plain)_/.test(f.n)),rest=l.filter(f=>!core.includes(f));const g={};for(const f of rest){const k=kind(f.n);(g[k]=g[k]||[]).push(f)}
  const packs=[[...core]],size=p=>p.reduce((a,f)=>a+f.s+1024,0);for(const k of KINDS)if(g[k]){let p=packs[packs.length-1];if(size(p)+size(g[k])>MAX){p=[];packs.push(p)}p.push(...g[k])}
  packs.forEach((p,i)=>make(p,`${out}/sentry${i?i+1:''}.pak`))}}}
