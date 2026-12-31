// Shared types for the detection code. Nothing in core/ depends on Arduino or
// ESP-IDF, so it can be unit tested on a normal computer (see test/).
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace mc {

// How strongly something is heard, evened out. It has to get clearly weaker before it stops being close, so it doesn't flip back and forth.
struct Strength {
  void hear(int8_t rssi, int slow = 8) {
    if (!rssi) return;
    x16_ = x16_ ? int16_t(x16_ + (rssi * 16 - x16_) / slow) : int16_t(rssi * 16);
    close_ = value() > (close_ ? -81 : -75);
  }
  int8_t value() const { return int8_t(x16_ / 16); }  // 0 when never measured
  bool far() const { return x16_ && !close_; }
 private:
  int16_t x16_ = 0;
  bool close_ = false;
};

struct Mac {
  uint8_t b[6] = {0};
  Mac() = default;
  explicit Mac(const uint8_t* p) { memcpy(b, p, 6); }
  bool operator==(const Mac& o) const { return memcmp(b, o.b, 6) == 0; }
  bool operator!=(const Mac& o) const { return !(*this == o); }
  bool isZero() const { return !(b[0] | b[1] | b[2] | b[3] | b[4] | b[5]); }
  bool isBroadcast() const { return (b[0] & b[1] & b[2] & b[3] & b[4] & b[5]) == 0xFF; }
  bool isMulticast() const { return b[0] & 1; }
  uint32_t oui() const { return (uint32_t(b[0]) << 16) | (uint32_t(b[1]) << 8) | b[2]; }
  void str(char out[18]) const {
    snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X", b[0], b[1], b[2], b[3], b[4], b[5]);
  }
  static bool parse(const char* s, Mac& out);
};

enum class Threat : uint8_t {
  Deauth,         // forged "disconnect" frames aimed at your WiFi
  DeauthNearby,   // the same, aimed at someone else's WiFi
  EvilTwin,       // an unknown access point using your WiFi name
  ClonedAp,       // your router's own address on the wrong channel
  Karma,          // one access point answering to many names
  BeaconFlood,    // a burst of fake networks
  AuthFlood,      // a burst of fake clients hitting your router
  Pwnagotchi,     // a known WiFi password-capture gadget
  PortScan,       // a device probing MochiGuard's ports
  NetSweep,       // a device mapping your whole network
  ArpSpoof,       // a device pretending to be your router
  RogueDhcp,      // a device handing out network settings
  NewDevice,      // first time this device is seen on your WiFi
  Camera,         // probable camera
  Tracker,        // AirTag or similar staying near you
  Skimmer,        // Bluetooth module often used in card skimmers
  BleSpam,        // Bluetooth pop-up flood
  Flipper,        // Flipper Zero nearby
  Returned,       // something you saved came back
  HackGadget,     // hotspot of a known WiFi attack tool
  DhcpStarve,     // a burst of fake devices asking the router for addresses
  NamePoison,     // a device answering for names that do not exist
  WifiTheft,      // a fake copy of your WiFi while devices are being knocked off the real one
  FakeHotspot,    // an open hotspot posing as someone else's network or as public WiFi
  FakeKeyboard,   // an unknown Bluetooth keyboard, which could type commands into a computer
  PairingMode,    // a device nearby opened itself up for pairing
  TrackerFound,   // a tracking tag was just heard for the first time
                  // Saved logs hold these numbers, so add new threats just above Count.
  Count
};

enum class Source : uint8_t { Wifi, Lan, Ble, Classic };

// What the alert screen may offer for a threat.
// 2 was Save. Everything found is logged by itself now.
enum Action : uint8_t { ActBlock = 1, ActDetails = 2, ActAllow = 4, ActHunt = 8, ActSnooze = 16, ActAllowAll = 32, ActLearn = 64 };

struct ThreatInfo {
  const char* id;
  const char* title;
  bool critical;     // red screen rather than amber
  uint8_t actions;   // Action bits
  const char* advice;
};
const ThreatInfo& threatInfo(Threat t);

struct Event {
  Threat threat = Threat::Count;
  Source source = Source::Wifi;
  Mac mac;             // the device, or the forged address when it cannot be known
  int8_t rssi = 0;     // 0 = unknown
  uint8_t channel = 0;
  char detail[72] = {0};
  char name[21] = {0};  // what the device calls itself, if known
};

// The actions that make sense for this event. Blocking works on devices on your
// WiFi, not on a radio signal from elsewhere.
uint8_t actionsFor(const Event& e);

// True for threats that only say something is around, not that it is attacking.
bool onlyPresence(Threat t);

// Detectors report through this.
struct EventSink {
  virtual void report(const Event& e) = 0;
  virtual ~EventSink() = default;
};

enum class Sensitivity : uint8_t { Low, Medium, High };

// Copies text from the air, keeping printable ASCII only. Names of networks and
// Bluetooth devices are chosen by whoever sent them, so never trust them.
void cleanText(char* out, size_t cap, const uint8_t* in, size_t len);

uint32_t fnv1a(const void* data, size_t len);

// Whether a time has come. Clocks here start again after 49 days, so a time further ahead than any timer is set counts as past.
inline bool due(uint32_t now, uint32_t at) { return at == now || at - now > 1200000; }

// Counts distinct values inside a sliding time window, up to N of them.
template <int N>
class DistinctWindow {
 public:
  int add(uint32_t value, uint32_t now, uint32_t windowMs) {
    int freeSlot = -1, live = 0, oldest = 0;
    bool found = false;
    for (int i = 0; i < N; i++) {
      if (used_[i] && now - at_[i] > windowMs) used_[i] = false;
      if (!used_[i]) { if (freeSlot < 0) freeSlot = i; continue; }
      live++;
      if (val_[i] == value) { at_[i] = now; found = true; }
      if (at_[i] - at_[oldest] > 0x80000000u) oldest = i;
    }
    if (found) return live;
    int slot = freeSlot >= 0 ? freeSlot : oldest;
    if (freeSlot >= 0) live++;
    used_[slot] = true; val_[slot] = value; at_[slot] = now;
    return live;
  }
  int count(uint32_t now, uint32_t windowMs) const { int n = 0; for (int i = 0; i < N; i++) n += used_[i] && now - at_[i] <= windowMs; return n; }
  void remove(uint32_t value) { for (int i = 0; i < N; i++) if (val_[i] == value) used_[i] = false; }
  void clear() { for (bool& u : used_) u = false; }
 private:
  uint32_t val_[N] = {0};
  uint32_t at_[N] = {0};
  bool used_[N] = {false};
};

}  // namespace mc
