// Where a tag was heard. The board has no GPS and one signal has no direction, but the WiFi networks around at that moment, and how
// strong each was, are like a fingerprint of the place. Comparing it with the networks around now tells if you are back there.
#pragma once
#include "types.h"

namespace mc {

struct Net { uint32_t id; int8_t rssi; };  // id: a fingerprint of the access point's address
inline uint32_t netId(const Mac& m) { return fnv1a(m.b, 6) | 1; }

class Places {
 public:
  static constexpr int kMax = 10, kNets = 6;
  // Whether this signal is worth comparing places for: the first, a stronger one, or the first in a minute.
  bool wants(const Mac& tag, int8_t rssi, uint32_t now) const;
  // Keeps the place where the tag was strongest, until it is heard somewhere else.
  void hear(const Mac& tag, int8_t rssi, uint32_t now, const Net* nets, int n);
  void moved(const Mac& from, const Mac& to);
  bool knows(const Mac& tag) const { return find(tag) != nullptr; }
  // How much this place is like the one where the tag was heard, 0 to 100. -1 when nobody can tell.
  int match(const Mac& tag, const Net* nets, int n) const;
  void clear() { *this = Places(); changed_ = true; }
  bool changed() { bool c = changed_; changed_ = false; return c; }
  const void* blob() const { return p_; }
  static constexpr size_t blobSize() { return sizeof(p_); }
  bool load(const void* data, size_t len);
 private:
  struct Place { uint32_t id[kNets]; int8_t rssi[kNets]; Mac tag; int8_t best; uint8_t n; uint16_t turn; };
  static_assert(sizeof(Place) == 40, "saved places have to load after an update");
  const Place* find(const Mac& tag) const;
  Place p_[kMax] = {};
  uint32_t at_[kMax] = {0};  // when each was last compared, 0: before the start
  uint16_t turn_ = 0;        // the oldest one makes room
  bool changed_ = false;
};

}  // namespace mc
