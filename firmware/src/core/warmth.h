// How close a hunted device is, in steps that hold still. A signal jumps by 10 dB while nobody moves, so the best of the last
// moments count, and a step down needs to last.
#pragma once
#include <cstdint>

namespace mc {

class Warmth {
 public:
  enum Step : uint8_t { Cold, Warm, VeryWarm, Hot, VeryHot, OnIt };  // far, a few metres, a metre, 2 feet, a foot, within reach
  // loud: how much stronger it sends than a Flipper Zero, in dB. The steps were set with one on a real board.
  void start(int loud) { *this = Warmth(); loud_ = loud; }
  void hear(int8_t rssi, uint32_t now);
  Step step() const { return step_; }
  int percent() const;            // for the ring: every step is a fifth of it, more or less
  int rssi() const { return int(value_ - 0.5f); }
  int trend() const { return value_ - slow_ > 2 ? 1 : value_ - slow_ < -2 ? -1 : 0; }
  uint32_t heard() const { return heard_; }  // 0: not yet
 private:
  static constexpr int kKeep = 8;
  static constexpr uint32_t kFresh = 2500, kHold = 1500;
  static constexpr int kFrom[6] = {-96, -88, -80, -76, -63, -52};
  int8_t last_[kKeep] = {0};
  uint32_t at_[kKeep] = {0};
  uint8_t next_ = 0;
  int loud_ = 0;
  float value_ = 0, slow_ = 0;
  uint32_t heard_ = 0, lowSince_ = 0;
  Step step_ = Cold;
};

}  // namespace mc
