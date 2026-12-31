// How close a hunted device is, in steps that hold still. A signal jumps by 10 dB while nobody moves, so the best of the last
// moments count, and a step down needs to last. Tags speak only every 2 to 5 seconds, so for those the last three messages count.
#pragma once
#include "ble_detect.h"

#include <cstdint>

namespace mc {

class Warmth {
 public:
  enum Step : uint8_t { Cold, Warm, VeryWarm, Hot, VeryHot, OnIt };  // far, a few metres, a metre, 2 feet, a foot, within reach
  // loud: how much stronger it sends than a Flipper Zero, in dB. The steps were set with one on a real board.
  void start(int loud) { *this = Warmth(); loud_ = float(loud); }
  void hear(int8_t rssi, uint32_t now);
  Step step() const { return step_; }
  int percent() const;            // for the ring: every step is a fifth of it, more or less
  int rssi() const { return int(value_ - 0.5f); }
  // Compared with the best spot of this hunt: 1 at it, -1 clearly past it, 0 no telling.
  int spot() const { return best_ - worst_ < 8 ? 0 : value_ >= best_ - 1.5f ? 1 : value_ < best_ - 9 ? -1 : 0; }
  int trend() const { return value_ - slow_ > 2 ? 1 : value_ - slow_ < -2 ? -1 : 0; }
  uint32_t heard() const { return heard_; }  // 0: not yet
 private:
  static constexpr int kKeep = 8;
  static constexpr uint32_t kFresh = 2500, kSlow = 11000, kHold = 1500;
  static constexpr float kTouch = -42;  // nothing a board hears is stronger, unless it sends louder than thought
  static constexpr int kFrom[6] = {-96, -88, -80, -76, -63, -52};
  int8_t last_[kKeep] = {0};
  uint32_t at_[kKeep] = {0};
  uint8_t next_ = 0;
  float loud_ = 0;
  float value_ = 0, slow_ = 0, best_ = 0, worst_ = 0;
  uint32_t heard_ = 0, lowSince_ = 0;
  Step step_ = Cold;
};

// How much louder than a Flipper Zero each kind sends, for start(). Only a guess to begin with: a louder one shows itself when
// it is close, and moves the steps along. So a guess is better too low than too high.
int loudness(BleKind k);

}  // namespace mc
