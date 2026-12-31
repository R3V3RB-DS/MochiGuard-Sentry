#define WORDS_BUILTIN
#include "words.h"

#include <cstring>
#include <memory>
#include <new>

namespace mc {
namespace words {

static constexpr int kGroups = int(Group::Count), kSector = Pack::kSector;
static Pack::Source* from = nullptr;
static uint32_t size = 0;
static struct { uint16_t first, count; } group[kGroups];

static uint32_t u32(const uint8_t* p) { return p[0] | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }

void close() { from = nullptr; }
bool open() { return from; }

bool open(Pack::Source& s, uint32_t sectors) {
  close();
  std::unique_ptr<uint8_t[]> b(new (std::nothrow) uint8_t[kSector]);
  if (!b || sectors < 2 || !s.read(0, b.get(), 1) || memcmp(b.get(), "SNTRYWRD", 8) || u32(&b[8]) != kFormat || u32(&b[12]) > sectors) return false;
  // A file made for an older or newer program may have fewer or more groups. New ones are only ever added at the end.
  const uint32_t have = u32(&b[16]), all = u32(&b[20]);
  if (have > 60 || all > 60000) return false;
  for (int i = 0; i < kGroups; i++) {
    const uint32_t f = i < int(have) ? u32(&b[24 + size_t(i) * 8]) : 0, n = i < int(have) ? u32(&b[28 + size_t(i) * 8]) : 0;
    if (f > all || n > all - f) return false;
    group[i] = {uint16_t(f), uint16_t(n)};
  }
  // A file that was copied badly would say strange things, so all of it is looked at once.
  const uint32_t want = u32(&b[508]), n = u32(&b[12]);
  uint32_t crc = 0;
  for (uint32_t i = 1; i < n; i++) { if (!s.read(i, b.get(), 1)) return false; crc = crc32(crc, b.get(), size_t(kSector)); }
  if (crc != want) return false;
  size = n * kSector;
  from = &s;
  return true;
}

static int keptCount(Group g) { int n = 0; for (const Kept& k : kKept) n += k.group == int(g); return n; }
static int kept(Group g, int i, char* out, int cap) {
  for (const Kept& k : kKept) {
    if (k.group != int(g) || (g == Group::Step ? k.record != i : i-- > 0)) continue;
    if (k.length > cap) return 0;
    memcpy(out, kText + k.at, k.length);
    return k.length;
  }
  return 0;
}

int count(Group g) { return from && group[int(g)].count ? group[int(g)].count : keptCount(g); }

static int fromCard(Group g, int i, char* out, int cap) {
  if (i < 0 || i >= group[int(g)].count) return 0;
  std::unique_ptr<uint8_t[]> b(new (std::nothrow) uint8_t[kSector]);
  if (!b) return 0;
  uint32_t held = 0xFFFFFFFFu;
  auto copy = [&](uint32_t at, uint8_t* to, uint32_t n) {
    while (n) {
      if (at / kSector != held) { held = 0xFFFFFFFFu; if (!from->read(at / kSector, b.get(), 1)) return false; held = at / kSector; }
      const uint32_t in = at % kSector, c = n < kSector - in ? n : kSector - in;
      memcpy(to, &b[in], c);
      at += c; to += c; n -= c;
    }
    return true;
  };
  uint8_t w[8];
  if (!copy(kSector + (uint32_t(group[int(g)].first) + uint32_t(i)) * 4, w, 8)) { close(); return 0; }  // the card is gone
  const uint32_t a = u32(w), e = u32(w + 4);
  if (a >= e || e > size || e - a > uint32_t(cap)) return 0;
  if (!copy(a, reinterpret_cast<uint8_t*>(out), e - a)) { close(); return 0; }
  return out[e - a - 1] ? 0 : int(e - a);
}

int get(Group g, int i, char* out, int cap) {
  if (cap > 0) out[0] = 0;
  int n = from ? fromCard(g, i, out, cap) : 0;
  if (n) return n;
  if (g != Group::Step && i >= keptCount(g) && keptCount(g)) i %= keptCount(g);
  return kept(g, i, out, cap);
}

bool fields(Group g, int i, char* buf, int cap, const char** field, int n) {
  const int len = get(g, i, buf, cap);
  int at = 0;
  for (int k = 0; k < n; k++) {
    if (at >= len) return false;
    field[k] = buf + at;
    at += int(strlen(buf + at)) + 1;
  }
  return true;
}

}  // namespace words
}  // namespace mc
