// Decides which events reach the screen, and keeps the recent history.
#pragma once
#include "journal.h"
#include "lists.h"
#include "logbook.h"
#include "types.h"

namespace mc {

struct Alert {
  uint32_t id = 0;
  Event ev;
  uint32_t at = 0;
  uint16_t repeats = 1;
  bool open = false;  // still waiting for the person
};

class AlertCenter : public EventSink {
 public:
  static constexpr int kHistory = 24;
  AlertCenter(const DeviceLists& lists, LogBook& log, Journal& journal) : lists_(lists), log_(log), journal_(journal) {}
  // clock is the time in seconds since 1970, or 0 when unknown.
  void tick(uint32_t now, uint32_t clock = 0) {
    now_ = now; clock_ = clock;
    // A tracker that was just found is only news for a moment. It stays in the log and the lists.
    // In a car the same goes for cameras, so that nobody has to tap the screen on the road.
    for (Alert& a : a_) if (a.open && (a.ev.threat == Threat::TrackerFound || (road_ && a.ev.threat == Threat::Camera)) && now - a.at > kNewsMs && now - a.at < 0x80000000u) a.open = false;
  }
  void road(bool on) { road_ = on; }
  static constexpr uint32_t kNewsMs = 40000;
  void setMuted(uint32_t mask) { muted_ = mask; }  // one bit per Threat
  uint32_t muted() const { return muted_; }
  void report(const Event& e) override;
  // Updates the logbook when a saved or blocked device is heard.
  void sighting(const Mac& m, Source src, int8_t rssi, uint8_t channel);

  // Highest priority open alert, or nullptr.
  const Alert* current() const;
  const Alert* byId(uint32_t id) const;
  void close(uint32_t id);
  void closeAllFor(const Mac& m, const char* flipperName = nullptr);
  void closeAllOf(Threat t);
  void snooze(Threat t, uint32_t ms);
  int count() const { return n_; }
  const Alert& at(int newestFirst) const { return a_[(head_ - 1 - newestFirst + 2 * kHistory) % kHistory]; }
  // How worrying things are, from what happened in the last half hour.
  enum class Level : uint8_t { Calm, Raised, High, Attack };
  Level level() const;
  // Who attacked in the last half hour, newest first, each counted once. Forged attacks hide their sender, so of those each kind counts as one.
  // Leaves out allowed devices, and threats that only say that something is around.
  int attackers(const Alert** out, int cap) const;
  // A full sweep found nothing, so alerts that were already dealt with stop counting.
  void allClear() { if (openCount()) return; clearAt_ = now_; cleared_ = true; }
  // Goes up with every sign of an attack, also ones that are not shown again.
  uint32_t attackSigns() const { return signs_; }
  int openCount() const { int n = 0; for (int i = 0; i < n_; i++) n += at(i).open; return n; }
  // Remembers from the saved log what was already pointed out, so a restart does not repeat it.
  void recall();
  void clear() { n_ = 0; for (Alert& a : a_) a = Alert(); }
  void clearClosed();  // forgets everything that no longer waits for an answer

 private:
  bool road_ = false;
  const DeviceLists& lists_;
  LogBook& log_;
  Journal& journal_;
  void visit(const ListEntry& l, const Event& e);
  void addUp(const Event& e);
  // Devices already pointed out. A harmless one is quiet until it has been gone for a day. One that could be
  // aimed at the person, such as a tracker, is pointed out again after six hours.
  struct Known { uint32_t key = 0, heard = 0; };
  static constexpr int kKnown = 64;
  static constexpr uint32_t kDayMs = 86400000, kAgainMs = 21600000, kSoonMs = 600000;
  Known known_[kKnown];
  static uint32_t keyOf(Threat t, const Mac& m, const char* name);
  Known* knownFor(uint32_t key);  // the slot it is in, or nullptr
  void remember(uint32_t key);
  uint32_t stamp() const { return clock_ ? clock_ : now_ / 1000 + 1; }
  Alert a_[kHistory];
  int head_ = 0, n_ = 0;
  uint32_t clearAt_ = 0, signs_ = 0;
  bool cleared_ = false;
  uint32_t now_ = 0, clock_ = 0, nextId_ = 1, muted_ = 0;
  uint32_t snoozeUntil_[size_t(Threat::Count)] = {0};
  bool snoozed_[size_t(Threat::Count)] = {false};
};

}  // namespace mc
