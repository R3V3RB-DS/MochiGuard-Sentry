#include "type_data.h"

#include <algorithm>
#include <cmath>

namespace type {

static uint16_t blend(uint32_t a, uint32_t b, int of15) {
  auto ch = [&](int s) { return (int(a >> s & 255) * (15 - of15) + int(b >> s & 255) * of15 + 7) / 15; };
  uint16_t v = uint16_t((ch(16) >> 3) << 11 | (ch(8) >> 2) << 5 | ch(0) >> 3);
  return uint16_t(v << 8 | v >> 8);
}

static void paint(lgfx::LGFXBase& g, const uint8_t* px, int x, int y, int w, int h, uint32_t fore, uint32_t back) {
  uint16_t shade[16];
  for (int i = 0; i < 16; i++) shade[i] = blend(back, fore, i);
  uint16_t buf[320];
  int rows = std::max(1, std::min(h, 320 / w)), n = 0;
  g.startWrite();
  for (int r = 0; r < h; r += rows) {
    int k = std::min(rows, h - r);
    for (int i = 0; i < w * k; i++, n++) buf[i] = shade[n & 1 ? px[n / 2] & 15 : px[n / 2] >> 4];
    g.pushImage(x, y + r, w, k, reinterpret_cast<const lgfx::swap565_t*>(buf));
  }
  g.endWrite();
}

static int slot(uint16_t c) {
  if (c >= 32 && c < 127) return c - 32;
  return c == 0x2019 ? 95 : c == 0x2026 ? 96 : c == 0xB7 ? 97 : '?' - 32;
}

void Font::getDefaultMetric(lgfx::FontMetrics* m) const {
  m->width = m->x_advance = g_['0' - 32].advance;
  m->x_offset = 0;
  m->height = m->y_advance = line_;
  m->y_offset = 0;
  m->baseline = base_;
}
bool Font::updateFontMetric(lgfx::FontMetrics* m, uint16_t c) const {
  const Glyph& q = g_[slot(c)];
  m->x_offset = q.x < 0 ? q.x : 0;
  m->width = std::max<int>(q.advance, q.x + q.w);
  m->x_advance = q.advance;
  return true;
}
size_t Font::drawChar(lgfx::LGFXBase* g, int32_t x, int32_t y, uint16_t c, const lgfx::TextStyle* style, lgfx::FontMetrics*, int32_t&) const {
  const Glyph& q = g_[slot(c)];
  if (q.w) paint(*g, px_ + q.at, x + q.x, y + q.y, q.w, q.h, style->fore_rgb888, style->back_rgb888);
  return q.advance;
}

void icon(lgfx::LGFXBase& g, Icon i, int cx, int cy, int size, uint32_t colour, uint32_t under) {
  if (i >= Icon::None) return;
  const uint8_t* px = size >= 40 ? kIcon40Px : size >= 28 ? kIcon28Px : size >= 20 ? kIcon20Px : kIcon14Px;
  const Glyph* q = size >= 40 ? kIcon40Glyphs : size >= 28 ? kIcon28Glyphs : size >= 20 ? kIcon20Glyphs : kIcon14Glyphs;
  q += int(i);
  paint(g, px + q->at, cx - q->w / 2, cy - q->h / 2, q->w, q->h, colour, under);
}

void box(lgfx::LGFXBase& g, int x, int y, int w, int h, int r, uint32_t fill, uint32_t under) {
  if (w <= 0 || h <= 0) return;
  r = std::max(0, std::min(std::min(r, 24), std::min(w, h) / 2));
  g.startWrite();
  g.fillRect(x, y + r, w, h - 2 * r, fill);
  uint16_t left[24], right[24];
  for (int j = 0; j < r; j++) {
    for (int i = 0; i < r; i++) {
      float dx = float(r) - float(i) - 0.5f, dy = float(r) - float(j) - 0.5f;
      float cover = float(r) - sqrtf(dx * dx + dy * dy) + 0.5f;
      left[i] = right[r - 1 - i] = blend(under, fill, int(std::max(0.0f, std::min(1.0f, cover)) * 15 + 0.5f));
    }
    for (int row : {y + j, y + h - 1 - j}) {
      g.pushImage(x, row, r, 1, reinterpret_cast<const lgfx::swap565_t*>(left));
      g.fillRect(x + r, row, w - 2 * r, 1, fill);
      g.pushImage(x + w - r, row, r, 1, reinterpret_cast<const lgfx::swap565_t*>(right));
    }
  }
  g.endWrite();
}

static uint32_t over(uint32_t a, uint32_t b, float t) {
  uint32_t o = 0;
  for (int s = 0; s <= 16; s += 8) o |= uint32_t(float(a >> s & 255) * (1 - t) + float(b >> s & 255) * t + 0.5f) << s;
  return o;
}
// How much of a pixel lies inside a rounded box.
static float cover(int px, int py, int w, int h, int r) {
  if (px < 0 || py < 0 || px >= w || py >= h) return 0;
  float dx = std::max(float(r) - float(px) - 0.5f, float(px) + 0.5f - float(w - r)), dy = std::max(float(r) - float(py) - 0.5f, float(py) + 0.5f - float(h - r));
  if (dx <= 0 || dy <= 0) return 1;
  return std::max(0.0f, std::min(1.0f, float(r) - sqrtf(dx * dx + dy * dy) + 0.5f));
}
void panel(lgfx::LGFXBase& g, int x, int y, int w, int h, int r, uint32_t fill, uint32_t edge, uint32_t under, int thick, int lip) {
  if (w <= 2 * thick || h <= 2 * thick + lip) return;
  r = std::max(1, std::min(std::min(r, 24), std::min(w, h - lip) / 2));
  int iw = w - 2 * thick, ih = h - 2 * thick - lip, ir = std::max(1, r - thick);
  uint16_t left[24], right[24];
  g.startWrite();
  g.fillRect(x + thick, y + r, iw, h - 2 * r - lip, fill);
  if (thick) { g.fillRect(x, y + r, thick, h - 2 * r - lip, edge); g.fillRect(x + w - thick, y + r, thick, h - 2 * r - lip, edge); }
  for (int j = 0; j < h; j++) {
    if (j == r) j = h - r - lip;
    for (int i = 0; i < r; i++) left[i] = right[r - 1 - i] = blend(over(over(under, edge, cover(i, j, w, h, r)), fill, cover(i - thick, j - thick, iw, ih, ir)), 0, 0);
    g.pushImage(x, y + j, r, 1, reinterpret_cast<const lgfx::swap565_t*>(left));
    g.fillRect(x + r, y + j, w - 2 * r, 1, j < thick || j >= thick + ih ? edge : fill);
    g.pushImage(x + w - r, y + j, r, 1, reinterpret_cast<const lgfx::swap565_t*>(right));
  }
  g.endWrite();
}

}  // namespace type
