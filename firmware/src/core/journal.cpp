#include "journal.h"

namespace mc {

int Journal::line(Threat t, const Mac& m, const char* name) const {
  if (!onlyPresence(t) || m.isZero()) return -1;
  for (int i = n_ - 1; i >= 0; i--)
    if (e_[i].threat == t && (e_[i].mac == m || (t == Threat::Flipper && name[0] && !strncmp(e_[i].name, name, sizeof(e_[i].name) - 1)))) return i;
  return -1;
}

void Journal::toTop(int i) {
  JournalEntry e = e_[i];
  bool w = wait_[i];
  for (; i + 1 < n_; i++) { e_[i] = e_[i + 1]; wait_[i] = wait_[i + 1]; }
  e_[i] = e;
  wait_[i] = w;
}

void Journal::add(const Event& ev, uint32_t clock) {
  int old = line(ev.threat, ev.mac, ev.name), times = 1;
  if (old >= 0) { times = e_[old].times() + 1; toTop(old); }
  else if (n_ == kMax) toTop(0);
  else n_++;
  JournalEntry& e = e_[n_ - 1];
  char before[sizeof(e.name)] = {0};
  if (old >= 0) memcpy(before, e.name, sizeof(before));
  e = JournalEntry();
  e.clock = clock;
  e.mac = ev.mac;
  e.threat = ev.threat;
  e.source = ev.source;
  e.rssi = ev.rssi;
  e.setTimes(times);
  snprintf(e.name, sizeof(e.name), "%s", ev.name[0] ? ev.name : before);
  changed_ = true;
  wait_[n_ - 1] = true;
}

void Journal::heard(Threat t, const Mac& m, const char* name, uint32_t clock) {
  int i = line(t, m, name);
  if (i < 0) return;
  e_[i].clock = clock;
  toTop(i);
}

void Journal::clockSet(uint32_t clock, uint32_t uptimeSec) {
  for (int i = 0; i < n_; i++) {
    JournalEntry& e = e_[i];
    if (!e.clock || e.when() || e.clock > uptimeSec) continue;
    e.clock = clock - (uptimeSec - e.clock);
    changed_ = true;
  }
}

bool Journal::load(const void* data, size_t len) {
  if (len % sizeof(JournalEntry) || len / sizeof(JournalEntry) > size_t(kMax)) return false;
  memcpy(static_cast<void*>(e_), data, len);
  n_ = int(len / sizeof(JournalEntry));
  for (int i = 0; i < n_; i++) {
    e_[i].name[sizeof(e_[i].name) - 1] = 0;
    e_[i].clock = e_[i].when();  // counted from an earlier start, so it means nothing now
  }
  // Versions up to 14 wrote a new line each time. Put those together, the newest one stays.
  for (int i = n_ - 1; i > 0; i--) {
    int times = e_[i].times();
    for (int k = i - 1; k >= 0; k--) {
      if (e_[k].threat != e_[i].threat || line(e_[k].threat, e_[k].mac, e_[k].name) != i) continue;
      times += e_[k].times();
      for (int m = k; m + 1 < n_; m++) e_[m] = e_[m + 1];
      n_--; i--;
    }
    e_[i].setTimes(times);
  }
  return true;
}

}  // namespace mc
