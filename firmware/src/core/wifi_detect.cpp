#include "wifi_detect.h"

#include <initializer_list>

#include "camera_match.h"
#include "gadget.h"

namespace mc {

static uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }

static void parseRsn(const uint8_t* p, size_t len, Security& s) {
  s.rsn = true;
  static const uint8_t kOui[3] = {0x00, 0x0F, 0xAC};
  auto isRsnSuite = [&](const uint8_t* q) { return memcmp(q, kOui, 3) == 0; };
  size_t i = 2;  // version
  if (i + 4 > len) return;
  if (isRsnSuite(p + i) && p[i + 3] == 2) s.tkip = true;
  i += 4;
  if (i + 2 > len) return;
  size_t n = le16(p + i); i += 2;
  if (n * 4 > len - i) return;
  for (; n; n--, i += 4) if (isRsnSuite(p + i) && p[i + 3] == 2) s.tkip = true;
  if (i + 2 > len) return;
  n = le16(p + i); i += 2;
  if (n * 4 > len - i) return;
  for (; n; n--, i += 4) {
    if (!isRsnSuite(p + i)) continue;
    uint8_t t = p[i + 3];
    if (t == 8 || t == 9 || t == 24 || t == 25) s.sae = true;
    if (t == 2 || t == 4 || t == 6) s.psk = true;
  }
  if (i + 2 > len) return;
  uint16_t caps = le16(p + i);
  s.pmfRequired = caps & 0x40;
  s.pmfCapable = caps & 0x80;
}

// Pwnagotchis introduce themselves to each other with a few lines of JSON.
static const char* within(const uint8_t* d, size_t n, const char* what) {
  size_t w = strlen(what);
  for (size_t i = 0; i + w <= n; i++) if (!memcmp(d + i, what, w)) return reinterpret_cast<const char*>(d + i + w);
  return nullptr;
}
static void readGrid(const uint8_t* d, size_t n, MgmtFrame& f) {
  if (!within(d, n, "\"pwnd_") && !within(d, n, "\"grid_version\"") && !within(d, n, "\"pal\"")) return;
  f.mark = Mark::Pwnagotchi;
  const char* at = within(d, n, "\"name\":");
  const char* end = reinterpret_cast<const char*>(d + n);
  while (at && at < end && *at == ' ') at++;
  if (!at || at >= end || *at++ != '"') return;
  size_t len = 0;
  while (at + len < end && at[len] != '"' && len < 20) len++;
  cleanText(f.ssid, sizeof(f.ssid), reinterpret_cast<const uint8_t*>(at), len);
}

bool parseMgmt(const uint8_t* p, size_t len, int8_t rssi, uint8_t channel, MgmtFrame& f) {
  if (len < 24) return false;
  if ((p[0] & 0x0F) != 0) return false;  // management, protocol version 0
  f = MgmtFrame();
  f.subtype = p[0] >> 4;
  f.da = Mac(p + 4);
  f.sa = Mac(p + 10);
  f.bssid = Mac(p + 16);
  f.rssi = rssi;
  f.rxChannel = channel;
  f.seq = uint16_t(le16(p + 22) >> 4);
  f.retry = p[1] & 0x08;
  f.sealed = p[1] & 0x40;
  const uint8_t* body = p + 24;
  size_t n = len - 24;
  switch (f.subtype) {
    case SubProbeReq: return f.sa.oui() == kFlockOui;  // only these matter, and there are a lot of them
    case SubDeauth:
    case SubDisassoc:
      // With protected frames the reason is encrypted, so only read it in clear.
      if (!f.sealed && n >= 2) f.reason = le16(body);
      return true;
    case SubAuth:
    case SubAssocReq:
    case SubReassocReq:
      return true;
    case SubBeacon:
    case SubProbeResp:
      break;
    default:
      return false;
  }
  if (n < 12) return false;
  f.sec.privacy = le16(body + 10) & 0x10;
  size_t i = 12;
  while (i + 2 <= n) {
    uint8_t id = body[i], l = body[i + 1];
    const uint8_t* d = body + i + 2;
    if (i + 2 + l > n) break;
    if (id == 0 && l <= 32) cleanText(f.ssid, sizeof(f.ssid), d, l);
    else if (id == 3 && l == 1) f.apChannel = d[0];
    else if (id == 48) parseRsn(d, l, f.sec);
    else if (id == 37 && l == 3) f.moving = d[2];
    else if (id == 40 && l == 6) f.hush = le16(d + 2) >= 500;  // half a second or more, over and over
    else if (id == 222) readGrid(d, l, f);
    else if (id == 221 && l >= 4 && d[0] == 'P' && d[1] == 'R' && d[2] == 'K') f.mark = Mark::Porkchop;
    else if (id == 221 && l >= 4 && d[0] == 0x00 && d[1] == 0x50 && d[2] == 0xF2) {
      if (d[3] == 1) f.sec.wpa = true;
      if (d[3] == 4) f.sec.wps = true;
    }
    i += 2 + size_t(l);
  }
  return true;
}

