// The network check: looks which doors are open on the devices of the WiFi it has joined, and says what that means.
// Only ever started by hand, one door at a time. It never sends anything through an open door, it only knocks and leaves.
#pragma once
#include "lan_detect.h"

namespace mc {

enum class Risk : uint8_t { Fine, Look, Risky };
struct Port {
  uint16_t number;
  Risk risk;
  const char* name;
  const char* under;  // a few words for a list
  const char* text;   // what it is, and what to do
};
static constexpr int kPorts = 14;
const Port& port(int i);

// The worst open door of a device, or -1.
int worstPort(const LanHost& h);
// What it most likely is, from its name, its maker and its open doors. "Unknown" when nothing points anywhere.
// sure is false when it only goes by a name the device gave itself or by a guess.
const char* lanType(const LanHost& h, bool router, bool& sure);
// Such as "22 SSH, 80 Web page", "none of 14 open" or "not checked yet".
void portsText(const LanHost& h, char* out, size_t cap);
// Everything known about it in one line, for the log on the card.
void reportText(const LanHost& h, bool router, uint32_t now, char* out, size_t cap);

class NetCheck {
 public:
  enum Answer : uint8_t { Waiting, Open, Shut, Failed };
  struct Wire {
    virtual int knock(uint32_t ip, uint16_t port) = 0;  // below 0 when it can't right now
    virtual Answer answer(int handle) = 0;
    virtual void hangUp(int handle) = 0;
    virtual void ask(uint32_t ip) = 0;                  // is anyone at this address?
    virtual bool roomy() = 0;                           // enough memory free
    virtual ~Wire() = default;
  };
  // Other Sentries raise an alert at 5 doors in a minute or 16 addresses in 10 seconds when set to high. So an ESP32 is asked slowly,
  // and addresses go one at a time.
  static constexpr uint32_t kStepMs = 150, kAddressMs = 900, kSlowMs = 16000, kWaitMs = 1200, kGraceMs = 4000, kMostMs = 1200000;

  void start(LanHost* hosts, uint32_t from, uint32_t to, uint32_t now);  // everything from one address up to and including another
  void one(LanHost* hosts, const Mac& m, uint32_t now);
  void stop(Wire& w);
  void tick(Wire& w, LanHost* hosts, uint32_t myIp, uint32_t now);
  bool running() const { return on_; }
  bool on(const Mac& m) const { return on_ && (only_.isZero() || only_ == m); }
  bool single() const { return !only_.isZero(); }
  bool ended() { bool e = ended_; ended_ = false; return e; }  // true once, when all was done
  int percent() const { return percent_; }
 private:
  void begin(LanHost* hosts, uint32_t from, uint32_t to, uint32_t now);
  bool wanted(const LanHost& h) const { return h.used && h.ip && (only_.isZero() || h.mac == only_); }
  void knock(Wire& w, LanHost& h, int index, uint32_t now);
  struct Try { int handle = -1; uint8_t port = 0; uint32_t at = 0; Mac mac; };
  Try try_[3];
  Mac only_;
  uint32_t next_ = 1, end_ = 0, first_ = 1, began_ = 0, stepAt_ = 0, addressAt_ = 0, quietAt_ = 0;
  uint16_t slowAt_[LanDetector::kMaxHosts] = {0};  // in tenths of a second since the start, 0 for never
  int cur_ = -1, percent_ = 0;
  bool on_ = false, ended_ = false;
};

}  // namespace mc
