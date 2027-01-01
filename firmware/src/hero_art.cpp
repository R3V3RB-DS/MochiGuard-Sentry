#include "hero_art.h"

#include <cmath>
#include <memory>
#include <new>

#include "core/animal.h"
#ifdef SENTRY_DOG
#include "art_data_dog.h"
#else
#include "art_data.h"
#endif

namespace art {

using namespace mc;

static constexpr uint32_t kOwnHair[] = {0x4F8DFFu, 0x4F8DFFu, 0xFF9A56u, 0x9A74F0u, 0xFFFFFFu};
static const int kFaces = 1;

const char* icingName(int i) {
  static const char* const n[] = {"Own colour", "Strawberry", "Mint", "Blueberry", "Lemon", "Grape", "Chocolate"};
  return n[i >= 0 && i < kIcings ? i : 0];
}
uint32_t icingColour(int i, Hero h) {
  static const uint32_t c[] = {0, 0xFF8FB3u, 0x7FE8C3u, 0x7DB4FFu, 0xFFE777u, 0xBE95FFu, 0x9A5A3Cu};
  return i > 0 && i < kIcings ? c[i] : kOwnHair[h < Hero::Count ? int(h) : 0];
}

// Unpacks one stored picture a row at a time. Colours come out already worked out for this hair and glow.
struct Reader {
  uint8_t colour[64][4];  // red, green, blue, solid. Red, green and blue are already multiplied by solid
  uint8_t row[2][kSheet + 2];
  const Pic* pic = nullptr;
  const uint8_t* at = nullptr;
  int next = 0, line = 0;
  void open(int index, uint32_t hair, uint32_t glow, bool shadow) {
    pic = &kPics[index];
    at = kPixels + pic->data;
    next = 0; line = 0;
    memset(row, 0, sizeof(row));
    for (int i = 0; i < 64; i++) {
      const uint8_t* c = kColours[pic->colours + i];
      for (int k = 0; k < 3; k++) {
        int s = 16 - 8 * k, v = shadow ? (k == 2 ? 86 : k == 1 ? 58 : 48) * c[5] / 255 : c[k] + (c[3] * int(hair >> s & 255) + c[4] * int(glow >> s & 255)) / 255;
        colour[i][k] = uint8_t(std::min(255, v));
      }
      colour[i][3] = c[5];
    }
  }
  // The colours of picture row y (rows must be asked for in order), or nullptr outside the picture.
  const uint8_t* read(int y) {
    if (y < pic->y || y >= pic->y + pic->h) return nullptr;
    while (next <= y - pic->y) {
      const uint8_t* up = row[line] + 1;
      line ^= 1; next++;
      uint8_t* r = row[line] + 1;
      for (int x = 0; x < pic->w;) {
        uint8_t b = *at++;
        if (b < 64) r[x++] = b;
        else if (b < 128) for (int n = b - 63; n--; x++) r[x] = up[x];
        else if (b < 192) for (int n = b - 127; n--; x++) r[x] = x ? r[x - 1] : 0;
        else if (b < 224) for (int n = b - 191; n--; x++) r[x] = x ? up[x - 1] : 0;
        else for (int n = b - 223; n--; x++) r[x] = x + 1 < pic->w ? up[x + 1] : 0;
      }
    }
    return row[line] + 1;
  }
};

static int isqrt(uint32_t v) { return int(sqrtf(float(v))); }

struct Job {
  Reader body, face;
  uint16_t across[kSheet][4];  // one picture row, body and face together
  uint8_t first[kSheet], count[kSheet];  // which drawn pixels a stored one touches, and how much of each it makes up
  uint16_t weight[kSheet][5];
};

// Draws rows y0 to y1 of a picture size pixels square. Every stored pixel is shared out over the pixels it touches, with
// weights that always add up to 256, so it is smooth both larger and smaller than stored.
static bool paint(int size, int y0, int y1, const Look& l, uint32_t bg, void (*out)(const uint16_t*, int, int, void*), void* ctx) {
  std::unique_ptr<Job> job(new (std::nothrow) Job);
  float scale = float(kSheet) / float(size), reach = std::max(1.0f, scale);
  int keep = int(2 * reach / scale) + 2;
  std::unique_ptr<uint32_t[]> sum(new (std::nothrow) uint32_t[size_t(size * keep * 4)]);
  std::unique_ptr<float[]> total(new (std::nothrow) float[size_t(size)]());
  std::unique_ptr<uint16_t[]> px(new (std::nothrow) uint16_t[size_t(size)]);
  if (!job || !sum || !px || !total) return false;
  bool super = false;
  uint32_t glow = l.alarmed ? 0xFF5A4Au : 0x8F6BFFu;
  job->body.open(0, 0, glow, l.shadow);
  int f = l.alarmed ? 5 : l.blink ? 6 : int(l.mood) & 7;
  job->face.open(kFaces + std::min(f, 6), 0, glow, l.shadow);

  // The same across and down, so worked out once.
  auto share = [&](int from, int to) { float d = fabsf((float(to) + 0.5f) * scale - float(from) - 0.5f) / reach; return d < 1 ? 1 - d : 0.0f; };
  for (int pass = 0; pass < 2; pass++) for (int s = 0; s < kSheet; s++) {
    int n = 0;
    for (int t = std::max(0, int((float(s) + 0.5f - reach) / scale - 1)); t < size && n < 5; t++) {
      float w = share(s, t);
      if (w <= 0) { if (n) break; if (float(t) * scale > float(s) + reach + 1) break; continue; }
      if (!pass) total[t] += w;
      else { if (!n) job->first[s] = uint8_t(t); job->weight[s][n] = uint16_t(w / total[t] * 256 + 0.5f); }
      n++;
    }
    job->count[s] = uint8_t(n);
  }

  uint32_t* acc = sum.get();
  memset(acc, 0, size_t(size * keep * 4) * sizeof(uint32_t));
  std::unique_ptr<uint32_t[]> flat(new (std::nothrow) uint32_t[size_t(size * 4)]);
  if (!flat) return false;
  static const uint8_t kDots[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  int bgc[3] = {int(bg >> 16 & 255), int(bg >> 8 & 255), int(bg & 255)}, gc[3] = {int(glow >> 16 & 255), int(glow >> 8 & 255), int(glow & 255)};
  float turn = float(l.frame) * 0.13f;
  int done = y0;
  auto finish = [&](int t) {
    uint32_t* a = acc + (t % keep) * size * 4;
    for (int x = 0; x < size; x++) {
      // The light behind: soft, with slow rays once super.
      int under[3] = {bgc[0], bgc[1], bgc[2]};
      int dx = (2 * x + 1 - size) * 100 / size, dy = (2 * t + 1 - size) * 100 / size + 8;
      int far = isqrt(uint32_t(dx * dx + dy * dy)), lit = l.shadow ? 0 : (100 - far) * (super ? 150 : 62) / 100;
      if (lit > 0) {
        if (super && far > 30) {
          float s = sinf(atan2f(float(dy), float(dx)) * 6 + turn);
          lit = lit * (s > 0.15f ? 125 : s < -0.15f ? 72 : 98 + int(s * 176)) / 100;
        }
        for (int k = 0; k < 3; k++) under[k] += (gc[k] - under[k]) * lit / 255;
      }
      uint32_t solid = std::min<uint32_t>(65280, a[x * 4 + 3]);
      // Exactly the colour around the picture, or its square would show.
      if (!solid && lit <= 0) { px[x] = uint16_t(bgc[0] >> 3 << 11 | bgc[1] >> 2 << 5 | bgc[2] >> 3); continue; }
      int d = kDots[t & 3][x & 3], v[3];
      for (int k = 0; k < 3; k++) v[k] = std::min(255, int((a[x * 4 + k] + uint32_t(under[k]) * (65280 - solid) / 255) >> 8));
      int r5 = std::min(31, (v[0] * 2 + d) >> 4), g6 = std::min(63, (v[1] * 4 + d) >> 4), b5 = std::min(31, (v[2] * 2 + d) >> 4);
      px[x] = uint16_t(r5 << 11 | g6 << 5 | b5);
    }
    memset(a, 0, size_t(size * 4) * sizeof(uint32_t));
    out(px.get(), size, t, ctx);
  };
  for (int s = 0; s < kSheet; s++) {
    if (!job->count[s]) continue;
    int first = job->first[s], last = first + job->count[s] - 1;
    while (done < y1 && done < first) finish(done++);
    if (done >= y1) break;
    if (last < y0) continue;
    const uint8_t *b = job->body.read(s), *f2 = job->face.read(s);
    if (!b && !f2) continue;
    // Body, then the face over it.
    int from = kSheet, to = 0;
    memset(job->across, 0, sizeof(job->across));
    if (b) { from = job->body.pic->x; to = from + job->body.pic->w; for (int x = from; x < to; x++) for (int k = 0; k < 4; k++) job->across[x][k] = job->body.colour[b[x - from]][k]; }
    if (f2) {
      int fx = job->face.pic->x, fw = job->face.pic->w;
      from = std::min(from, fx); to = std::max(to, fx + fw);
      for (int x = 0; x < fw; x++) { const uint8_t* c = job->face.colour[f2[x]]; for (int k = 0; c[3] && k < 4; k++) job->across[x + fx][k] = uint16_t(c[k] + job->across[x + fx][k] * (255 - c[3]) / 255); }
    }
    uint32_t* q = flat.get();
    memset(q, 0, size_t(size * 4) * sizeof(uint32_t));
    for (int x = from; x < to; x++) {
      const uint16_t* c = job->across[x];
      if (!c[3]) continue;
      uint32_t* o = q + job->first[x] * 4;
      for (int n = 0; n < job->count[x]; n++, o += 4) { uint32_t v = job->weight[x][n]; o[0] += c[0] * v; o[1] += c[1] * v; o[2] += c[2] * v; o[3] += c[3] * v; }
    }
    int wide = size * 4;
    for (int n = 0; n < job->count[s]; n++) {
      int t = first + n;
      if (t < y0 || t >= y1) continue;
      uint32_t v = job->weight[s][n], *a = acc + (t % keep) * wide;
      for (int i = 0; i < wide; i++) a[i] += (q[i] * v) >> 8;
    }
  }
  while (done < y1) finish(done++);
  return true;
}

void hero(Gfx& g, int cx, int cy, int r, const Look& l, uint32_t bg, bool faceOnly) {
  struct Ctx { Gfx& g; int x, y, from, to; } c = {g, cx - r, cy - r, 0, r * 2};
  int y0 = 0, y1 = r * 2;
  if (faceOnly) { y0 = r * 2 * 36 / 100; y1 = r * 2 * 67 / 100; c.from = r * 2 * 24 / 100; c.to = r * 2 * 76 / 100; }
  g.startWrite();
  bool ok = paint(r * 2, y0, y1, l, bg, [](const uint16_t* px, int, int y, void* v) {
    Ctx& t = *static_cast<Ctx*>(v);
    t.g.pushImage(t.x + t.from, t.y + y, t.to - t.from, 1, reinterpret_cast<const lgfx::rgb565_t*>(px + t.from));
  }, &c);
  if (!ok && !faceOnly) { g.fillRect(cx - r, cy - r, r * 2, r * 2, bg); g.fillCircle(cx, cy, r / 2, icingColour(l.icing, l.hero)); }  // memory is short
  g.endWrite();
}

bool rows(int size, const Look& l, uint32_t bg, void (*out)(const uint16_t*, int, int, void*), void* ctx) { return paint(size, 0, size, l, bg, out, ctx); }

}  // namespace art
