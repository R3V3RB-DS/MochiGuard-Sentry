#include "motion.h"

namespace mc {

void Motion::hear(const Mac& m, int8_t rssi) {
  // One router often has several names, each with an address that differs a little at the start or the end.
  uint32_t id = (uint32_t(m.b[1]) << 24 | uint32_t(m.b[2]) << 16 | uint32_t(m.b[3]) << 8 | m.b[4]) * 33u ^ uint32_t(m.b[5] >> 3);
  if (!id) id = 1;
  Net* to = &n_[0];
  for (Net& n : n_) {
    if (n.id == id) { n.last = s_; if (rssi > n.peak) n.peak = rssi; return; }
    if (to->id && (!n.id || n.last < to->last)) to = &n;
  }
  to->id = id; to->first = to->last = s_; to->peak = rssi;
}

void Motion::tick(uint32_t ms) {
  ms_ += ms;
  if (ms_ < 1000) return;
  s_ += ms_ / 1000; ms_ %= 1000;
  for (Net& n : n_) {
    if (!n.id || s_ - n.last <= kGone) continue;
    if (n.peak >= kStrong && n.last - n.first <= kBrief) { pass_[at_] = s_; at_ = uint8_t((at_ + 1) % kPasses); }
    n.id = 0;
  }
}

int Motion::passed() const {
  int c = 0;
  for (uint32_t p : pass_) c += p && s_ - p <= kMinute;
  return c;
}

bool Motion::fast() const {
  int stay = 0;
  for (const Net& n : n_) stay += here(n, kStays);
  return passed() == kPasses && stay <= kPasses / 2;  // a phone and the car's own WiFi come along
}

void Motion::depart() { from_ = s_; }

void Motion::forget() { for (uint32_t& p : pass_) p = 0; }

bool Motion::settled() const {
  int stay = 0;
  uint32_t last = from_;
  for (const Net& n : n_) stay += n.first > from_ && here(n, kParked);
  for (uint32_t p : pass_) if (p > last) last = p;
  return stay >= 3 || s_ - last > kQuiet;
}

}  // namespace mc
