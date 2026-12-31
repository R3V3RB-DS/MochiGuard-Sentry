#include "stage.h"

#include <cstring>

namespace mc {

static constexpr uint16_t kInk = 0x28A6;
static uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24; }

uint32_t crc32(uint32_t crc, const uint8_t* p, size_t n) {
  crc = ~crc;
  while (n--) {
    crc ^= *p++;
    for (int i = 0; i < 8; i++) crc = crc >> 1 ^ (0xEDB88320u & (0u - (crc & 1)));
  }
  return ~crc;
}

static inline uint16_t blend(uint16_t under, uint16_t over, int eighths) {
  uint32_t a = (under | uint32_t(under) << 16) & 0x07E0F81F, b = (over | uint32_t(over) << 16) & 0x07E0F81F;
  a = ((a * uint32_t(8 - eighths) + b * uint32_t(eighths)) >> 3) & 0x07E0F81F;
  return uint16_t(a | a >> 16);
}

uint16_t Tint::on(uint16_t c) const {
  int R = (c >> 11) * r >> 5, G = (c >> 5 & 63) * g >> 5, B = (c & 31) * b >> 5;
  R = R > 31 ? 31 : R; G = G > 63 ? 63 : G; B = B > 31 ? 31 : B;
  c = uint16_t(R << 11 | G << 5 | B);
  return much ? blend(c, to, much) : c;
}

bool Pack::open(Source& s) {
  src_ = nullptr;
  uint8_t b[kSector];
  if (!s.read(0, b, 1) || memcmp(b, "SNTRYPK", 7)) return false;
  if (b[7] != '3') { clips = 1; art = 0; return false; }  // from before build 28
  clips = u32(b + 8); testAt = u32(b + 12); testLen = u32(b + 16); testCrc = u32(b + 20); sectors = u32(b + 24); art = u32(b + 28);
  memcpy(fits_, b + 32, sizeof(fits_));
  if (!clips || clips > 20000 || testLen % kSector || testLen > 1000000) return false;
  src_ = &s;
  return true;
}

uint32_t Pack::find(uint32_t id) {
  if (!src_) return 0;
  uint8_t b[kSector];
  uint32_t lo = 0, hi = clips;
  while (lo < hi) {
    uint32_t mid = (lo + hi) / 2, sec = mid / 64, a = sec * 64;
    if (!src_->read(1 + sec, b, 1)) return 0;
    uint32_t n = clips - a < 64 ? clips - a : 64;
    if (id < u32(b)) { hi = a; continue; }
    if (id > u32(b + (n - 1) * 8)) { lo = a + n; continue; }
    for (uint32_t i = 0; i < n; i++) if (u32(b + i * 8) == id) return u32(b + i * 8 + 4);
    return 0;
  }
  return 0;
}

bool Layer::seek(uint32_t at) {
  uint32_t s = at / Pack::kSector;
  if (held_ == 0xFFFFFFFFu || s < held_ || s >= held_ + uint32_t(have_)) {
    held_ = 0xFFFFFFFFu;
    if (!src_->read(sector_ + s, in_, room_)) return false;
    held_ = s; have_ = room_;
  }
  pos_ = int(at - held_ * Pack::kSector);
  return true;
}

inline int Layer::byte() {
  if (pos_ >= have_ * Pack::kSector && !seek(held_ * Pack::kSector + uint32_t(pos_))) return -1;
  return in_[pos_++];
}

bool Layer::open(Pack::Source& s, uint32_t sector, int coat, const Tint& tint, int picture) {
  src_ = &s; sector_ = sector; held_ = 0xFFFFFFFFu; rounds_ = 0;
  uint8_t h[16];
  auto fail = [&] { src_ = nullptr; return false; };
  if (!seek(0)) return fail();
  for (uint8_t& b : h) b = uint8_t(byte());
  x_ = h[0]; y_ = h[1]; w_ = h[2]; h_ = h[3]; rate_ = h[5]; bands_ = h[6]; opaque_ = h[7] & 1; pictures_ = h[8] | h[9] << 8;
  start_ = u32(h + 12);
  if (!w_ || !h_ || x_ + w_ > 240 || y_ + h_ > 252 || !rate_ || !pictures_ || bands_ != (h_ + 15) / 16 || !h[4]) return fail();
  if (!seek(16u + 484u * uint32_t(coat % h[4]))) return fail();
  for (uint16_t& c : pal_) { int a = byte(), b = byte(); if (b < 0) return fail(); c = tint.on(uint16_t(a << 8 | b)); }
  picAt_ = start_; at_ = 0;
  if (!head()) return fail();
  for (picture %= pictures_; picture > 0; picture--) if (!next(1)) return fail();
  rounds_ = 0;
  steps_ = 2;
  return true;
}

