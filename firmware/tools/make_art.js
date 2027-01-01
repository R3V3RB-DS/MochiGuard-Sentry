// Turns the still pictures of Yoru into src/art_data.h, for alerts and for a board without its memory card. Needs Node with Playwright and Chromium.
//   node tools/make_art.js
// With DOG=1 a Shiba instead, into src/art_data_dog.h.
// Every picture is SIZE pixels square with up to 64 colours. A colour is a fixed part, how much of the hair and glow
// colours it takes, and how solid it is, so the board can recolour hair and glow and blend the edges with any background.
// A row is a string of bytes: 0-63 one pixel of that colour, 64-127 copy 1-64 pixels from the row above, 128-191 repeat
// the last pixel 1-64 times, 192-223 copy 1-32 from above and one to the left, 224-255 the same from the right.
'use strict';
const {chromium} = require('playwright');
const fs = require('fs'), path = require('path');
process.env.PACK = '1';
const DOG = process.env.DOG === '1';
const {YO} = DOG ? {} : require('../../art/yoru/demo.js');
const shiba = DOG && (() => { const {wear, A} = require('../../art/yoru/v1/rig.js'), {draw} = require('../../art/yoru/v1/rig2.js'); require('../../art/yoru/v1/fits.js'); const {X} = require('../../art/yoru/v1/acts.js'); wear(A.DOG.D[4]); return q => draw('plain', 2, Object.assign({}, X.idle.f(1), {lid: 0, shut: 0}, q)); })();
const FACES = [{}, {joy: 1, mouth: 'grin'}, {lid: 10, tilt: 7, mouth: 'flat'}, {shut: 1, mouth: 'calm'}, {lid: 12, tilt: 0, mouth: 'flat'}, {lid: 9, tilt: 9, mouth: 'hiss'}, {shut: 1}];
const MOODS = ['calm', 'happy', 'wary', 'sleepy', 'bored', 'alarmed', 'blinking'];
// The same cat every time. A face is cut out of the middle of its head.
const cat = q => DOG ? shiba(q) : YO(0, Object.assign({bz: 1e9}, q)).replace(/^[\s\S]*?<svg[^>]*>/, '').replace(/<\/svg>[\s\S]*$/, '');
const page = (inner, size) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 4 200 200" width="${size}" height="${size}">${inner}</svg>`;
const SIZE = 200, COLOURS = 64;

async function render(p, inner) {
  const shot = (H, G) => p.evaluate(async ([svg, n]) => {
    const i = new Image(); i.src = 'data:image/svg+xml;base64,' + btoa(svg); await i.decode();
    const c = document.createElement('canvas'); c.width = c.height = n * 4;
    const x = c.getContext('2d', {willReadFrequently: true}); x.drawImage(i, 0, 0, n * 4, n * 4);
    const d = x.getImageData(0, 0, n * 4, n * 4).data, out = new Array(n * n * 4).fill(0);
    for (let y = 0; y < n * 4; y++) for (let k = 0; k < n * 4; k++) {
      const s = (y * n * 4 + k) * 4, t = ((y >> 2) * n + (k >> 2)) * 4, a = d[s + 3] / 255;
      for (let q = 0; q < 3; q++) out[t + q] += d[s + q] * a / 16;
      out[t + 3] += d[s + 3] / 16;
    }
    return out;
  }, [page(inner, SIZE * 4), SIZE]);
  const base = await shot('#000', '#000'), h = await shot('#fff', '#000'), g = await shot('#000', '#fff');
  const px = [];
  for (let i = 0; i < SIZE * SIZE; i++) {
    const o = i * 4;
    px.push([base[o], base[o + 1], base[o + 2], Math.max(0, h[o + 1] - base[o + 1]), Math.max(0, g[o + 1] - base[o + 1]), base[o + 3]]);
  }
  return px;
}

