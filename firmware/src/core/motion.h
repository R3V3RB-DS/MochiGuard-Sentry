// Notices a ride in a car, from how quickly networks come and go. A strong signal that is gone again within seconds was passed
// at speed: on foot it takes a minute or more to fade away.
#pragma once
#include "types.h"

namespace mc {

class Motion {
 public:
  void hear(const Mac& bssid, int8_t rssi);
  // Only time spent walking through all channels counts. On one channel, or while joining a network, silence means nothing.
  void tick(uint32_t ms);
  bool fast() const;                   // most likely in a car
  void depart();                       // the ride starts now
  void forget();                       // what was passed before no longer counts: only a new ride can be noticed
  bool settled() const;                // networks stay around again, or for minutes none was passed at speed
  int passed() const;                  // in the last minute, 6 at most
 private:
  static constexpr int kMost = 48, kPasses = 6;
  static constexpr uint32_t kGone = 20, kBrief = 25, kMinute = 60, kStays = 90, kParked = 240, kQuiet = 480;  // seconds
  static constexpr int8_t kStrong = -80;
  struct Net { uint32_t id = 0, first = 0, last = 0; int8_t peak = -127; };  // id 0: unused
  bool here(const Net& n, uint32_t least) const { return n.id && s_ - n.last <= kGone && n.last - n.first >= least; }
  Net n_[kMost];
  uint32_t s_ = 1, ms_ = 0, from_ = 0, pass_[kPasses] = {0};
  uint8_t at_ = 0;
};

}  // namespace mc
