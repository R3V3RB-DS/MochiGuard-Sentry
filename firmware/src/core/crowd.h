// Works out which records are one and the same thing, for the counters and lists only. The detectors keep every record, so nothing is missed.
#pragma once
#include "ble_detect.h"
#include "wifi_detect.h"

namespace mc {

// Marks the records that should not be shown, because another one stands for the same thing.
// Bluetooth: a private address that was swapped for a new one, one name on several addresses, and a gadget that uses both kinds of Bluetooth.
// Trackers, cameras, Flippers and skimmer parts are never marked.
void bleRepeats(const BleRecord* r, int n, uint32_t now, bool* repeat);
// WiFi: one network name on several access points counts once, and points says on how many. A hidden name from a box that also sends a visible one doesn't count.
void apRepeats(const ApRecord* a, int n, uint32_t now, bool* repeat, uint8_t* points);

// A counter that ignores a blip: the middle one of its last five values.
class Steady {
 public:
  void clear() { n_ = 0; }
  void add(int v) {
    if (n_ == kKeep) memmove(v_, v_ + 1, sizeof(v_[0]) * (kKeep - 1)); else n_++;
    v_[n_ - 1] = uint16_t(v);
  }
  int value() const;
 private:
  static constexpr int kKeep = 5;
  uint16_t v_[kKeep] = {0};
  int n_ = 0;
};

}  // namespace mc