bool Layer::head() {
  if (!seek(picAt_)) return false;
  int a = byte(), b = byte(), c = byte(), d = byte(), e = byte();
  if (e < 0) return false;
  len_ = uint32_t(a | b << 8 | c << 16);
  moved_ = uint16_t(d | e << 8);
  for (int i = 0; i < bands_; i++) { int l = byte(), m = byte(), h = byte(); if (h < 0) return false; band_[i] = uint32_t(l | m << 8 | h << 16); }
  for (int i = 0; i < bands_; i++) if (moved_ >> i & 1) for (uint8_t& v : wide_[i]) { int g = byte(); if (g < 0) return false; v = uint8_t(g); }
  line_ = -1;
  return len_ < 100000;
}

bool Layer::next(int steps) {
  steps_ = steps;
  if (pictures_ == 1) { rounds_++; steps_ = 0; return true; }
  for (int i = 0; i < steps; i++) {
    if (i) {  // only how long it is
      if (!seek(picAt_)) return false;
      int a = byte(), b = byte(), c = byte();
      if (c < 0) return false;
      len_ = uint32_t(a | b << 8 | c << 16);
      if (len_ > 100000) return false;
    }
    if (++at_ >= pictures_) { at_ = 0; picAt_ = start_; rounds_++; } else picAt_ += 3 + len_;
  }
  return head();
}

bool Layer::row(int y) {
  if (y == line_) return true;
  int band = y >> 4;
  if (line_ < 0 || line_ > y || line_ >> 4 != band) {
    if (!seek(start_ + band_[band])) return false;
    line_ = band * 16 - 1;
    memset(idx_, opaque_ ? 0 : 255, w_);
  }
  while (line_ < y) {
    for (int x = 0; x < w_;) {
      int o = byte();
      if (o < 0) return false;
      if (o == 0x7F) break;
      int n = o < 0x40 ? (o & 3) + 1 : o < 0x7F ? o - 0x3F : o < 0xC0 ? o - 0x7F : o - 0xBE;
      if (o < 0x40) x += o >> 2;
      if (x + n > w_) return false;
      if (o >= 0xC0) { int v = byte(); if (v < 0) return false; memset(idx_ + x, v, size_t(n)); }
      else if (o < 0x40 || o >= 0x80) {
        int left = n, to = x;
        while (left) {
          int k = have_ * Pack::kSector - pos_;
          if (k <= 0) { if (!seek(held_ * Pack::kSector + uint32_t(pos_))) return false; continue; }
          if (k > left) k = left;
          if (k < 5) for (int i = 0; i < k; i++) idx_[to + i] = in_[pos_ + i]; else memcpy(idx_ + to, in_ + pos_, size_t(k));
          pos_ += k; to += k; left -= k;
        }
      }
      x += n;
    }
    line_++;
  }
  const uint8_t* e = wide_[band] + (y >> 2 & 3) * 2;
  changed_ = moved_ >> band & 1 && e[0] != 255;
  if (changed_) { first_ = e[0]; last_ = e[1]; if (last_ < first_ || last_ >= w_) return false; }
  return true;
}

void Stage::begin() { y_ = from; whole_ = fresh_; fresh_ = false; }

void Stage::send(Canvas& c, int y, int a, int b) {
  for (int i = 0; i < kHoles && a <= b; i++) {
    const Hole& h = hole[i];
    if (!h.w || y < h.y || y >= h.y + h.h) continue;
    int d = y - h.y < h.r ? h.r - (y - h.y) : h.y + h.h - y <= h.r ? h.r - (h.y + h.h - 1 - y) : 0, in = 0;
    if (d) while (in < h.r && (h.r - in) * (h.r - in) + d * d > h.r * h.r + h.r) in++;
    int l = h.x + in, r = h.x + h.w - 1 - in;
    if (r < a || l > b) continue;
    if (l > a) {  // what is left of it, with the other holes still to go
      Hole keep = hole[i]; hole[i].w = 0;
      send(c, y, a, l - 1);
      hole[i] = keep;
    }
    a = r + 1;
  }
  if (a <= b) c.line(a, y, b - a + 1, out_ + a);
}

