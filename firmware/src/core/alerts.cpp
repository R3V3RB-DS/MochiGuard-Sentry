#include "alerts.h"

#include <memory>
#include <new>

namespace mc {

static constexpr uint32_t kQuietMs = 300000;  // same thing again within 5 minutes updates the old alert

void AlertCenter::report(const Event& e) {
  size_t t = size_t(e.threat);
  if (t >= size_t(Threat::Count) || (muted_ >> t & 1)) return;
  if (!onlyPresence(e.threat)) signs_++;
  if (snoozed_[t]) {
    if (int32_t(now_ - snoozeUntil_[t]) < 0) return;
    snoozed_[t] = false;
  }
  // Allowing silences devices, but never forged traffic that merely carries an
  // allowed address (threats with no Allow button). A Flipper Zero can change
  // its address, so there the name counts too.
  if (threatInfo(e.threat).actions & ActAllow) {
    const ListEntry* l = lists_.match(e.mac, e.threat == Threat::Flipper ? e.name : nullptr);
    if (l && l->kind == ListKind::Allow) return;
    // Saved and blocked devices are written down quietly unless they attack.
    if (l && onlyPresence(e.threat) && e.threat != Threat::Returned) {
      if (l->mac != e.mac) { Event seen = e; seen.mac = l->mac; visit(*l, seen); }
      return;
    }
  }
  for (int i = 0; i < n_; i++) {
    Alert& a = a_[(head_ - 1 - i + 2 * kHistory) % kHistory];
    if (a.ev.threat == e.threat && a.ev.mac == e.mac && (a.open || now_ - a.at < kQuietMs)) {
      if (a.repeats < 0xFFFF) a.repeats++;
      if (a.open) { a.ev = e; a.at = now_; }
      return;
    }
  }
  if (onlyPresence(e.threat) && e.threat != Threat::Returned) {
    uint32_t key = keyOf(e.threat, e.mac, e.name);
    if (Known* k = knownFor(key)) {
      bool serious = threatInfo(e.threat).critical;
      uint32_t gone = now_ - k->heard;
      // These two are about what a device does right now, so tell it again soon.
      bool acting = e.threat == Threat::FakeKeyboard || e.threat == Threat::PairingMode || e.threat == Threat::TrackerFound;
      if (gone < (acting ? kSoonMs : serious ? kAgainMs : kDayMs)) {
        // Still written in the log when it comes back after a while.
        if (gone > 1800000 && !serious) journal_.add(e, stamp()); else journal_.heard(e.threat, e.mac, e.name, stamp());
        if (!serious) k->heard = now_;
        return;
      }
    }
    remember(key);
  }
  // One attack can hit many networks or keep changing its address. That is one thing to answer, not dozens.
  if (!onlyPresence(e.threat)) {
    int same = 0;
    Alert* newest = nullptr;
    for (int i = 0; i < n_; i++) {
      Alert& a = a_[(head_ - 1 - i + 2 * kHistory) % kHistory];
      if (a.ev.threat != e.threat || (!a.open && now_ - a.at >= kQuietMs)) continue;
      if (!newest || (a.open && !newest->open)) newest = &a;
      same++;
    }
    if (same >= (threatInfo(e.threat).critical ? 3 : 2)) {
      if (newest->repeats < 0xFFFF) newest->repeats++;
      if (newest->open) {
        newest->ev = e; newest->at = now_;
        snprintf(newest->ev.detail, sizeof(newest->ev.detail), "Several at once. Latest: %.46s", e.detail);
      }
      return;
    }
  }
  journal_.add(e, stamp());
  // Found trackers share one alert. All of them are in the log.
  if (e.threat == Threat::TrackerFound)
    for (Alert& a : a_) if (a.id && a.open && a.ev.threat == e.threat) {
      a.ev = e; a.at = now_;
      if (a.repeats < 0xFFFF) a.repeats++;
      return;
    }
  if (e.threat == Threat::Tracker) for (Alert& a : a_) if (a.open && a.ev.threat == Threat::TrackerFound && a.ev.mac == e.mac) a.open = false;
  // Never push out a red alert that nobody has answered yet for a lesser one.
  if (n_ == kHistory && a_[head_].open && threatInfo(a_[head_].ev.threat).critical && !threatInfo(e.threat).critical) return;
  Alert& a = a_[head_];
  a = Alert();
  a.id = nextId_++;
  a.ev = e;
  a.at = now_;
  a.open = true;
  head_ = (head_ + 1) % kHistory;
  if (n_ < kHistory) n_++;
  addUp(e);
}

uint32_t AlertCenter::keyOf(Threat t, const Mac& m, const char* name) {
  // Flippers can change address, so those go by name.
  uint32_t h = t == Threat::Flipper && name[0] ? fnv1a(name, strlen(name)) : fnv1a(m.b, 6);
  h = h * 31 + uint32_t(t) + 1;
  return h ? h : 1;
}
AlertCenter::Known* AlertCenter::knownFor(uint32_t key) {
  for (Known& k : known_) if (k.key == key) return &k;
  return nullptr;
}
void AlertCenter::remember(uint32_t key) {
  Known* slot = knownFor(key);
  if (!slot) {
    slot = known_;
    for (Known& k : known_) { if (!k.key) { slot = &k; break; } if (now_ - k.heard > now_ - slot->heard) slot = &k; }
  }
  slot->key = key;
  slot->heard = now_;
}
void AlertCenter::recall() {
  for (int i = journal_.size() - 1; i >= 0; i--) {
    const JournalEntry& e = journal_.at(i);
    if (e.threat < Threat::Count && onlyPresence(e.threat) && e.threat != Threat::Returned && e.threat != Threat::TrackerFound && !threatInfo(e.threat).critical)
      remember(keyOf(e.threat, e.mac, e.name));
  }
}

// Knocking devices off and offering a fake copy are two halves of one attack.
void AlertCenter::addUp(const Event& e) {
  if (e.threat != Threat::Deauth && e.threat != Threat::EvilTwin) return;
  Threat other = e.threat == Threat::Deauth ? Threat::EvilTwin : Threat::Deauth;
  for (int i = 0; i < n_; i++) {
    const Alert& a = at(i);
    if (a.ev.threat != other || now_ - a.at > kQuietMs) continue;
    Event both = e.threat == Threat::EvilTwin ? e : a.ev;  // the fake copy is the one worth finding
    const ListEntry* l = lists_.match(both.mac, nullptr);
    if (l && l->kind == ListKind::Allow) continue;
    both.threat = Threat::WifiTheft;
    snprintf(both.detail, sizeof(both.detail), "Forged disconnects together with a fake copy");
    report(both);
    return;
  }
}

AlertCenter::Level AlertCenter::level() const {
  Level worst = Level::Calm;
  for (int i = 0; i < n_; i++) {
    const Alert& a = at(i);
    bool red = threatInfo(a.ev.threat).critical;
    if (red && a.open) return Level::Attack;
    if (now_ - a.at > 1800000 || (a.ev.threat == Threat::TrackerFound && !a.open)) continue;
    if (cleared_ && !a.open && int32_t(a.at - clearAt_) <= 0) continue;
    if (red) worst = Level::High;
    else if (worst == Level::Calm) worst = Level::Raised;
  }
  return worst;
}

int AlertCenter::attackers(const Alert** out, int cap) const {
  auto forged = [](Threat t) { return t == Threat::Deauth || t == Threat::DeauthNearby || t == Threat::ClonedAp || t == Threat::AuthFlood || t == Threat::BeaconFlood || t == Threat::BleSpam || t == Threat::DhcpStarve; };
  int n = 0;
  for (int i = 0; i < n_ && n < cap; i++) {
    const Alert& a = at(i);
    Threat t = a.ev.threat;
    if (onlyPresence(t) || t == Threat::WifiTheft) continue;  // the second one repeats two others
    if (!a.open && (now_ - a.at > 1800000 || (cleared_ && int32_t(a.at - clearAt_) <= 0))) continue;
    if (!forged(t)) if (const ListEntry* l = lists_.match(a.ev.mac, nullptr)) if (l->kind == ListKind::Allow) continue;
    if (t == Threat::DeauthNearby) t = Threat::Deauth;
    bool known = false;
    for (int k = 0; k < n; k++) {
      Threat o = out[k]->ev.threat == Threat::DeauthNearby ? Threat::Deauth : out[k]->ev.threat;
      known |= o == t ? forged(t) || out[k]->ev.mac == a.ev.mac : !forged(t) && !forged(o) && out[k]->ev.mac == a.ev.mac;
    }
    if (!known) out[n++] = &a;
  }
  return n;
}

void AlertCenter::sighting(const Mac& m, Source src, int8_t rssi, uint8_t channel) {
  const ListEntry* l = lists_.match(m, nullptr);
  if (!l || l->kind == ListKind::Allow) return;
  Event e;
  e.source = src;
  e.mac = m;
  e.rssi = rssi;
  e.channel = channel;
  visit(*l, e);
}

// A saved or blocked device was heard.
void AlertCenter::visit(const ListEntry& l, const Event& heard) {
  if (!log_.sighting(l.mac, heard.rssi, heard.channel, now_, clock_)) return;
  Event e = heard;
  e.threat = Threat::Returned;
  snprintf(e.detail, sizeof(e.detail), "%s", l.name);
  snprintf(e.name, sizeof(e.name), "%s", l.name);
  if (l.flags & Warn) report(e); else journal_.add(e, stamp());
}

const Alert* AlertCenter::current() const {
  const Alert* best = nullptr;
  for (int i = 0; i < n_; i++) {
    const Alert& a = at(i);
    if (!a.open) continue;
    if (!best || (threatInfo(a.ev.threat).critical && !threatInfo(best->ev.threat).critical)) best = &a;
  }
  return best;
}

const Alert* AlertCenter::byId(uint32_t id) const {
  for (int i = 0; i < n_; i++) if (at(i).id == id) return &at(i);
  return nullptr;
}

void AlertCenter::close(uint32_t id) {
  for (Alert& a : a_) if (a.id == id && id) { a.open = false; a.at = now_; }
}

void AlertCenter::closeAllFor(const Mac& m, const char* flipperName) {
  for (Alert& a : a_) {
    bool named = flipperName && *flipperName && a.ev.threat == Threat::Flipper && !strcmp(a.ev.name, flipperName);
    if (a.open && (a.ev.mac == m || named)) { a.open = false; a.at = now_; }
  }
}

void AlertCenter::clearClosed() {
  int kept = 0;
  std::unique_ptr<Alert[]> keep(new (std::nothrow) Alert[kHistory]);
  if (!keep) return;
  for (int i = n_ - 1; i >= 0; i--) if (at(i).open) keep[kept++] = at(i);  // oldest first
  clear();
  for (int i = 0; i < kept; i++) a_[i] = keep[i];
  n_ = kept; head_ = kept % kHistory;
}

void AlertCenter::closeAllOf(Threat t) {
  for (Alert& a : a_) if (a.open && a.ev.threat == t) { a.open = false; a.at = now_; }
}

void AlertCenter::snooze(Threat t, uint32_t ms) {
  snoozed_[size_t(t)] = true;
  snoozeUntil_[size_t(t)] = now_ + ms;
  closeAllOf(t);
}

}  // namespace mc