void WifiDetector::emit(Threat t, const Mac& m, const MgmtFrame& f, const char* detail) {
  Event e;
  e.threat = t;
  e.source = Source::Wifi;
  e.mac = m;
  e.rssi = f.rssi;
  e.channel = f.apChannel ? f.apChannel : f.rxChannel;
  snprintf(e.detail, sizeof(e.detail), "%s", detail);
  if (!m.isZero()) snprintf(e.name, sizeof(e.name), "%.20s", f.ssid);
  sink_.report(e);
}

void WifiDetector::onFrame(const MgmtFrame& f, uint32_t now) {
  switch (f.subtype) {
    case SubDeauth: case SubDisassoc: onDeauth(f, now); break;
    case SubBeacon: case SubProbeResp: onBeacon(f, now); break;
    case SubAuth: case SubAssocReq: case SubReassocReq: onJoin(f, now); break;
    case SubProbeReq:  // a camera that looks for its network
      if (!cameraAt_ || now - cameraAt_ > 600000 || cameraWas_ != f.sa) { cameraAt_ = now | 1; cameraWas_ = f.sa; emit(Threat::Camera, f.sa, f, "Flock Safety camera, looking for its network"); }
      break;
    default: break;
  }
}

void WifiDetector::onDeauth(const MgmtFrame& f, uint32_t now) {
  if (f.sealed) return;  // only the real router can send these, and devices ignore bad ones
  deauthTotal_++;
  Burst* b = nullptr;
  for (Burst& x : bursts_) if (x.used && x.bssid == f.bssid) b = &x;
  if (!b) {
    b = &bursts_[0];
    for (Burst& x : bursts_) {
      if (!x.used) { b = &x; break; }
      if (now - x.since > now - b->since) b = &x;
    }
    *b = Burst();
    b->used = true; b->bssid = f.bssid; b->since = now;
  }
  if (now - b->since > 5000) { b->since = now; b->count = 0; }
  // A router repeats a message up to a dozen times when the device has already left. That is still one message.
  bool again = f.retry && f.seq == b->seq;
  b->seq = f.seq;
  if (!again) b->repeats = 0;
  else if (++b->repeats < 16) return;  // more than any router tries, so somebody is faking it
  // A message to everyone at once is rare in normal use, so it counts double.
  b->count = uint16_t(b->count + (f.da.isBroadcast() ? 2 : 1));
  static const uint16_t kLimit[] = {30, 14, 7};
  bool home = isHome(f.bssid);
  uint32_t limit = kLimit[int(sens_)];
  if (!home && !roaming_) limit *= 3;  // while roaming, each channel is only heard for a moment
  if (b->count < limit) return;
  char d[72], m[18];
  f.bssid.str(m);
  if (home) snprintf(d, sizeof(d), "%u forged disconnects in 5 seconds", unsigned(b->count));
  else snprintf(d, sizeof(d), "%u disconnects aimed at %s", unsigned(b->count), m);
  emit(home ? Threat::Deauth : Threat::DeauthNearby, f.bssid, f, d);
  b->since = now; b->count = 0;
}

ApRecord& WifiDetector::record(const Mac& b, uint32_t now, bool& isNew) {
  ApRecord* victim = &aps_[0];
  for (ApRecord& a : aps_) {
    if (a.used && a.bssid == b) { isNew = false; return a; }
    if (!a.used) { if (victim->used) victim = &a; }
    else if (victim->used && now - a.lastSeen > now - victim->lastSeen) victim = &a;
  }
  isNew = true;
  *victim = ApRecord();
  victim->used = true;
  victim->bssid = b;
  return *victim;
}

const ApRecord* WifiDetector::findAp(const Mac& m) const {
  for (const ApRecord& a : aps_) if (a.used && a.bssid == m) return &a;
  return nullptr;
}