// Two parts of a and one of b.
static inline uint16_t twoOne(uint16_t p, uint16_t q) {
  uint32_t a = (p | uint32_t(p) << 16) & 0x07E0F81F, b = (q | uint32_t(q) << 16) & 0x07E0F81F;
  a = ((a * 21 + b * 11) >> 5) & 0x07E0F81F;
  return uint16_t(a | a >> 16);
}
// Every three rows become two, and every three pixels too. The whole row y is in out_, and a to b of it changed.
void Stage::shrink(Canvas& c, int y, int a, int b) {
  const int part = y % 3;
  uint16_t row[Layer::kWidth * 2 / 3];
  for (int x = 0, i = 0; x < Layer::kWidth; x += 3) { row[i++] = twoOne(out_[x], out_[x + 1]); row[i++] = twoOne(out_[x + 2], out_[x + 1]); }
  a = a > b ? 160 : a / 3 * 2; b = b < 0 ? -1 : b / 3 * 2 + 1;
  if (part) {
    const int l = a < a_ ? a : a_, r = b > b_ ? b : b_;
    for (int x = l; x <= r; x++) out_[x] = part == 1 ? twoOne(third_[x], row[x]) : twoOne(row[x], third_[x]);
    if (l <= r) send(c, y / 3 * 2 + part - 1, l, r);
  }
  memcpy(third_, row, sizeof(row));
  a_ = a; b_ = b;
}
bool Stage::moves(int y) const {
  for (const Layer* l : layer) {
    if (!l || !l->src_ || !l->steps_) continue;
    const int own = y - l->top();
    if (own >= 0 && own < l->h_ && (l->steps_ > 1 || l->bandMoved(own))) return true;
  }
  return false;
}

Stage::Step Stage::step(Canvas& c) {
  for (; y_ < to; y_++) {
    const int y = y_;
    int a = 240, b = -1;
    bool look = whole_;
    if (whole_) { a = 0; b = 239; }
    for (Layer* l : layer) {
      if (!l || !l->src_ || whole_) continue;
      int own = y - l->top();
      if (own < 0 || own >= l->h_ || !l->steps_) continue;
      if (l->steps_ > 1) {
        look = true;
        if (l->left() < a) a = l->left();
        if (l->left() + l->w_ - 1 > b) b = l->left() + l->w_ - 1;
      } else if (l->bandMoved(own)) look = true;
    }
    if (small && !look) look = moves(y / 3 * 3) || moves(y / 3 * 3 + 1) || moves(y / 3 * 3 + 2);  // three rows go together
    if (!look) continue;
    for (Layer* l : layer) {
      if (!l || !l->src_) continue;
      int own = y - l->top();
      if (own < 0 || own >= l->h_) continue;
      if (!l->row(own)) return Step::Failed;
      if (l->steps_ == 1 && l->changed_ && !whole_) {
        int p = l->flip_ ? l->w_ - 1 - l->last_ : l->first_, q = l->flip_ ? l->w_ - 1 - l->first_ : l->last_;
        if (l->left() + p < a) a = l->left() + p;
        if (l->left() + q > b) b = l->left() + q;
      }
    }
    if (a < 0) a = 0;
    if (b > 239) b = 239;
    const int from = a, till = b;
    if (small) { a = 0; b = 239; }
    if (a > b) continue;
    bool empty = true;
    for (Layer* l : layer) {
      if (!l || !l->src_) continue;
      int own = y - l->top();
      if (own < 0 || own >= l->h_) continue;
      int left = l->left(), p = a > left ? a : left, q = b < left + l->w_ - 1 ? b : left + l->w_ - 1;
      if (empty && (!l->opaque_ || p > a || q < b)) memset(out_ + a, 0, size_t(b - a + 1) * 2);
      empty = false;
      const uint16_t* pal = l->pal_;
      const uint8_t* i = l->idx_ + (l->flip_ ? l->w_ - 1 - (p - left) : p - left);
      const int by = l->flip_ ? -1 : 1;
      if (l->opaque_) { for (int x = p; x <= q; x++, i += by) out_[x] = pal[*i <= 241 ? *i : 0]; continue; }
      for (int x = p; x <= q; x++, i += by) {
        int v = *i;
        if (v == 255) continue;
        if (v <= 240) out_[x] = pal[v];
        else out_[x] = v < 248 ? blend(out_[x], pal[241], v - 240) : blend(out_[x], kInk, v - 247);
      }
    }
    if (empty) memset(out_ + a, 0, size_t(b - a + 1) * 2);
    if (small) shrink(c, y, from, till); else send(c, y, a, b);
    y_++;
    return Step::More;
  }
  for (Layer* l : layer) if (l) l->steps_ = 0;
  whole_ = false;
  return Step::Done;
}

}  // namespace mc
