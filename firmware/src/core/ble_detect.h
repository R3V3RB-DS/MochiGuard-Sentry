// Reads Bluetooth advertisements and spots trackers, spam and skimmers.
#pragma once
#include "gadget.h"
#include "types.h"

namespace mc {

enum class BleKind : uint8_t {
  Other, FindMyNear, FindMyAway, DultNear, DultAway, GoogleTag, GoogleTagAway,
  SmartTag, SmartTagNear, Tile, PebbleBee, ChipoloNear, NewTag, Chipolo, Flipper, SkimmerModule, PopUp,
  FlockGear, CameraGlasses, MetaGear, GoPro, Insta360, HomeCamera, BodyCamera, Dji,
};
const char* bleKindName(BleKind k);
bool isTracker(BleKind k);
bool ownerNear(BleKind k);  // a tracker that says its owner is close by
bool isCamera(BleKind k);

struct BleInfo {
  BleKind kind = BleKind::Other;
  char name[25] = {0};
  Clues clues;
  uint16_t offer = 0;  // which gadget a pairing message claims to be
  bool inputs = false;    // it offers to be a keyboard, mouse or the like
  bool keyboard = false;  // it says that it is a keyboard
  bool open = false;      // strangers may pair with it
  bool pairing = false;   // it was put in pairing mode just now
  uint32_t mark = 0;   // something that stays the same when the address changes, or 0
  bool popUp = false;  // the kind of message that makes phones show a pairing window
};
BleInfo parseAdv(const uint8_t* adv, size_t len);
// Whether two addresses belong to one Flipper Zero. As a keyboard it uses an address close to its usual one.
bool sameFlipper(const Mac& a, const Mac& b);
bool skimmerName(const char* name);

struct BleRecord;
// The name it gives, or else what it is. Empty when there is nothing to go on.
void bleTitle(const BleRecord& r, char* out, size_t cap);

struct BleRecord {
  Mac mac;
  BleKind kind = BleKind::Other;
  Source source = Source::Ble;
  char name[25] = {0};
  Clues clues;
  bool privateAddress = false;  // made up, so it says nothing about the maker
  int8_t rssi = 0;
  Strength strength;
  uint32_t firstSeen = 0, lastSeen = 0;
  uint32_t since = 0;       // like firstSeen, but also counts the time under its earlier addresses. Only to show
  uint32_t aloneSince = 0;  // for a tracker, when it was first heard away from its owner
  uint32_t offersSince = 0;
  uint16_t offer = 0;       // the gadget its last pairing message claimed to be
  uint8_t offers = 0;       // how often that changed since then
  uint8_t renames = 0;      // how often it took a new name since renamesSince
  uint32_t renamesSince = 0, nameHash[2] = {0};
  uint16_t hits = 0;
  uint8_t pairHits = 0;     // how often it said it is in pairing mode
  bool inputs = false, open = false;
  bool typed = false;       // told as an unknown keyboard
  bool pairTold = false;    // told as in pairing mode, or it already was when MochiGuard started
  uint32_t pairingAt = 0;   // when it was last heard in pairing mode, or 0
  bool reported = false;
  mutable bool noted = false;  // written on the card's list of everything found
  bool announced = false;   // a tracker the person was shown when it was found
  uint32_t mark = 0;        // see BleInfo
  bool held = false;        // telling it waits, see perhapsMoved
  bool followed = false;    // carries on from an earlier address
  uint32_t born = 0;        // when this address was first heard
  bool used = false;
  bool pairing(uint32_t now) const { return pairingAt && now - pairingAt < (source == Source::Classic ? 100000u : 15000u); }
  bool hidden = false;      // cleared by the person, until it is heard again
  uint16_t minutes() const { return uint16_t((lastSeen - (notable() ? firstSeen : since)) / 60000); }
  bool notable() const { return isTracker(kind) || isCamera(kind) || kind == BleKind::Flipper || kind == BleKind::SkimmerModule; }
  // Phones swap this kind of address every quarter of an hour or so. The two top bits say which kind it is.
  bool changing() const { return privateAddress && source == Source::Ble && mac.b[0] >> 6 != 3; }
  // In range now, for the counters and lists. Detection remembers for longer. Something heard only once was just passing by.
  bool near(uint32_t now) const {
    if (!used || hidden) return false;
    // Classic Bluetooth is only looked for every 45 seconds. A swapped address never comes back, so let go of it soon.
    return now - lastSeen < (source == Source::Classic ? 100000u : notable() || typed ? 180000u : changing() ? 25000u : 60000u) && (notable() || typed || source == Source::Classic || hits > 1);
  }
};

class BleDetector {
 public:
  static constexpr int kMax = 96;
  explicit BleDetector(EventSink& sink) : sink_(sink) {}
  // In a car: tags in passing cars are not worth a pop-up, but police gear is. A tracker that comes along is still told.
  void road(bool on) { road_ = on; }
  void setSensitivity(Sensitivity s) { sens_ = s; }
  void setTrackerMinutes(uint8_t m) { trackerMs_ = uint32_t(m) * 60000u; }
  void onAdv(const Mac& mac, const uint8_t* adv, size_t len, int8_t rssi, uint32_t now, bool privateAddress = false);
  void onClassic(const Mac& mac, const char* name, int8_t rssi, uint32_t now, uint32_t deviceClass = 0);
  // A tracker changed its address a moment ago. Says so once for each time.
  bool moved(Mac& from, Mac& to) { if (!moved_) return false; moved_ = false; from = from_; to = to_; return true; }
  // For a hunt whose tracker went quiet: the one it most likely is now, as they change address. False when nobody can tell.
  // kind Other: any tracker will do. quietSince: when the old one was last heard. rssi: how strong it was then, or 0. With
  // several candidates, one that clearly fits that best is taken.
  bool successor(const Mac& old, BleKind kind, uint32_t quietSince, uint32_t now, Mac& out, int rssi = 0) const;
  const BleRecord* records() const { return rec_; }
  const BleRecord* find(const Mac& m) const;
  void hide(const Mac& m) { for (BleRecord& r : rec_) if (r.used && r.mac == m) r.hidden = true; }
  void hideAll() { for (BleRecord& r : rec_) r.hidden = true; }
 private:
  BleRecord& record(const Mac& m, uint32_t now);
  void announce(BleRecord& r, uint32_t now);
  uint32_t heldAt_ = 0;
  void follow(BleRecord& fresh, uint32_t now);
  bool perhapsMoved(const BleRecord& fresh, uint32_t now) const;
  void recognise(BleRecord& fresh, uint32_t now);
  void suspect(BleRecord& r, bool keyboard, uint32_t now);
  Mac from_, to_;
  bool moved_ = false;
  bool road_ = false;
  uint32_t tagsAt_ = 0;
  int tags_ = 0;            // trackers announced in the minute since then
  void emit(Threat t, const BleRecord& r, const char* detail);
  EventSink& sink_;
  Sensitivity sens_ = Sensitivity::Medium;
  uint32_t trackerMs_ = 600000;
  BleRecord rec_[kMax];
  DistinctWindow<40> popups_, names_;
  uint32_t manySince_ = 0;  // when there were first enough pop-ups for a flood, or 0
  uint32_t startedAt_ = 0, pairToldAt_ = 0;
  bool started_ = false;
  uint32_t listeningSince_ = 0, lastAdv_ = 0;
  bool listening_ = false;
};

}  // namespace mc