bool WifiDetector::bloomAdd(const Mac& m, uint32_t now) {
  constexpr uint32_t kBits = 128 * 32;
  constexpr uint32_t kWarmMs = 120000;
  if (!bloomStarted_ || bloomBits_ > int(kBits / 2)) {
    // Start (or restart) by learning what is normal here before judging floods.
    memset(bloom_, 0, sizeof(bloom_));
    bloomBits_ = 0;
    bloomWarmUntil_ = now + kWarmMs;
    bloomStarted_ = bloomWarming_ = true;
  }
  if (bloomWarming_ && int32_t(now - bloomWarmUntil_) >= 0) bloomWarming_ = false;
  uint32_t h = fnv1a(m.b, 6);
  bool fresh = false;
  for (uint32_t bit : {h % kBits, (h >> 12 ^ h * 31) % kBits}) {
    uint32_t mask = 1u << (bit & 31);
    if (!(bloom_[bit / 32] & mask)) { bloom_[bit / 32] |= mask; bloomBits_++; fresh = true; }
  }
  return fresh && !bloomWarming_;
}

void WifiDetector::onBeacon(const MgmtFrame& f, uint32_t now) {
  static const uint8_t kPwn[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD};
  bool grid = f.mark == Mark::Pwnagotchi || !memcmp(f.sa.b, kPwn, 6);
  bool isNew;
  ApRecord& a = record(f.bssid, now, isNew);
  if (isNew) a.firstSeen = now;
  a.lastSeen = now;
  a.hidden = false;
  a.rssi = f.rssi;
  a.strength.hear(f.rssi, 4);
  a.channel = f.apChannel ? f.apChannel : f.rxChannel;
  a.sec = f.sec;
  if (grid) {  // it is no access point, so nothing below applies
    a.told = true;
    // Under the address that a fox hunt can follow.
    emit(Threat::Pwnagotchi, f.bssid, f, "Announced itself over WiFi");
    return;
  }
  if (f.ssid[0] && strcmp(a.ssid, f.ssid)) { a.fake = false; a.copyHits = 0; a.told = false; memcpy(a.ssid, f.ssid, sizeof(a.ssid)); }

  if (isNew && (flockWifi(f.bssid, f.ssid) || cameraSsid(f.ssid))) {
    char d[72];
    snprintf(d, sizeof(d), "%s \"%s\"", flockWifi(f.bssid, f.ssid) ? "Flock Safety camera" : "Camera hotspot", f.ssid);
    emit(Threat::Camera, f.bssid, f, d);
  }

  const char* tool = a.told ? nullptr : f.mark == Mark::Porkchop ? "Porkchop" : attackTool(f.bssid, f.ssid, !f.sec.locked());
  if (tool) {
    a.told = true;
    char d[72];
    snprintf(d, sizeof(d), "Looks like a %s, \"%s\"", tool, f.ssid);
    emit(Threat::HackGadget, f.bssid, f, d);
  }

  // "We are moving to another channel" makes devices leave. A router counts down and goes. A forger keeps saying it.
  if (f.hush || (f.moving >= 0 && f.moving >= a.movingWas && a.movingWas >= 0)) {
    if (now - a.shoveSince > 10000) { a.shoveSince = now; a.shoves = 0; }
    static const uint8_t kShoves[] = {50, 25, 15};
    if (++a.shoves >= (roaming_ ? kShoves[int(sens_)] / 2 : kShoves[int(sens_)])) {
      a.shoves = 0;
      emit(isHome(f.bssid) ? Threat::Deauth : Threat::DeauthNearby, f.bssid, f, f.hush ? "Forged messages that silence a network" : "Forged messages about a channel change");
    }
  }
  a.movingWas = f.moving;

  // A burst of brand new addresses is a fake network flood.
  if (bloomAdd(f.bssid, now)) {
    if (now - floodSince_ > 10000) { floodSince_ = now; floodCount_ = 0; }
    static const int kLimit[] = {80, 45, 30};
    if (++floodCount_ >= kLimit[int(sens_)]) {
      char d[72];
      snprintf(d, sizeof(d), "%d new networks in 10 seconds", floodCount_);
      emit(Threat::BeaconFlood, Mac(), f, d);
      floodCount_ = 0; floodSince_ = now;
    }
  }

  // One address using several names is a trap hotspot. Real routers use a
  // different address for each name.
  if (f.ssid[0]) {
    uint32_t h = fnv1a(f.ssid, strlen(f.ssid));
    // A tool that tries one name after another may take a while over each.
    if (now - a.hashSince > 180000) { a.hashes = 0; a.hashSince = now; }
    bool known = false;
    for (int i = 0; i < a.hashes; i++) known |= a.ssidHash[i] == h;
    if (!known && a.hashes < 3) {
      a.ssidHash[a.hashes++] = h;
      if (a.hashes == 3) {
        char d[72];
        snprintf(d, sizeof(d), "Used 3 names in 3 minutes, last \"%s\"", f.ssid);
        emit(Threat::Karma, f.bssid, f, d);
      }
    }
  }

  // Your router's address on another channel, in between messages from the real one on its usual channel.
  // It has to go back and forth. If the router simply moved, its old channel stays quiet.
  if (f.bssid == homeBssid_ && homeChannel_ && f.apChannel) {
    if (f.apChannel != homeChannel_) {
      if (homeSeen_ && now - homeSeenAt_ < 5000) { copyAt_ = now; copyChannel_ = f.apChannel; copyPending_ = true; }
    } else {
      homeSeen_ = true; homeSeenAt_ = now;
      if (copyPending_ && now - copyAt_ < 5000) {
        if (!cloneHits_ || now - cloneSince_ > 600000) { cloneHits_ = 0; cloneSince_ = now; }
        if (++cloneHits_ >= 3) {
          char d[72];
          snprintf(d, sizeof(d), "Router is on channel %u, copy on %u", homeChannel_, copyChannel_);
          MgmtFrame copy = f;
          copy.apChannel = copyChannel_;
          emit(Threat::ClonedAp, f.bssid, copy, d);
          cloneHits_ = 0;
        }
      }
      copyPending_ = false;
    }
  }

  judge(a, f, now);

  if (!homeSsid_[0] || strcmp(f.ssid, homeSsid_) != 0 || isHome(f.bssid)) return;
  bool secured = f.sec.privacy || f.sec.rsn || f.sec.wpa;
  if (learning_ && (roaming_ || secured == homeSecured_)) {
    if (secured) homeSecured_ = true;
    trusted_.add(f.bssid);
    trustedChanged_ = true;
    return;
  }
  if (a.twinHits < 255) a.twinHits++;
  if (a.twinHits % 32 == 3) {
    emit(Threat::EvilTwin, f.bssid, f,
         homeSecured_ && !secured ? "Uses your WiFi name with no password" : "Unknown access point with your WiFi name");
  }
}

