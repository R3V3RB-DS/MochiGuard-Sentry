// What happened and when. Holds the newest events and drops the oldest by itself.
// A device has one line, however often it comes back. Every attack keeps its own.
#pragma once
#include "types.h"

namespace mc {

struct JournalEntry {
  uint32_t clock = 0;  // seconds since 1970. Below kRealTime: seconds since this start, as the time was not known yet
  Mac mac;
  Threat threat = Threat::Count;
  Source source = Source::Wifi;
  int8_t rssi = 0;
  char name[21] = {0};
  // How often the device was noticed, with a check, as versions up to 14 left these two bytes unused.
  uint8_t times_ = 1, check_ = 1 ^ 0xA5;
  int times() const { return (times_ ^ 0xA5) == check_ && times_ ? times_ : 1; }
  void setTimes(int n) { times_ = uint8_t(n > 255 ? 255 : n); check_ = times_ ^ 0xA5; }
  // There is one real device behind this, on the air, that a fox hunt could follow.
  bool huntable() const {
    return !mac.isZero() && threat != Threat::Deauth && threat != Threat::DeauthNearby &&
           threat != Threat::ClonedAp && threat != Threat::AuthFlood;
  }
  static constexpr uint32_t kRealTime = 1700000000;
  uint32_t when() const { return clock >= kRealTime ? clock : 0; }  // 0 = unknown
};

class Journal {
 public:
  static constexpr int kMax = 60;
  void add(const Event& e, uint32_t clock);
  // The device is still around: only its time changes. Not worth a save by itself, as this happens all the time.
  void heard(Threat t, const Mac& m, const char* name, uint32_t clock);
  // A tracker changed its address, so its line has to know the new one.
  void moved(const Mac& from, const Mac& to) { for (int i = 0; i < n_; i++) if ((e_[i].threat == Threat::Tracker || e_[i].threat == Threat::TrackerFound) && e_[i].mac == from) e_[i].mac = to; }
  // The time has just become known, so events since this start can be dated.
  void clockSet(uint32_t clock, uint32_t uptimeSec);
  int size() const { return n_; }
  const JournalEntry& at(int newestFirst) const { return e_[n_ - 1 - newestFirst]; }
  void clear() { n_ = 0; changed_ = true; }
  // What still has to go on the memory card.
  bool pending() const { for (int i = 0; i < n_; i++) if (wait_[i]) return true; return false; }
  bool pending(int newestFirst) const { return wait_[n_ - 1 - newestFirst]; }
  void written() { for (bool& w : wait_) w = false; }
  bool changed() { bool c = changed_; changed_ = false; return c; }
  const void* blob() const { return e_; }
  size_t blobSize() const { return size_t(n_) * sizeof(JournalEntry); }
  bool load(const void* data, size_t len);
 private:
  int line(Threat t, const Mac& m, const char* name) const;  // where this device already is, or -1
  void toTop(int i);
  JournalEntry e_[kMax];  // oldest first
  bool wait_[kMax] = {false};
  int n_ = 0;
  bool changed_ = false;
};

static_assert(sizeof(JournalEntry) == 36, "saved logs of older versions have to load");

}  // namespace mc
