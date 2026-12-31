#include "ble_detect.h"

#include "camera_match.h"

#include <algorithm>
#include <stdlib.h>

namespace mc {

const char* bleKindName(BleKind k) {
  switch (k) {
    case BleKind::FindMyNear: return "Apple Find My (owner near)";
    case BleKind::FindMyAway: return "AirTag or Find My tag";
    case BleKind::DultNear: return "Tracker (owner near)";
    case BleKind::DultAway: return "Tracker away from owner";
    case BleKind::GoogleTag: return "Google Find Hub tag";
    case BleKind::GoogleTagAway: return "Google tag away from owner";
    case BleKind::SmartTag: return "Samsung SmartTag";
    case BleKind::SmartTagNear: return "SmartTag (owner near)";
    case BleKind::PebbleBee: return "Pebblebee tag";
    case BleKind::ChipoloNear: return "Chipolo (owner near)";
    case BleKind::GoPro: return "GoPro camera";
    case BleKind::Insta360: return "Insta360 camera";
    case BleKind::HomeCamera: return "Security camera maker";
    case BleKind::BodyCamera: return "Axon police gear";
    case BleKind::Dji: return "DJI drone, camera or mic";
    case BleKind::NewTag: return "AirTag, not set up yet";
    case BleKind::Tile: return "Tile";
    case BleKind::Chipolo: return "Chipolo";
    case BleKind::Flipper: return "Flipper Zero";
    case BleKind::SkimmerModule: return "Serial Bluetooth module";
    case BleKind::PopUp: return "Pairing pop-up";
    case BleKind::FlockGear: return "Flock Safety camera gear";
    case BleKind::CameraGlasses: return "Camera glasses";
    case BleKind::MetaGear: return "Meta camera glasses or headset";
    default: return "";
  }
}

bool isTracker(BleKind k) {
  return k >= BleKind::FindMyNear && k <= BleKind::Chipolo;
}

bool ownerNear(BleKind k) {
  return k == BleKind::FindMyNear || k == BleKind::DultNear || k == BleKind::SmartTagNear || k == BleKind::ChipoloNear || k == BleKind::NewTag;
}

// These makers also sell things that are not cameras, so they are listed but raise no alert.
static bool maybeCamera(BleKind k) { return k == BleKind::BodyCamera || k == BleKind::Dji; }

bool isCamera(BleKind k) {
  return maybeCamera(k) || k == BleKind::GoPro || k == BleKind::Insta360 || k == BleKind::HomeCamera || k == BleKind::FlockGear || k == BleKind::CameraGlasses || k == BleKind::MetaGear;
}

// Trackers known to be away from their owner, or whose makers do not say.
static bool worthWatching(BleKind k) {
  return k == BleKind::FindMyAway || k == BleKind::DultAway || k == BleKind::GoogleTagAway ||
         k == BleKind::SmartTag || k == BleKind::Tile || k == BleKind::PebbleBee || k == BleKind::Chipolo;
}

bool skimmerName(const char* n) {
  static const char* const kExact[] = {"HC-03", "HC-05", "HC-06", "HC-08", "linvor", "BT04-A"};
  static const char* const kPrefix[] = {"RNBT-", "RN42-", "FREE2MOVE", "JDY-"};
  for (const char* e : kExact) if (!strcmp(n, e)) return true;
  for (const char* p : kPrefix) if (!strncmp(n, p, strlen(p))) return true;
  return false;
}

// Company numbers from the Bluetooth SIG list, only for makers whose number means something here.
static BleKind makerKind(uint16_t id) {
  switch (id) {
    case 0x02F2: return BleKind::GoPro;
    case 0x10D7: return BleKind::Insta360;
    case 0x0C19: case 0x0E25: case 0x05A1: case 0x0D5B: return BleKind::HomeCamera;  // Arlo, Hikvision, Yi, Axis
    case 0x08C3: return BleKind::Chipolo;
    case 0x034D: return BleKind::BodyCamera;
    case 0x08AA: return BleKind::Dji;
    case 0x067C: return BleKind::Tile;
    case 0x09C8: return BleKind::FlockGear;  // Xuntong, in their batteries. Only believed with a fitting name, see parseAdv
    default: return BleKind::Other;
  }
}

BleInfo parseAdv(const uint8_t* a, size_t len) {
  BleInfo r;
  uint16_t offer = 0, looks = 0;
  size_t i = 0;
  while (i + 1 < len) {
    uint8_t l = a[i];
    if (!l || i + 1 + l > len) break;
    uint8_t type = a[i + 1];
    const uint8_t* d = a + i + 2;
    size_t n = size_t(l) - 1;
    i += 1 + size_t(l);
    uint16_t id = n >= 2 ? uint16_t(d[0] | d[1] << 8) : 0;
    readClues(type, d, n, r.clues);
    if (type == 0x01 && n) { r.open = d[0] & 3; r.pairing |= d[0] & 1; }  // the lowest bit is only on for a short while, after someone asked for it
    if (type == 0x19 && n >= 2) looks = id;
    if (type == 0x02 || type == 0x03) for (size_t k = 0; k + 1 < n; k += 2) r.inputs |= d[k] == 0x12 && d[k + 1] == 0x18;
    // Messages that make a phone or PC offer to connect. A gadget sends these ones only while it is in pairing mode.
    r.pairing |= (type == 0x16 && id == 0xFE2C && n == 5) || (type == 0xFF && ((id == 0x0006 && n >= 3 && d[2] == 0x03) || (id == 0x004C && n >= 5 && d[2] == 0x07 && d[3] == 0x19 && d[4] == 0x07)));
    // Apple's first seven bytes name the gadget. What follows changes with its battery and lid.
    if (type == 0xFF || (type == 0x16 && id == 0xFE2C)) offer = uint16_t(fnv1a(d, n < (id == 0x004C ? 7u : 14u) ? n : id == 0x004C ? 7u : 14u) | 1);
    if ((type == 0x08 || type == 0x09) && n) {
      cleanText(r.name, sizeof(r.name), d, n);
    } else if (type == 0xFF && (id == 0x0D53 || id == 0x03C2 || id == 0x060C)) {  // Ray-Ban and Oakley Meta, Snap Spectacles, Vuzix
      r.kind = BleKind::CameraGlasses;
    } else if (type == 0xFF && (id == 0x058E || id == 0x01AB)) {
      r.kind = BleKind::MetaGear;
    } else if (type == 0xFF && makerKind(id) != BleKind::Other) {
      r.kind = makerKind(id);
    } else if (type == 0xFF && n >= 4) {
      if (id == 0x004C) {
        if (d[2] == 0x12 && d[3] == 0x19 && n >= 5) {
          // Bits 4-5 give the type of thing. Zero is a phone, tablet or laptop.
          if ((d[4] >> 4 & 3) != 0) r.kind = BleKind::FindMyAway;
        } else if (d[2] == 0x12 && d[3] == 0x02 && n >= 5) {
          // 3 is a pair of AirPods in use. Other headphones say 2, but add a pairing message that tags never send.
          int what = d[4] >> 4 & 3;
          if (what == 1 || (what == 2 && !(n >= 7 && d[6] == 0x07))) r.kind = BleKind::FindMyNear;
        } else if (d[2] == 0x07 && d[3] == 0x19) {
          r.kind = n >= 7 && d[5] == 0x00 && d[6] == 0x55 ? BleKind::NewTag : BleKind::PopUp;
          r.popUp = true;
        } else if (d[2] == 0x0F && d[3] == 0x05) {
          r.kind = BleKind::PopUp;
        }
      } else if (id == 0x0006 && d[2] == 0x03) {
        r.kind = BleKind::PopUp;
      } else if (id == 0x0075 && ((d[2] == 0x42 && d[3] != 0x04) || (d[2] == 0x01 && d[3] == 0x00))) {
        r.kind = BleKind::PopUp;
      }
    } else if (type == 0x16 && id == 0xFD5F) {
      r.kind = BleKind::MetaGear;
    } else if (type == 0x16 && n >= 3) {
      if (id == 0xFCB2 && n >= 4) r.kind = (d[3] & 1) ? BleKind::DultNear : BleKind::DultAway;
      else if (id == 0xFEAA && (d[2] == 0x40 || d[2] == 0x41)) r.kind = d[2] == 0x41 ? BleKind::GoogleTagAway : BleKind::GoogleTag;
      else if (id == 0xFD5A && (d[2] & 0xF8) == 0x10) {
        // The low bits say how long it has been apart from its owner. 1 to 3 mean it is.
        int state = d[2] & 7;
        r.kind = state >= 1 && state <= 3 ? BleKind::SmartTag : BleKind::SmartTagNear;
        if (n >= 14) r.mark = fnv1a(d + 6, 8) | 1;  // its own number, the same for a day once it is lost for long
      }
      else if (id == 0xFA25) r.kind = BleKind::PebbleBee;
      else if (id == 0xFEA6) r.kind = BleKind::GoPro;
      else if (id == 0xFEED || id == 0xFEEC || id == 0xFD84) r.kind = BleKind::Tile;
      else if (id == 0xFE33) r.kind = n >= 4 && !(d[3] & 1) ? BleKind::ChipoloNear : BleKind::Chipolo;
      else if (id == 0xFE2C && n == 5) r.kind = BleKind::PopUp;
    } else if (type == 0x02 || type == 0x03) {
      for (size_t k = 0; k + 1 < n; k += 2) {
        uint16_t u = uint16_t(d[k] | d[k + 1] << 8);
        if (u >= 0x3080 && u <= 0x3083) r.kind = BleKind::Flipper;
        else if (r.kind == BleKind::Other && u == 0xFD5F) r.kind = BleKind::MetaGear;
        else if (r.kind == BleKind::Other && u == 0xFEA6) r.kind = BleKind::GoPro;
        else if (r.kind == BleKind::Other && u == 0xFA25) r.kind = BleKind::PebbleBee;
        else if (r.kind == BleKind::Other && (u == 0xFEED || u == 0xFEEC || u == 0xFD84)) r.kind = BleKind::Tile;
        else if (r.kind == BleKind::Other && (u == 0xFE33 || u == 0xFE65)) r.kind = BleKind::Chipolo;
        else if (r.kind == BleKind::Other && u == 0xFE45) r.kind = BleKind::CameraGlasses;
        else if (r.kind == BleKind::Other && u >= 0xFC2D && u <= 0xFC30) r.kind = BleKind::Insta360;
        else if (r.kind == BleKind::Other && u == 0xFEA5) r.kind = BleKind::GoPro;
        else if (r.kind == BleKind::Other && (u == 0xFD3A || u == 0xFD3B || u == 0xFC2C)) r.kind = BleKind::HomeCamera;  // Verkada
        else if (r.kind == BleKind::Other && (u == 0xFC81 || u == 0xFE6B || u == 0xFE6C)) r.kind = BleKind::BodyCamera;
      }
    }
  }
  if (r.kind == BleKind::FlockGear && !flockBluetoothName(r.name) && strspn(r.name, "0123456789") < 8) r.kind = BleKind::Other;
  if (r.kind == BleKind::Other) {
    if (!strncmp(r.name, "Flipper ", 8)) r.kind = BleKind::Flipper;
    else if (skimmerName(r.name)) r.kind = BleKind::SkimmerModule;
    else if (flockBluetoothName(r.name)) r.kind = BleKind::FlockGear;
  }
  r.keyboard = looks == 0x03C1;
  r.inputs = r.keyboard || (r.inputs && (!looks || looks == 0x03C0));
  if (r.kind == BleKind::PopUp) r.popUp = true;
  if (r.popUp) r.offer = offer;
  return r;
}

void bleTitle(const BleRecord& r, char* out, size_t cap) {
  if (r.name[0]) { snprintf(out, cap, "%s", r.name); return; }
  char what[40];
  describe(r.clues, r.mac, r.privateAddress, what, sizeof(what));
  bool findMy = r.kind == BleKind::FindMyNear || r.kind == BleKind::FindMyAway;
  const char* kind = bleKindName(r.kind);
  snprintf(out, cap, "%s", findMy && what[0] ? what : r.kind != BleKind::PopUp && kind[0] ? kind : what[0] ? what : kind);
}

const BleRecord* BleDetector::find(const Mac& m) const {
  for (const BleRecord& r : rec_) if (r.used && r.mac == m) return &r;
  return nullptr;
}

BleRecord& BleDetector::record(const Mac& m, uint32_t now) {
  BleRecord* victim = nullptr;
  for (BleRecord& r : rec_) {
    if (r.used && r.mac == m) { return r; }
    if (!r.used) { if (!victim || victim->used) victim = &r; continue; }
    if (victim && !victim->used) continue;
    // Keep trackers over ordinary devices, so a busy street cannot push them out.
    bool keepR = isTracker(r.kind) && now - r.lastSeen < 300000;
    bool keepV = victim && isTracker(victim->kind) && now - victim->lastSeen < 300000;
    if (!victim || (keepV && !keepR) || (keepV == keepR && now - r.lastSeen > now - victim->lastSeen)) victim = &r;
  }
  *victim = BleRecord();
  victim->used = true;
  victim->mac = m;
  victim->firstSeen = victim->since = victim->born = now;
  victim->lastSeen = now;
  return *victim;
}

void BleDetector::emit(Threat t, const BleRecord& r, const char* detail) {
  Event e;
  e.threat = t;
  e.source = r.source;
  e.mac = r.mac;
  e.rssi = r.rssi;
  snprintf(e.detail, sizeof(e.detail), "%s", detail);
  snprintf(e.name, sizeof(e.name), "%.20s", r.name);
  sink_.report(e);
}

// The same tag says different things with and without its owner around.
static int family(BleKind k) {
  switch (k) {
    case BleKind::FindMyNear: case BleKind::FindMyAway: case BleKind::NewTag: return 1;
    case BleKind::DultNear: case BleKind::DultAway: return 2;
    case BleKind::GoogleTag: case BleKind::GoogleTagAway: return 3;
    case BleKind::SmartTag: case BleKind::SmartTagNear: return 4;
    case BleKind::ChipoloNear: case BleKind::Chipolo: return 5;
    default: return 10 + int(k);
  }
}

// Tags change address so that strangers can't follow their owner. A new one that turns up just as another of the same kind
// and strength went quiet is that tag again, so its time near you keeps counting. With two candidates, nobody can tell.
// The idea comes from SquachWatch. A Samsung tag that has been lost for a day keeps a mark, which leaves no doubt.
void BleDetector::follow(BleRecord& fresh, uint32_t now) {
  BleRecord* old = nullptr;
  int close = 0;
  for (BleRecord& r : rec_) {
    if (&r == &fresh || !r.used || !isTracker(r.kind) || family(r.kind) != family(fresh.kind)) continue;
    if (fresh.mark && r.mark == fresh.mark) { old = &r; close = 1; break; }
    if (r.clues.what != fresh.clues.what) continue;
    uint32_t quiet = now - r.lastSeen;
    int apart = r.rssi - fresh.rssi;
    // Most tags speak every 2 seconds, so the new address can turn up before the old one is missed. Then this is looked at again.
    if (quiet < (fresh.hits == 1 ? 2500u : 6000u) || fresh.born - r.lastSeen > 15000 || apart > 6 || apart < -6) continue;
    old = &r;
    close++;
  }
  if (close != 1) return;
  // Another new one could be its heir just as well.
  if (!fresh.mark || old->mark != fresh.mark)
    for (const BleRecord& r : rec_) if (&r != &fresh && &r != old && r.used && !r.followed && isTracker(r.kind) && family(r.kind) == family(fresh.kind) && int32_t(r.born - old->lastSeen) > 0 && abs(r.rssi - fresh.rssi) <= 6) return;
  fresh.followed = true;
  fresh.firstSeen = old->firstSeen;
  if (worthWatching(old->kind) && worthWatching(fresh.kind)) { fresh.aloneSince = old->aloneSince; fresh.reported = old->reported; }
  fresh.hits = uint16_t(std::min(0xFFFF, old->hits + fresh.hits));
  fresh.announced |= old->announced;
  from_ = old->mac; to_ = fresh.mac;
  moved_ = true;
  *old = BleRecord();
}

// Whether a new tag could be one that spoke a moment ago. Then the person has seen it already, so wait a few seconds with telling.
bool BleDetector::perhapsMoved(const BleRecord& fresh, uint32_t now) const {
  if (now - fresh.born > 8000) return false;
  for (const BleRecord& r : rec_) {
    if (&r == &fresh || !r.used || !r.announced || !isTracker(r.kind) || family(r.kind) != family(fresh.kind)) continue;
    int apart = r.rssi - fresh.rssi;
    if (fresh.born - r.lastSeen < 5500 && apart < 10 && apart > -10) return true;  // it has not been heard since
  }
  return false;
}

bool BleDetector::successor(const Mac& old, BleKind kind, uint32_t quietSince, uint32_t now, Mac& out, int rssi) const {
  // A phone or the like: only when exactly one that looks and sounds the same took over within seconds.
  if (const BleRecord* was = find(old); was && !was->notable() && kind == BleKind::Other) {
    if (!was->changing()) return false;
    const BleRecord* it = nullptr;
    for (const BleRecord& r : rec_) {
      if (!r.used || r.mac == old || r.notable() || !r.changing() || r.hits < 3 || now - r.lastSeen > 10000 || r.born - was->lastSeen > 15000 || strcmp(r.name, was->name) ||
          r.clues.what != was->clues.what || r.clues.maker != was->clues.maker || abs(r.strength.value() - was->strength.value()) > 8) continue;
      if (it) return false;
      it = &r;
    }
    if (it) out = it->mac;
    return it;
  }
  const BleRecord *any = nullptr, *fresh = nullptr;
  int all = 0, born = 0, near = 999, next = 999;  // how far off in strength the best two are
  for (const BleRecord& r : rec_) {
    if (!r.used || r.mac == old || !isTracker(r.kind) || now - r.lastSeen > 10000 || (kind != BleKind::Other && family(r.kind) != family(kind))) continue;
    all++; any = &r;
    if (int32_t(r.born - quietSince) >= 0) {
      born++;
      int off = rssi ? abs(r.rssi - rssi) : 0;
      if (off < near) { next = near; near = off; fresh = &r; } else if (off < next) next = off;
    }  // it was not there yet while the old one was
  }
  const BleRecord* it = born == 1 || (rssi && near <= 8 && next >= near + 12) ? fresh : !born && all == 1 && kind == BleKind::Other ? any : nullptr;
  if (!it) return false;
  out = it->mac;
  return true;
}

// The same for ordinary devices, only to show how long one has been here. A name is enough, however long it was quiet.
void BleDetector::recognise(BleRecord& fresh, uint32_t now) {
  const BleRecord* old = nullptr;
  int found = 0;
  for (const BleRecord& r : rec_) {
    if (&r == &fresh || !r.used || r.notable() || !r.changing() || strcmp(r.name, fresh.name)) continue;
    uint32_t quiet = now - r.lastSeen;
    if (fresh.name[0]) { if (quiet < 600000 && (!old || now - r.since > now - old->since)) old = &r; found = 1; continue; }
    if (r.clues.what != fresh.clues.what || r.clues.maker != fresh.clues.maker || quiet < 2500 || quiet > 15000 || abs(r.strength.value() - fresh.strength.value()) > 6) continue;
    old = &r;
    found++;
  }
  if (old && found == 1) fresh.since = old->since;
}

// The first bytes of a Flipper Zero's address. They stay the same when it poses as a keyboard.
static bool flipperMade(const Mac& m) { return m.oui() == 0x80E126 || m.oui() == 0x0CFA22; }

bool sameFlipper(const Mac& a, const Mac& b) {
  int d = int8_t(uint8_t(a.b[3] - b.b[3]));
  return flipperMade(a) && a.oui() == b.oui() && a.b[4] == b.b[4] && d >= -1 && d <= 1;
}

// Two things that are normal most of the time, but are also how an attack over Bluetooth begins.
void BleDetector::suspect(BleRecord& r, bool keyboard, uint32_t now) {
  char d[72], what[40];
  bool flipper = r.kind == BleKind::Flipper || (flipperMade(r.mac) && !r.privateAddress);
  // A keyboard that already belongs to someone calls only for its own computer. One that lets strangers in is the risk.
  if (!r.typed && r.open && (keyboard || (r.inputs && (flipper || (r.hits >= 3 && r.clues.what <= Gadget::Accessory)))) && (flipper || !r.strength.far())) {
    r.typed = true;
    // A Raspberry Pi is what several attack tools run on. They don't say which tool it is.
    const char* brand = r.privateAddress ? nullptr : brandOf(r.mac);
    const char* who = flipper ? "Flipper posing as keyboard" : !brand ? nullptr : !strcmp(brand, "Raspberry Pi") ? "Raspberry Pi posing as keyboard" : !strncmp(brand, "ESP32", 5) ? "Hobby chip posing as keyboard" : nullptr;
    if (r.name[0]) snprintf(d, sizeof(d), "%s \"%s\"", who ? who : "Calls itself", r.name);
    else snprintf(d, sizeof(d), "%s", who ? who : "It gives no name");
    emit(Threat::FakeKeyboard, r, d);
  }
  if (r.typed || r.pairTold || r.notable() || !r.pairing(now) || r.strength.far()) return;
  if (r.source == Source::Classic) {
    // Televisions and printers are open all day. So is whatever was already open when MochiGuard started.
    if (r.clues.what == Gadget::Tv || r.clues.what == Gadget::Printer || now - startedAt_ < 150000) { r.pairTold = true; return; }
    if (!r.name[0] && r.hits < 2) return;  // its name may follow in a moment
  } else if (r.pairHits < 4 || now - r.firstSeen < 4000 || r.offers > 1 || popups_.count(now, 10000) > 8) return;  // a flood is told in its own way
  if (pairToldAt_ && now - pairToldAt_ < 20000) return;
  pairToldAt_ = now ? now : 1;
  r.pairTold = true;
  bleTitle(r, what, sizeof(what));
  snprintf(d, sizeof(d), "%s is open for pairing", what[0] ? what : "Unnamed device");
  emit(Threat::PairingMode, r, d);
}

void BleDetector::announce(BleRecord& r, uint32_t now) {
  char d[72];
  r.held = false;
  if (!tagsAt_ || int32_t(now - tagsAt_) > 60000) { tagsAt_ = now | 1; tags_ = 0; }
  if (tags_ < 5) {
    tags_++;
    r.announced = true;
    char what[40];
    bleTitle(r, what, sizeof(what));
    snprintf(d, sizeof(d), "%s, %s", what, r.rssi > -55 ? "very close" : r.rssi > -75 ? "close" : "further away");
    emit(Threat::TrackerFound, r, d);
  }
}

void BleDetector::onAdv(const Mac& mac, const uint8_t* adv, size_t len, int8_t rssi, uint32_t now, bool privateAddress) {
  BleInfo info = parseAdv(adv, len);
  BleRecord& r = record(mac, now);
  if (now - r.lastSeen > 300000) { if (now - r.lastSeen > 1800000) r.announced = r.noted = false; r.firstSeen = r.aloneSince = r.since = now; r.hits = 0; r.reported = false; }
  char d[72];
  if (!listening_ || now - lastAdv_ > 60000) listeningSince_ = now;
  listening_ = true;
  lastAdv_ = now;
  if (info.popUp) {
    static const int kLimit[] = {40, 25, 15}, kOffers[] = {12, 8, 6};
    auto flood = [&](const char* what, int n) {
      BleRecord fake;
      fake.rssi = rssi;
      snprintf(d, sizeof(d), what, n);
      emit(Threat::BleSpam, fake, d);
      popups_.clear();
      manySince_ = 0;
    };
    // Most flooders change address all the time, so count addresses. One that stays belongs to a real gadget: a busy room is not a flood.
    uint32_t id = fnv1a(mac.b, 6);
    bool stays = now - r.firstSeen > 3000;
    if (stays) popups_.remove(id);
    int n = stays ? popups_.count(now, 10000) : popups_.add(id, now, 10000);
    // Just after starting every gadget is new, so then wait a moment before believing it.
    bool fresh = now - listeningSince_ < 30000;
    if (n < kLimit[int(sens_)]) manySince_ = 0;
    else if (!manySince_) manySince_ = now | 1;
    if (manySince_ && (!fresh || (now - manySince_ > 3500 && now - manySince_ < 0x80000000u))) flood("%d fake devices in 10 seconds", n);
    // Others keep their address and claim to be one gadget after another. No real one does.
    if (now - r.offersSince > 10000) { r.offersSince = now; r.offers = 0; }
    if (r.offer && info.offer != r.offer && r.offers < 255) r.offers++;
    r.offer = info.offer;
    if (r.offers >= kOffers[int(sens_)]) { flood("One device posing as %d others", r.offers); r.offers = 0; r.offersSince = now; }
  }
  if (!started_) { started_ = true; startedAt_ = now; }
  if (now - r.lastSeen > 60000) { r.strength = Strength(); r.typed = r.pairTold = false; r.pairHits = 0; }
  if (info.pairing) { r.pairingAt = now ? now : 1; if (r.pairHits < 255) r.pairHits++; }
  r.open |= info.open;
  r.inputs |= info.inputs;
  r.source = Source::Ble;
  r.lastSeen = now;
  r.hidden = false;
  r.rssi = rssi;
  r.strength.hear(rssi);
  if (r.hits < 0xFFFF) r.hits++;
  if (info.name[0]) {
    // Some tools fill the Bluetooth list of every phone with made-up names. One way is a new name each time from one address.
    // Real gadgets have a short and a long name at most.
    uint32_t h = fnv1a(info.name, strlen(info.name));
    if (now - r.renamesSince > 10000) { r.renamesSince = now; r.renames = 0; }
    if (h != r.nameHash[0] && h != r.nameHash[1]) { if (r.nameHash[0]) r.renames++; r.nameHash[1] = r.nameHash[0]; r.nameHash[0] = h; }
    int n = 0;
    // The other way is a new address with each name.
    static const int kNames[] = {36, 28, 20};
    uint32_t id = fnv1a(mac.b, 6);
    if (now - r.firstSeen > 3000) names_.remove(id); else if (privateAddress && now - listeningSince_ > 60000) n = names_.add(id, now, 10000);
    if (r.renames >= 8 || n >= kNames[int(sens_)]) {
      BleRecord fake;
      fake.rssi = rssi;
      snprintf(d, sizeof(d), r.renames >= 8 ? "One device with %d names in 10 seconds" : "%d made-up names in 10 seconds", r.renames >= 8 ? r.renames : n);
      emit(Threat::BleSpam, fake, d);
      r.renames = 0;
      names_.clear();
    }
    memcpy(r.name, info.name, sizeof(r.name));
  }
  r.privateAddress = privateAddress;
  if (info.clues.what > r.clues.what) r.clues.what = info.clues.what;
  if (info.clues.maker != kNoMaker) r.clues.maker = info.clues.maker;
  // Pop-up floods also pretend to be new tags, so believe it only once it has stayed for a while.
  if (info.kind == BleKind::NewTag && (r.hits < 6 || now - r.firstSeen < 15000)) info.kind = BleKind::PopUp;
  if (info.kind != BleKind::Other) {
    bool first = !isTracker(r.kind);
    if (worthWatching(info.kind) && !worthWatching(r.kind)) { r.aloneSince = now; r.reported = false; }
    r.kind = info.kind;
    if (info.mark) r.mark = info.mark;
    if (isTracker(r.kind) && !r.followed && ((first && r.hits == 1) || (now - r.born < 20000 && now - r.born > 1000))) follow(r, now);
  }
  // A tracker is told at its first message, so that it can be hunted before it changes address. With its owner around it only
  // counts close by, because a street is full of those. Five a minute is plenty: made-up tags come in floods.
  if (!road_ && isTracker(r.kind) && !r.announced && (!ownerNear(r.kind) || !r.strength.far())) {
    if (perhapsMoved(r, now)) r.held = true; else announce(r, now);
  }
  // One that spoke only once still gets told.
  if (now - heldAt_ > 1000) { heldAt_ = now; for (BleRecord& h : rec_) if (h.used && h.held && !h.announced && !road_ && now - h.born > 8000) announce(h, now); }
  if (r.hits == 3 && r.changing() && !r.notable()) recognise(r, now);
  suspect(r, info.keyboard, now);

  if (r.reported) return;
  if (worthWatching(r.kind)) {
    if (now - r.aloneSince >= trackerMs_ && r.hits >= 5) {
      char what[40];
      bleTitle(r, what, sizeof(what));
      snprintf(d, sizeof(d), "%s, near for %u minutes", what, unsigned((now - r.aloneSince) / 60000));
      r.reported = true;
      emit(Threat::Tracker, r, d);
    }
  } else if (r.kind == BleKind::SkimmerModule) {
    snprintf(d, sizeof(d), "Bluetooth module \"%s\"", r.name);
    r.reported = true;
    emit(Threat::Skimmer, r, d);
  } else if (r.kind == BleKind::Flipper) {
    snprintf(d, sizeof(d), "%s", r.name[0] ? r.name : "No name given");
    r.reported = true;
    emit(Threat::Flipper, r, d);
  } else if (isCamera(r.kind) && (!maybeCamera(r.kind) || (road_ && r.kind == BleKind::BodyCamera))) {
    snprintf(d, sizeof(d), "%s%s%s", bleKindName(r.kind), r.name[0] ? ", " : "", r.name);
    r.reported = true;
    emit(Threat::Camera, r, d);
  }
}

void BleDetector::onClassic(const Mac& mac, const char* name, int8_t rssi, uint32_t now, uint32_t deviceClass) {
  BleRecord& r = record(mac, now);
  if (now - r.lastSeen > 300000) { r.firstSeen = r.since = now; r.hits = 0; r.reported = false; }
  if (!started_) { started_ = true; startedAt_ = now; }
  if (now - r.lastSeen > 150000) { r.typed = r.pairTold = false; r.strength = Strength(); }
  if (deviceClass) { r.pairingAt = now ? now : 1; r.open = true; }  // it only answers strangers while it is open for pairing
  r.source = Source::Classic;
  r.lastSeen = now;
  r.hidden = false;
  if (rssi) { r.rssi = rssi; r.strength.hear(rssi, 2); }
  if (r.hits < 0xFFFF) r.hits++;
  if (Gadget g = gadgetFromClass(deviceClass); deviceClass && g > r.clues.what) r.clues.what = g;
  if (name && *name) cleanText(r.name, sizeof(r.name), reinterpret_cast<const uint8_t*>(name), strlen(name));
  if (skimmerName(r.name)) {
    r.kind = BleKind::SkimmerModule;
    if (!r.reported) {
      char d[72];
      snprintf(d, sizeof(d), "Bluetooth module \"%s\"", r.name);
      r.reported = true;
      emit(Threat::Skimmer, r, d);
    }
  }
  suspect(r, r.clues.what == Gadget::Keyboard, now);
}

}  // namespace mc
