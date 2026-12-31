#include "pals.h"

#include <algorithm>
#include <cstring>

namespace mc {

bool Pals::meet(const Pal& who, uint16_t day, bool again) {
  if (!who.code || who.code == s_.mine) return false;
  Pal n = who;
  n.dates = 1; n.games = 0; n.friends = 0; n.day = day;
  int i = 0;
  while (i < kMax && s_.p[i].code && s_.p[i].code != who.code) i++;
  if (i < kMax && s_.p[i].code) {
    const Pal& o = s_.p[i];
    n.dates = uint16_t(std::min(65535, o.dates + (again ? 0 : 1))); n.games = o.games; n.friends = o.friends;
    if (!day) n.day = o.day;
  } else if (i == kMax) {
    for (i = kMax - 1; i >= 0 && s_.p[i].friends; i--) {}
    if (i < 0) return false;
  }
  for (; i > 0; i--) s_.p[i] = s_.p[i - 1];
  s_.p[0] = n;
  return true;
}

void Pals::remove(uint32_t code) {
  const Pal* p = find(code);
  if (!p) return;
  for (int i = int(p - s_.p); i < kMax; i++) s_.p[i] = i + 1 < kMax ? s_.p[i + 1] : Pal();
}

bool Pals::load(const void* data, size_t len) {
  if (len != sizeof(s_)) return false;
  memcpy(static_cast<void*>(&s_), data, len);
  return true;
}

}  // namespace mc