// Traps for anyone, not just for your own network. A trap has no password, so that people get in and see its fake sign-in page.
void WifiDetector::judge(ApRecord& a, const MgmtFrame& f, uint32_t now) {
  if (a.fake || a.told || !f.ssid[0] || f.sec.locked() || isHome(f.bssid) || (homeSsid_[0] && !strcmp(f.ssid, homeSsid_))) return;
  // Phones and new routers come with these names, so two alike mean nothing.
  static const char* const kCommon[] = {"AndroidAP", "iPhone", "Galaxy", "DIRECT-", "NETGEAR", "linksys", "dlink", "default", "TP-LINK", "TP-Link", "Guest", "HUAWEI", "ESP", "setup"};
  bool common = false;
  for (const char* c : kCommon) common |= !strncmp(f.ssid, c, strlen(c));
  bool chip = hobbyChip(f.bssid), copy = false, lockedCopy = false;
  const char* maker = brandOf(f.bssid);
  for (const ApRecord& o : aps_) {
    if (common || &o == &a || !o.used || o.fake || now - o.lastSeen > 600000 || strcmp(o.ssid, f.ssid)) continue;
    const char* other = brandOf(o.bssid);
    // Offices have one name on many access points, some with and some without a password. Those come from one maker.
    bool related = !memcmp(o.bssid.b + 1, f.bssid.b + 1, 2) || (maker && other && !strcmp(maker, other));
    if (related) { copy = false; lockedCopy = false; break; }
    if (chip) { copy = true; lockedCopy |= o.sec.locked(); }
    // Without that chip to go by, it has to turn up later than the network it copies.
    else if (o.sec.locked() && a.firstSeen - o.firstSeen > 120000 && a.firstSeen - o.firstSeen < 0x80000000u) copy = lockedCopy = true;
  }
  bool bait = chip && publicName(f.ssid);
  if (!copy && !bait) { a.copyHits = 0; return; }
  if (++a.copyHits < 5) return;
  a.fake = true;
  char d[72];
  if (lockedCopy) snprintf(d, sizeof(d), "Copies \"%.32s\" without its password", f.ssid);
  else if (copy) snprintf(d, sizeof(d), "A pocket gadget copies \"%.32s\"", f.ssid);
  else snprintf(d, sizeof(d), "A pocket gadget calls itself \"%.32s\"", f.ssid);
  emit(Threat::FakeHotspot, f.bssid, f, d);
}

void WifiDetector::onJoin(const MgmtFrame& f, uint32_t now) {
  if (!isHome(f.bssid) || f.sa == f.bssid) return;
  int n = joiners_.add(fnv1a(f.sa.b, 6), now, 10000);
  if (n >= 24) {
    emit(Threat::AuthFlood, f.bssid, f, "24 or more fake devices in 10 seconds");
    joiners_.clear();
  }
}

}  // namespace mc
