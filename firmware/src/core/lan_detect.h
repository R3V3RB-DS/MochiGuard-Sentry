// Watches traffic that reaches MochiGuard over the WiFi it has joined.
// It sees broadcasts from every device, and direct traffic sent to itself.
#pragma once
#include "lists.h"
#include "types.h"

namespace mc {

struct LanRecord {
  enum Kind : uint8_t { Arp, TcpProbe, UdpProbe, DhcpOffer, DhcpAsk, NameReply, Named } kind = Arp;
  Mac src;
  uint32_t srcIp = 0;     // network byte order kept as big-endian value
  uint32_t targetIp = 0;  // ARP only
  uint16_t port = 0;
  char name[24] = {0};    // what the device calls itself, for DhcpAsk and Named
};
// A question for the device at this address: what is your name? Returns its length.
size_t nameQuestion(uint32_t ip, uint8_t out[64]);

// Reads one Ethernet frame. Returns true when it is worth a closer look.
// Runs in the network task, so it must stay quick.
bool parseLan(const uint8_t* p, size_t len, uint32_t myIp, LanRecord& out);

struct LanHost;
// Its own name, or else who made it.
void lanTitle(const LanHost& h, bool router, char* out, size_t cap);

struct LanHost {
  Mac mac;
  uint32_t ip = 0;
  uint32_t lastSeen = 0;
  uint32_t born = 0;     // when it was first noticed since the start
  uint16_t knocked = 0, checked = 0, open = 0;  // one bit for each door of the network check, see netcheck
  bool answered = false;
  bool fresh = false;    // never on this WiFi before
  bool tell = false;     // its report still has to go on the card
  char name[24] = {0};
  uint8_t asked = 0;  // how often it was asked for its name
  bool rtsp = false;  // answered on the camera streaming port
  mutable bool noted = false;  // see BleRecord
  bool used = false;
  bool hidden = false;  // cleared by the person, until it is heard again
};

class LanDetector {
 public:
  static constexpr int kMaxHosts = 48;
  explicit LanDetector(EventSink& sink) : sink_(sink) {}
  void hideAll() { for (LanHost& h : hosts_) h.hidden = true; }
  void setNetwork(uint32_t myIp, uint32_t gatewayIp, const Mac& myMac) {
    myIp_ = myIp; gwIp_ = gatewayIp; myMac_ = myMac;
  }
  // The router's address is learned once and then must not change.
  void setGatewayMac(const Mac& m) { gwMac_ = m; }
  const Mac& gatewayMac() const { return gwMac_; }
  void setSensitivity(Sensitivity s) { sens_ = s; }
  void setLearning(bool on) { learning_ = on; }
  void setAlertNew(bool on) { alertNew_ = on; }
  // MochiGuard just asked the network for a made-up computer name.
  void baitSent(uint32_t now) { baitAt_ = now; baited_ = true; }
  void onRecord(const LanRecord& r, uint32_t now);

  MacSet<96>& known() { return known_; }
  bool knownChanged() { bool c = knownChanged_; knownChanged_ = false; return c; }
  LanHost* hosts() { return hosts_; }
  const LanHost* find(const Mac& m) const;
  void reset();

 private:
  struct Prober {
    Mac mac;
    uint32_t last = 0;
    DistinctWindow<12> ports;
    DistinctWindow<32> targets;
    bool used = false;
  };
  Prober& prober(const Mac& m, uint32_t now);
  void emit(Threat t, const LanRecord& r, const char* detail);
  void touchHost(const LanRecord& r, uint32_t now);

  EventSink& sink_;
  uint32_t myIp_ = 0, gwIp_ = 0;
  Mac myMac_, gwMac_;
  Sensitivity sens_ = Sensitivity::Medium;
  bool learning_ = false, alertNew_ = true, knownChanged_ = false;
  MacSet<96> known_;
  LanHost hosts_[kMaxHosts];
  struct { Mac mac; char name[24]; } early_[4] = {};  // names heard before the device itself
  int nextEarly_ = 0;
  Prober probers_[6];
  DistinctWindow<48> askers_;
  uint32_t baitAt_ = 0;
  bool baited_ = false;
};

void ipStr(uint32_t ip, char out[16]);

}  // namespace mc
