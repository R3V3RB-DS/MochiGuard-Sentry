// Devices the person asked MochiGuard to remember, with when and how they were seen.
#pragma once
#include "types.h"

namespace mc {

struct LogEntry {
  Mac mac;
  Source source = Source::Ble;
  uint8_t channel = 0;
  char name[21] = {0};
  char what[32] = {0};       // why it was noticed, such as "Flipper Zero nearby"
  int8_t best = 0, last = 0; // signal strength, 0 = unknown
  uint16_t visits = 1;
  uint32_t first = 0, seen = 0;  // seconds since 1970, 0 when the clock was not set
};

class LogBook {
 public:
  static constexpr int kMax = 32;
  static constexpr uint32_t kAwayMs = 600000;  // gone this long counts as leaving
  // Adds the device, or updates the one already there. Returns false when full.
  bool add(const Event& e, uint32_t now, uint32_t clock);
  // Notes a sighting. Returns true when the device is back after being away.
  bool sighting(const Mac& m, int8_t rssi, uint8_t channel, uint32_t now, uint32_t clock);
  void remove(const Mac& m);
  const LogEntry* find(const Mac& m) const;
  int size() const { return n_; }
  const LogEntry& at(int i) const { return e_[i]; }
  void clear() { n_ = 0; }
  bool changed() { bool c = changed_; changed_ = false; return c; }
  const void* blob() const { return e_; }
  size_t blobSize() const { return size_t(n_) * sizeof(LogEntry); }
  bool load(const void* data, size_t len);
 private:
  int index(const Mac& m) const;
  void hear(LogEntry& e, int8_t rssi, uint8_t channel, uint32_t clock);
  LogEntry e_[kMax];
  uint32_t at_[kMax] = {0};     // when last seen since MochiGuard started
  bool met_[kMax] = {false};    // seen since MochiGuard started
  int n_ = 0;
  bool changed_ = false;
};

}  // namespace mc
