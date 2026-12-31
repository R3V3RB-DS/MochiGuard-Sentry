#include "places.h"

#include <algorithm>
#include <stdlib.h>

namespace mc {

constexpr int Places::kMax, Places::kNets;

const Places::Place* Places::find(const Mac& tag) const {
  for (const Place& p : p_) if (p.n && p.tag == tag) return &p;
  return nullptr;
}

bool Places::wants(const Mac& tag, int8_t rssi, uint32_t now) const {
  const Place* p = find(tag);
  if (!p) return true;
  const uint32_t at = at_[p - p_];
  return !at || rssi > p->best + 3 || now - at > 60000;
}

void Places::hear(const Mac& tag, int8_t rssi, uint32_t now, const Net* nets, int n) {
  if (n < 2 || tag.isZero()) return;  // one network alone could be anywhere within a street
  Place* to = const_cast<Place*>(find(tag));
  if (to && rssi <= to->best + 3 && match(tag, nets, n) >= 50) { at_[to - p_] = now ? now : 1; return; }  // still the same place
  if (!to) for (Place& p : p_) if (!to || !p.n || (to->n && uint16_t(turn_ - p.turn) > uint16_t(turn_ - to->turn))) { to = &p; if (!p.n) break; }
  *to = Place();
  to->tag = tag; to->best = rssi; to->turn = ++turn_;
  for (int i = 0; i < n; i++) {  // the strongest ones, in order
    int k = to->n < kNets ? to->n++ : kNets;
    if (k == kNets) { if (to->rssi[kNets - 1] >= nets[i].rssi) continue; k--; }
    for (; k > 0 && to->rssi[k - 1] < nets[i].rssi; k--) { to->rssi[k] = to->rssi[k - 1]; to->id[k] = to->id[k - 1]; }
    to->rssi[k] = nets[i].rssi; to->id[k] = nets[i].id;
  }
  at_[to - p_] = now ? now : 1;
  changed_ = true;
}

void Places::moved(const Mac& from, const Mac& to) {
  if (find(to)) return;
  if (Place* p = const_cast<Place*>(find(from))) { p->tag = to; changed_ = true; }
}

int Places::match(const Mac& tag, const Net* nets, int n) const {
  const Place* p = find(tag);
  if (!p || !n) return -1;
  float sum = 0, all = 0;
  for (int i = 0; i < p->n; i++) {
    const float w = float(std::max(10, p->rssi[i] + 100));  // strong ones say the most
    all += w;
    for (int k = 0; k < n; k++) if (nets[k].id == p->id[i]) { sum += w * std::max(0.1f, 1 - float(abs(nets[k].rssi - p->rssi[i])) / 35); break; }
  }
  for (int k = 0; k < n; k++) {  // a strong one that was not there then
    bool had = nets[k].rssi < -60;
    for (int i = 0; i < p->n; i++) had |= p->id[i] == nets[k].id;
    if (!had) all += float(nets[k].rssi + 100) / 2;
  }
  return std::min(100, int(sum * 100 / all + 0.5f));
}

bool Places::load(const void* data, size_t len) {
  if (len != sizeof(p_)) return false;
  memcpy(static_cast<void*>(p_), data, len);
  for (Place& p : p_) { if (p.n > kNets) { p = Place(); continue; } if (p.n && int16_t(p.turn - turn_) > 0) turn_ = p.turn; }
  return true;
}

}  // namespace mc
