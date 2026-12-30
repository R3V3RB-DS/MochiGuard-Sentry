#include "logbook.h"

namespace mc {

int LogBook::index(const Mac& m) const {
  for (int i = 0; i < n_; i++) if (e_[i].mac == m) return i;
  return -1;
}

const LogEntry* LogBook::find(const Mac& m) const {
  int i = index(m);
  return i < 0 ? nullptr : &e_[i];
}

void LogBook::hear(LogEntry& e, int8_t rssi, uint8_t channel, uint32_t clock) {
  if (rssi) {
    e.last = rssi;
    if (!e.best || rssi > e.best) e.best = rssi;
  }
  if (channel) e.channel = channel;
  if (clock) { e.seen = clock; if (!e.first) e.first = clock; }
  changed_ = true;
}

bool LogBook::add(const Event& ev, uint32_t now, uint32_t clock) {
  int i = index(ev.mac);
  if (i < 0) {
    if (n_ == kMax) return false;
    i = n_++;
    e_[i] = LogEntry();
    e_[i].mac = ev.mac;
  }
  LogEntry& e = e_[i];
  e.source = ev.source;
  if (ev.name[0]) snprintf(e.name, sizeof(e.name), "%s", ev.name);
  snprintf(e.what, sizeof(e.what), "%s", ev.threat == Threat::Count ? "" : threatInfo(ev.threat).title);
  at_[i] = now;
  met_[i] = true;
  hear(e, ev.rssi, ev.channel, clock);
  return true;
}

bool LogBook::sighting(const Mac& m, int8_t rssi, uint8_t channel, uint32_t now, uint32_t clock) {
  int i = index(m);
  if (i < 0) return false;
  LogEntry& e = e_[i];
  // After a restart, only the saved time can say whether it was away.
  bool back = met_[i] ? now - at_[i] >= kAwayMs : !(clock && e.seen && clock - e.seen < kAwayMs / 1000);
  at_[i] = now;
  met_[i] = true;
  if (back && e.visits < 0xFFFF) e.visits++;
  hear(e, rssi, channel, clock);
  return back;
}

void LogBook::remove(const Mac& m) {
  int i = index(m);
  if (i < 0) return;
  for (; i + 1 < n_; i++) { e_[i] = e_[i + 1]; at_[i] = at_[i + 1]; met_[i] = met_[i + 1]; }
  n_--;
  changed_ = true;
}

bool LogBook::load(const void* data, size_t len) {
  if (len % sizeof(LogEntry) || len / sizeof(LogEntry) > size_t(kMax)) return false;
  memcpy(static_cast<void*>(e_), data, len);
  n_ = int(len / sizeof(LogEntry));
  for (int i = 0; i < n_; i++) {
    e_[i].name[sizeof(e_[i].name) - 1] = 0;
    e_[i].what[sizeof(e_[i].what) - 1] = 0;
    met_[i] = false;
  }
  return true;
}

}  // namespace mc
