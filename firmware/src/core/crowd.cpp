#include "crowd.h"

#include <strings.h>

#include "camera_match.h"

#include <algorithm>

namespace mc {

// Some gadgets put this in front of their name on low energy Bluetooth.
static const char* plainName(const char* n) { return !strncmp(n, "LE-", 3) || !strncmp(n, "LE_", 3) ? n + 3 : n; }

// Two addresses one apart are the two radios of one gadget.
static bool neighbours(const Mac& a, const Mac& b) {
  int d = a.b[5] - b.b[5];
  return !memcmp(a.b, b.b, 5) && d >= -1 && d <= 1;
}

void bleRepeats(const BleRecord* r, int n, uint32_t now, bool* repeat) {
  auto ordinary = [&](int i) { return r[i].near(now) && !r[i].notable() && !r[i].typed; };
  bool done[BleDetector::kMax] = {false};
  n = std::min(n, int(BleDetector::kMax));
  for (int i = 0; i < n; i++) repeat[i] = false;
  for (int i = 0; i < n; i++) {
    if (done[i] || !ordinary(i)) continue;
    if (!r[i].name[0]) {
      if (r[i].source == Source::Classic && !r[i].privateAddress)
        for (int k = 0; k < n; k++) if (k != i && !r[k].privateAddress && r[k].source == Source::Ble && ordinary(k) && neighbours(r[i].mac, r[k].mac)) { repeat[i] = true; break; }
      continue;
    }
    // Everything with this name. Addresses that stay the same are different gadgets, so there are at least that many.
    const char* name = plainName(r[i].name);
    auto same = [&](int k) { return k >= i && r[k].name[0] && ordinary(k) && !strcasecmp(plainName(r[k].name), name); };
    int fixed = 0, classic = 0;
    for (int k = i; k < n; k++) if (same(k)) { classic += r[k].source == Source::Classic; fixed += r[k].source == Source::Ble && !r[k].changing(); }
    int best = i;
    for (int k = i; k < n; k++) if (same(k) && r[k].strength.value() > r[best].strength.value()) best = k;
    for (int k = i; k < n; k++) {
      if (!same(k)) continue;
      done[k] = true;
      bool keep = !fixed && !classic ? k == best : fixed >= classic ? r[k].source == Source::Ble && !r[k].changing() : r[k].source == Source::Classic;
      if (!keep) repeat[k] = true;
    }
  }
  // An address that went quiet just as a similar one turned up. Each new one takes over from one old one only.
  bool taken[BleDetector::kMax] = {false};
  for (int i = 0; i < n; i++) {
    if (repeat[i] || !ordinary(i) || r[i].name[0] || !r[i].changing() || now - r[i].lastSeen < 4000) continue;
    int best = -1, gap = 11;
    for (int k = 0; k < n; k++) {
      if (k == i || taken[k] || repeat[k] || !ordinary(k) || r[k].name[0] || !r[k].changing()) continue;
      if (r[k].clues.what != r[i].clues.what || r[k].clues.maker != r[i].clues.maker) continue;
      int32_t after = int32_t(r[k].firstSeen - r[i].lastSeen);
      int apart = abs(r[k].strength.value() - r[i].strength.value());
      if (after > -3000 && after < 15000 && apart < gap) { best = k; gap = apart; }
    }
    if (best >= 0) { taken[best] = true; repeat[i] = true; }
  }
}

// One access point sends each of its networks from an address that differs only at the ends.
static bool sameBox(const ApRecord& a, const ApRecord& b) {
  int d = a.bssid.b[5] - b.bssid.b[5];
  return a.channel == b.channel && !memcmp(a.bssid.b + 1, b.bssid.b + 1, 4) && d > -16 && d < 16;
}

static bool sameNet(const ApRecord& a, const ApRecord& b) {
  return !strcmp(a.ssid, b.ssid) && !b.fake && !b.told && a.sec.locked() == b.sec.locked() && hobbyChip(a.bssid) == hobbyChip(b.bssid);
}

void apRepeats(const ApRecord* a, int n, uint32_t now, bool* repeat, uint8_t* points) {
  for (int i = 0; i < n; i++) { repeat[i] = false; points[i] = 1; }
  for (int i = 0; i < n; i++) {
    if (repeat[i] || !a[i].near(now) || a[i].fake || a[i].told) continue;
    for (int k = 0; k < n && !repeat[i]; k++) {
      if (k == i || !a[k].near(now) || (repeat[k] && (a[i].ssid[0] || !a[k].ssid[0]))) continue;
      // An open copy of a locked network stays apart, because that is worth seeing. So does a copy sent by a pocket gadget.
      bool same = a[i].ssid[0] ? sameNet(a[i], a[k]) : sameBox(a[i], a[k]);
      if (!same) continue;
      // The stronger one stays, and a visible name always beats a hidden one.
      bool drop = !a[i].ssid[0] && a[k].ssid[0] ? true : a[k].strength.value() > a[i].strength.value() || (a[k].strength.value() == a[i].strength.value() && k < i);
      if (!drop) continue;
      repeat[i] = true;
    }
  }
  for (int i = 0; i < n; i++) {
    if (!repeat[i] || !a[i].ssid[0]) continue;
    for (int k = 0; k < n; k++)
      if (!repeat[k] && a[k].near(now) && sameNet(a[i], a[k]) && points[k] < 255) { points[k]++; break; }
  }
}

int Steady::value() const {
  if (!n_) return 0;
  if (n_ < kKeep) return v_[n_ - 1];
  uint16_t s[kKeep];
  memcpy(s, v_, sizeof(s));
  std::sort(s, s + kKeep);
  return s[kKeep / 2];
}

}  // namespace mc
