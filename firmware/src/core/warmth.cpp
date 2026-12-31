#include "warmth.h"

#include <algorithm>
#include <cmath>

namespace mc {

constexpr int Warmth::kFrom[6];

// Studies that compared them heard Samsung's tag 5 to 10 dB above an AirTag, and a Tile about like an AirTag. Google asks its
// makers for at least 0 dBm.
int loudness(BleKind k) {
  switch (k) {
    case BleKind::Flipper: return 0;
    case BleKind::SmartTag: case BleKind::SmartTagNear: return 8;
    default: return isTracker(k) ? 3 : 6;
  }
}

void Warmth::hear(int8_t rssi, uint32_t now) {
  if (!rssi) return;
  const bool fresh = !heard_ || now - heard_ > 20000;
  const uint32_t gap = fresh ? 300 : now - heard_;
  heard_ = now ? now : 1;
  // A message and its answer to a question arrive together and count as one.
  const int before = (next_ + kKeep - 1) % kKeep;
  if (!fresh && last_[before] && heard_ - at_[before] < 40) { if (rssi > last_[before]) last_[before] = rssi; }
  else { last_[next_] = rssi; at_[next_] = heard_; next_ = uint8_t((next_ + 1) % kKeep); }
  int8_t v[kKeep];
  int n = 0;
  for (int back = 1; back <= kKeep; back++) {
    const int i = (next_ + kKeep - back) % kKeep;
    if (!last_[i] || heard_ - at_[i] > (back <= 3 && !fresh ? kSlow : kFresh)) continue;
    int k = n++;  // strongest first
    for (; k > 0 && v[k - 1] < last_[i]; k--) v[k] = v[k - 1];
    v[k] = last_[i];
  }
  n = (n + 1) / 2;  // the better half
  float best = 0;
  for (int i = 0; i < n; i++) best += float(v[i]) / float(n);
  if (fresh) value_ = slow_ = best_ = worst_ = best;
  const float dt = float(gap) / 1000;
  value_ += (best - value_) * (1 - expf(-dt / 0.85f));  // the same pace however often it speaks
  slow_ += (best - slow_) * (1 - expf(-dt / 4.8f));
  best_ = std::max(value_, best_ - dt * 0.05f);  // slowly forgotten, in case the thing itself moves
  worst_ = std::min(value_, worst_);
  loud_ = std::max(loud_, value_ - kTouch);
  const float x = value_ - loud_;
  int to = Cold;
  while (to < OnIt && x >= float(kFrom[to + 1])) to++;
  if (fresh || to > step_) { step_ = Step(to); lowSince_ = 0; }
  else if (to < step_ && x < float(kFrom[step_] - 3)) {
    if (!lowSince_) lowSince_ = heard_;
    else if (heard_ - lowSince_ > kHold) { step_ = Step(to); lowSince_ = 0; }
  } else lowSince_ = 0;
}

int Warmth::percent() const {
  if (!heard_) return 0;
  const float x = value_ - loud_;
  const int top = step_ == OnIt ? -40 : kFrom[step_ + 1];
  const float in = std::min(1.0f, std::max(0.0f, (x - float(kFrom[step_])) / float(top - kFrom[step_])));
  return std::max(3, int((float(step_) + in) * 100 / 6));
}

}  // namespace mc