function reduce(px) {
  const w = [1, 1.2, .8, 1.5, 1.5, 1.3], key = q => q.map(v => Math.round(v / 4)).join();
  const bins = new Map();
  for (const q of px) { const k = key(q), b = bins.get(k); if (b) b.n++; else bins.set(k, {q, n: 1}); }
  const all = [...bins.values()], dist = (a, b) => { let d = 0; for (let i = 0; i < 6; i++) d += ((a[i] - b[i]) * w[i]) ** 2; return d; };
  // Start from the commonest colour, then always the one worst served so far, and settle.
  const pal = [[0, 0, 0, 0, 0, 0]];
  const near = all.map(b => dist(b.q, pal[0]));
  while (pal.length < Math.min(COLOURS, all.length)) {
    let at = 0, worst = -1;
    all.forEach((b, i) => { const s = near[i] * Math.sqrt(b.n); if (s > worst) { worst = s; at = i; } });
    pal.push([...all[at].q]);
    all.forEach((b, i) => { near[i] = Math.min(near[i], dist(b.q, all[at].q)); });
  }
  const pick = q => { let best = 0, d = 1e9; for (let i = 0; i < pal.length; i++) { const e = dist(q, pal[i]); if (e < d) { d = e; best = i; } } return best; };
  for (let r = 0; r < 12; r++) {
    const sum = pal.map(() => [0, 0, 0, 0, 0, 0, 0]);
    for (const b of all) { const s = sum[pick(b.q)]; for (let i = 0; i < 6; i++) s[i] += b.q[i] * b.n; s[6] += b.n; }
    sum.forEach((s, i) => { if (i && s[6]) pal[i] = s.slice(0, 6).map(v => v / s[6]); });
  }
  return {pal: pal.map(q => q.map(v => Math.min(255, Math.round(v)))), idx: px.map(pick)};
}

function pack(idx, x0, y0, w, h) {
  const out = [], rows = [];
  let above = new Array(w).fill(0);
  for (let y = 0; y < h; y++) {
    const row = []; for (let x = 0; x < w; x++) row.push(idx[(y + y0) * SIZE + x + x0]);
    const best = new Array(w + 1), at = (r, x) => x >= 0 && x < w ? r[x] : 0;
    best[w] = {n: 0};
    for (let x = w - 1; x >= 0; x--) {
      let b = {n: best[x + 1].n + 1, op: row[x], to: x + 1};
      const tryRun = (base, max, same) => { let n = 0; while (n < max && x + n < w && same(x + n)) n++; for (let k = n; k > 0; k--) if (best[x + k].n + 1 < b.n) b = {n: best[x + k].n + 1, op: base + k - 1, to: x + k}; };
      tryRun(64, 64, i => row[i] === above[i]);
      tryRun(128, 64, i => row[i] === at(row, x - 1));
      tryRun(192, 32, i => row[i] === at(above, i - 1));
      tryRun(224, 32, i => row[i] === at(above, i + 1));
      best[x] = b;
    }
    for (let x = 0; x < w; x = best[x].to) out.push(best[x].op);
    above = row; rows.push(row);
  }
  return out;
}

(async () => {
  const b = await chromium.launch(), p = await b.newPage();
  const jobs = [];
  jobs.push(['Yoru', cat({})]);
  MOODS.forEach((m, i) => jobs.push(['face ' + m, `<clipPath id="cut"><rect x="54" y="74" width="92" height="${DOG ? 66 : 58}"/></clipPath><g clip-path="url(#cut)">${cat(FACES[i])}</g>`]));
  let data = [], pics = [], pals = [], report = [];
  for (const [name, inner] of jobs) {
    const {pal, idx} = reduce(await render(p, inner));
    let x0 = SIZE, y0 = SIZE, x1 = 0, y1 = 0;
    idx.forEach((v, i) => { if (v) { const x = i % SIZE, y = i / SIZE | 0; x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); } });
    const bytes = pack(idx, x0, y0, x1 - x0 + 1, y1 - y0 + 1);
    pics.push(`  {${data.length}, ${pals.length}, ${x0}, ${y0}, ${x1 - x0 + 1}, ${y1 - y0 + 1}},  // ${name}`);
    data.push(...bytes); pals.push(...pal); report.push(`${name} ${bytes.length}`);
  }
  await b.close();
  const lines = (a, n) => { let s = ''; for (let i = 0; i < a.length; i += n) s += '  ' + a.slice(i, i + n).join(',') + ',\n'; return s; };
  fs.writeFileSync(path.join(__dirname, DOG ? '../src/art_data_dog.h' : '../src/art_data.h'), `// Made by tools/make_art.js from art/yoru. Do not edit.
#pragma once
#include <stdint.h>
namespace art {
static constexpr int kSheet = ${SIZE};
struct Pic { uint32_t data; uint16_t colours; uint8_t x, y, w, h; };
// Yoru, then the faces in the order of Mood, alarmed, blinking.
static const Pic kPics[] = {
${pics.join('\n')}
};
// Red, green and blue, then how much hair colour, how much glow colour, and how solid.
static const uint8_t kColours[][6] = {
${lines(pals.map(q => `{${q.join(',')}}`), 8)}};
static const uint8_t kPixels[] = {
${lines(data, 40)}};
}  // namespace art
`);
  console.log(report.join('\n')); console.log('pixels', data.length, 'colours', pals.length * 6);
})();
