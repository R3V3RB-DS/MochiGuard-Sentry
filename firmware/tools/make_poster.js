// Draws docs/heroes.png from art/characters.js and web/fonts.css. Usage: node tools/make_poster.js
'use strict';
const {chromium} = require('playwright'), fs = require('fs'), path = require('path');
const art = require('../art/characters.js');
const at = p => path.join(__dirname, '..', p);
const pic = (who, st, mood, H, G, size) => `<img width="${size}" src="data:image/svg+xml;base64,${Buffer.from(art.page(art.character(who, st) + art.face(mood), H, G, size)).toString('base64')}">`;
const NAME = require('fs').readFileSync(at('src/core/team.h'), 'utf8').match(/kKnightName\[\] = "(.*?)"/)[1];
const rows = [
  ['knight', NAME, 'WiFi hero', '#4f8dff', '#4fe0ff', '#5ccfff', ['Baby ' + NAME, 'Toddler ' + NAME, 'Spark Kid', 'Sky Squire', 'Moon Knight', 'Storm Knight', 'Eternal Knight']],
  ['mochi', 'Mochi', 'Tracking hero', '#ff9a56', '#55f0b0', '#5ccfff', ['Baby Mochi', 'Toddler Mochi', 'Fox Scout', 'Shadow Scout', 'Moon Ninja', 'Storm Ninja', 'Eternal Ninja']],
  ['boba', 'Boba', 'Bluetooth hero', '#9a74f0', '#e78bff', '#f07bff', ['Baby Boba', 'Toddler Boba', 'Bubble Kid', 'Star Apprentice', 'Moon Mage', 'Nova Mage', 'Eternal Mage']]];
const moods = ['happy', 'happy', 'calm', 'calm', 'calm', 'wary', 'happy'];
const html = `<style>${fs.readFileSync(at('web/fonts.css'))}*{box-sizing:border-box}body{margin:0;width:1500px;background:radial-gradient(900px 500px at 50% 100%,#3a2a5c,transparent),#101820;color:#f6f1e8;font:17px Nunito;padding:26px}
.r{display:grid;grid-template-columns:150px repeat(7,1fr);align-items:center;background:#1b2733;border-radius:22px;margin-bottom:14px;padding:12px 8px 12px 22px;text-align:center}.r h2{font:600 32px Fredoka;margin:0;color:#f2ae45;text-align:left}.r p{margin:0;color:#5cf2e0;text-align:left}.r span{display:block}
.g{display:flex;align-items:center;justify-content:center;gap:30px}.g h1{font:600 60px Fredoka;margin:0;color:#ffd25e}.g p{font-size:24px;margin:4px 0;max-width:420px}</style>` +
  rows.map(([w, n, t, h, g, s, names]) => `<div class="r"><div><h2>${n}</h2><p>${t}</p></div>${names.map((x, i) => `<div>${pic(w, i, moods[i], h, i > 4 ? s : g, 164)}<span>${x}</span></div>`).join('')}</div>`).join('') +
  `<div class="g">${pic('eclipse', 6, 'happy', '#fff', '#ffd25e', 340)}<div><h1>Eclipse</h1><p>The moon god. ${NAME}, Mochi and Boba fuse into one when all three are fully grown.</p></div></div>`;
(async () => {
  const b = await chromium.launch(), p = await b.newPage({viewport: {width: 1500, height: 900}});
  await p.setContent(html); await p.waitForTimeout(500);
  await p.screenshot({path: at('../docs/heroes.png'), fullPage: true}); await b.close();
})();
