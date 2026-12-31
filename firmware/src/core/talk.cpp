#include "talk.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

#include "words.h"

namespace mc {

void Talk::fresh() { feeling[0] = why[0] = more[0] = key_[0] = 0; secret_ = write_ = false; step_ = Done; lines = buttons = 0; }

bool Talk::go(uint16_t step, Age age, bool diary, const char* name, uint32_t random) {
  constexpr int kMost = 1000;
  std::unique_ptr<char[]> b(new (std::nothrow) char[kMost]);
  const int n = b ? words::get(words::Group::Step, step, b.get(), kMost) : 0;
  if (n < 5) return false;
  const uint8_t* p = reinterpret_cast<const uint8_t*>(b.get());
  const uint8_t who = age == Age::Adult ? 4 : age == Age::Teen ? 2 : 1;  // the gentlest words when nobody said
  int at = 3;
  auto text = [&]() { const char* s = at < n ? b.get() + at : ""; at += int(strlen(s)) + 1; return s; };
  snprintf(key_, sizeof(key_), "%s", text());
  step_ = step;
  secret_ = secret_ || (p[0] & 1);
  write_ = p[0] & 2;
  lines = buttons = 0;
  for (int i = 0; i < p[1] && at + 4 < n; i++) {
    const uint8_t whom = p[at], act = p[at + 1], prop = p[at + 2], ways = p[at + 3];
    at += 4;
    const bool mine = whom & who && (!(whom & 8) || diary) && lines < kLines;
    for (int k = 0, pick = int(random % (ways ? ways : 1)); k < ways; k++) {
      const char* s = text();
      if (!mine || k != pick) continue;
      Line& l = line[lines++];
      l.act = act; l.prop = int8_t(int(prop) - 1);
      size_t o = 0;
      for (; *s && o + 1 < sizeof(l.text); s++) {
        if (*s != 1) { l.text[o++] = *s; continue; }
        for (const char* c = name; *c && o + 1 < sizeof(l.text); c++) l.text[o++] = *c;
      }
      l.text[o] = 0;
    }
    random = random / 7 + 13;
  }
  for (int i = 0; i < p[2] && at + 4 < n; i++) {
    const uint8_t whom = p[at], icon = p[at + 1];
    const uint16_t next = uint16_t(p[at + 2] | p[at + 3] << 8);
    at += 4;
    const char* s = text();
    if (!(whom & who) || buttons >= kButtons) continue;
    Button& o = button[buttons++];
    o.icon = icon; o.next = next;
    snprintf(o.label, sizeof(o.label), "%s", s);
  }
  return lines && buttons;
}

uint16_t Talk::choose(int i) {
  if (i < 0 || i >= buttons) return Done;
  const Button& b = button[i];
  if (!strcmp(key_, "Feeling")) snprintf(feeling, sizeof(feeling), "%s", b.label);
  else if (!strcmp(key_, "Why")) snprintf(why, sizeof(why), "%s", b.label);
  else if (key_[0]) { size_t n = strlen(more); snprintf(more + n, sizeof(more) - n, "%s%s: %s", n ? ". " : "", key_, b.label); }
  return b.next;
}

}  // namespace mc
