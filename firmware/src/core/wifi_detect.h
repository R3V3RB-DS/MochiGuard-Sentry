// Reads 802.11 management frames and spots WiFi attacks.
#pragma once
#include "lists.h"
#include "types.h"

namespace mc {

enum Subtype : uint8_t {
  SubAssocReq = 0, SubReassocReq = 2, SubProbeReq = 4, SubProbeResp = 5,
  SubBeacon = 8, SubDisassoc = 10, SubAuth = 11, SubDeauth = 12,
};

struct Security {
  bool privacy = false;   // any encryption at all
  bool wpa = false;       // original WPA
  bool rsn = false;       // WPA2 or newer
  bool sae = false;       // WPA3
  bool psk = false;       // WPA2 password still accepted
  bool tkip = false;      // old, weak cipher in use
  bool pmfCapable = false;
  bool pmfRequired = false;
  bool wps = false;
  bool locked() const { return privacy || rsn || wpa; }  // needs a password
};

// Tools that say who they are inside their messages, whatever their name or address.
enum class Mark : uint8_t { None, Pwnagotchi, Porkchop };

struct MgmtFrame {
  Mark mark = Mark::None;
  uint8_t subtype = 0;
  Mac da, sa, bssid;
  uint16_t reason = 0;
  uint16_t seq = 0;        // message number
  bool retry = false;      // sent again because nobody confirmed it
  bool sealed = false;     // encrypted, so it can't be forged
  int8_t rssi = 0;
  uint8_t rxChannel = 0;   // channel MochiGuard was listening on
  int16_t moving = -1;     // it says it moves to another channel after this many messages
  bool hush = false;       // it asks everyone to be silent for a very long time
  uint8_t apChannel = 0;   // channel the access point says it is on, 0 if absent
  char ssid[33] = {0};     // empty when hidden
  Security sec;
};

// len excludes the 4-byte checksum. Returns false for anything not useful.
bool parseMgmt(const uint8_t* p, size_t len, int8_t rssi, uint8_t channel, MgmtFrame& out);

struct ApRecord {
  Mac bssid;
  char ssid[33] = {0};
  int8_t rssi = 0;
  Strength strength;
  uint8_t channel = 0;
  Security sec;
  uint32_t lastSeen = 0;
  uint32_t ssidHash[3] = {0};  // distinct names used by this address
  uint32_t hashSince = 0;
  uint8_t hashes = 0;
  uint8_t twinHits = 0;
  uint8_t copyHits = 0;        // how often it was heard while it looked like a copy of another network
  bool told = false;           // as a hacking tool
  bool fake = false;           // probably a trap: an open copy of someone's network, or a hobby chip posing as public WiFi
  uint32_t firstSeen = 0;
  uint32_t shoveSince = 0;     // for messages that push devices off a network without saying goodbye
  uint8_t shoves = 0;
  int16_t movingWas = -1;
  mutable bool noted = false;  // see BleRecord
  bool used = false;
  bool hidden = false;         // cleared by the person, until it is heard again
  bool near(uint32_t now) const { return used && !hidden && now - lastSeen < 120000; }  // for the counters and lists
};

class WifiDetector {
 public:
  static constexpr int kMaxAps = 48;
  explicit WifiDetector(EventSink& sink) : sink_(sink) {}

  void setHome(const char* ssid, bool secured) {
    snprintf(homeSsid_, sizeof(homeSsid_), "%s", ssid ? ssid : "");
    homeSecured_ = secured;
  }
  void setConnection(const Mac& bssid, uint8_t channel) {
    // What was heard on the old channel says nothing about a copy of the new one.
    if (bssid != homeBssid_ || channel != homeChannel_) { homeSeen_ = copyPending_ = false; cloneHits_ = 0; }
    homeBssid_ = bssid; homeChannel_ = channel;
  }
  void setSensitivity(Sensitivity s) { sens_ = s; }
  // While learning, access points sharing the home name and security are trusted.
  void setLearning(bool on) { learning_ = on; }
  // Not on any network: every attack in earshot matters, and the home network's security is unknown.
  void setRoaming(bool on) { roaming_ = on; }
  void onFrame(const MgmtFrame& f, uint32_t now);

  MacSet<12>& trusted() { return trusted_; }
  bool trustedChanged() { bool c = trustedChanged_; trustedChanged_ = false; return c; }
  const ApRecord* aps() const { return aps_; }
  const ApRecord* findAp(const Mac& m) const;
  void hideAll() { for (ApRecord& a : aps_) a.hidden = true; }
  const char* homeSsid() const { return homeSsid_; }
  uint32_t deauthsSeen() const { return deauthTotal_; }

 private:
  Mac cameraWas_;
  uint32_t cameraAt_ = 0;
  void onDeauth(const MgmtFrame& f, uint32_t now);
  void onBeacon(const MgmtFrame& f, uint32_t now);
  void judge(ApRecord& a, const MgmtFrame& f, uint32_t now);
  void onJoin(const MgmtFrame& f, uint32_t now);
  bool isHome(const Mac& b) const { return !b.isZero() && (b == homeBssid_ || trusted_.has(b)); }
  ApRecord& record(const Mac& b, uint32_t now, bool& isNew);
  bool bloomAdd(const Mac& m, uint32_t now);  // true when not seen before
  void emit(Threat t, const Mac& m, const MgmtFrame& f, const char* detail);

  struct Burst { Mac bssid; uint32_t since = 0; uint16_t count = 0, seq = 0xFFFF; uint8_t repeats = 0; bool used = false; };

  EventSink& sink_;
  char homeSsid_[33] = {0};
  bool homeSecured_ = true;
  bool learning_ = false, roaming_ = false;
  bool trustedChanged_ = false;
  Mac homeBssid_;
  uint8_t homeChannel_ = 0;
  uint32_t homeSeenAt_ = 0;
  bool homeSeen_ = false, copyPending_ = false;
  uint32_t copyAt_ = 0, cloneSince_ = 0;
  uint8_t copyChannel_ = 0, cloneHits_ = 0;
  Sensitivity sens_ = Sensitivity::Medium;
  MacSet<12> trusted_;
  ApRecord aps_[kMaxAps];
  Burst bursts_[6];
  uint32_t deauthTotal_ = 0;
  DistinctWindow<24> joiners_;
  uint32_t bloom_[128] = {0};
  int bloomBits_ = 0;
  uint32_t bloomWarmUntil_ = 0;
  bool bloomStarted_ = false, bloomWarming_ = false;
  uint32_t floodSince_ = 0;
  int floodCount_ = 0;
};

}  // namespace mc
