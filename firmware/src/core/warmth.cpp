#include "warmth.h"

#include <algorithm>

namespace mc {

constexpr int Warmth::kFrom[6];

void Warmth::hear(int8_t rssi, uint32_t now) {
  if (!rssi) return;
  const bool fresh = !heard_ || now - heard_ > 20000;
  heard_ = now ? now : 1;
  last_[next_] = rssi; at_[next_] = heard_;
  next_ = uint8_t((next_ + 1) % kKeep);
  int8_t v[kKeep];
  int n = 0;
  for (int i = 0; i < kKeep; i++) {  // strongest first
    if (!last_[i] || heard_ - at_[i] > kFresh) continue;
    int k = n++;
    for (; k > 0 && v[k - 1] < last_[i]; k--) v[k] = v[k - 1];
    v[k] = last_[i];
  }
  n = (n + 1) / 2;  // the better half
  float best = 0;
  for (int i = 0; i < n; i++) best += float(v[i]) / float(n);
  if (fresh) value_ = slow_ = best;
  value_ += (best - value_) * 0.3f;
  slow_ += (best - slow_) * 0.06f;
  const float x = value_ - float(loud_);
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
  const float x = value_ - float(loud_);
  const int top = step_ == OnIt ? -40 : kFrom[step_ + 1];
  const float in = std::min(1.0f, std::max(0.0f, (x - float(kFrom[step_])) / float(top - kFrom[step_])));
  return std::max(3, int((float(step_) + in) * 100 / 6));
}

}  // namespace mc
