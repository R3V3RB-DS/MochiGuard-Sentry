// Runs on a normal computer: see tools/test.sh
#include <cmath>
#include "../src/core/netcheck.h"
#include "../src/core/places.h"
#include "../src/core/warmth.h"
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

#include <vector>
#include "../src/core/stage.h"
#include "../src/core/pet.h"
#include "../src/core/fun.h"
#include "../src/core/quiz.h"
#include "../src/core/talk.h"
#include "../src/core/words.h"
#include "../src/core/pals.h"
#include "../src/core/playdate.h"
#include "../src/core/art.h"
#include "../src/core/names.h"
#include "../src/core/clock.h"
#include "../src/core/crowd.h"
#include "../src/core/team.h"
#include "../src/core/game.h"
#include "../src/core/firmware_file.h"
#include "../src/core/hci.h"
#include "../src/core/alerts.h"
#include "../src/core/ble_detect.h"
#include "../src/core/camera_match.h"
#include "../src/core/lan_detect.h"
#include "../src/core/wifi_detect.h"

using namespace mc;
using Bytes = std::vector<uint8_t>;

static int failures = 0, checks = 0;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("FAIL %s:%d  %s\n", __func__, __LINE__, #x); } } while (0)

struct Capture : EventSink {
  std::vector<Event> ev;
  void report(const Event& e) override { ev.push_back(e); }
  int count(Threat t) const { int n = 0; for (auto& e : ev) n += e.threat == t; return n; }
};

static Mac mac(uint8_t a, uint8_t b = 0, uint8_t c = 0) { uint8_t m[6] = {0x02, 0x11, 0x22, a, b, c}; return Mac(m); }
static const uint8_t kFF[6] = {255, 255, 255, 255, 255, 255};

static Bytes mgmt(uint8_t subtype, const Mac& da, const Mac& sa, const Mac& bssid) {
  Bytes f(24, 0);
  f[0] = uint8_t(subtype << 4);
  memcpy(&f[4], da.b, 6); memcpy(&f[10], sa.b, 6); memcpy(&f[16], bssid.b, 6);
  return f;
}
// caps: RSN capability bits. sec: 0 open, 1 WPA2, 2 WPA3
static Bytes beacon(const Mac& bssid, const std::string& ssid, uint8_t ch, int sec, uint16_t caps = 0, bool wps = false) {
  Bytes f = mgmt(SubBeacon, Mac(kFF), bssid, bssid);
  Bytes fixed(12, 0);
  if (sec) fixed[10] = 0x10;
  f.insert(f.end(), fixed.begin(), fixed.end());
  f.push_back(0); f.push_back(uint8_t(ssid.size())); f.insert(f.end(), ssid.begin(), ssid.end());
  f.insert(f.end(), {3, 1, ch});
  if (sec) f.insert(f.end(), {48, 20, 1, 0, 0, 0x0F, 0xAC, 4, 1, 0, 0, 0x0F, 0xAC, 4, 1, 0, 0, 0x0F, 0xAC, uint8_t(sec == 2 ? 8 : 2), uint8_t(caps), uint8_t(caps >> 8)});
  if (wps) f.insert(f.end(), {221, 4, 0, 0x50, 0xF2, 4});
  return f;
}
static void feed(WifiDetector& d, const Bytes& b, uint32_t now, uint8_t ch = 6) {
  MgmtFrame f;
  if (parseMgmt(b.data(), b.size(), -50, ch, f)) d.onFrame(f, now);
}
static void feedAt(WifiDetector& d, const Bytes& b, uint32_t now, int rssi) {
  MgmtFrame f;
  if (parseMgmt(b.data(), b.size(), int8_t(rssi), 6, f)) d.onFrame(f, now);
}

static const Mac kHome = mac(1);

static void setupHome(WifiDetector& w) {
  w.setHome("Home", true); w.setConnection(kHome, 6); w.trusted().add(kHome);
}

static void test_parse_security() {
  MgmtFrame f;
  Bytes b = beacon(kHome, "Home", 6, 2, 0xC0, true);
  CHECK(parseMgmt(b.data(), b.size(), -40, 6, f));
  CHECK(!strcmp(f.ssid, "Home") && f.apChannel == 6 && f.sec.sae && !f.sec.psk && f.sec.pmfRequired && f.sec.pmfCapable && f.sec.wps);
  b = beacon(kHome, "Home", 6, 1);
  CHECK(parseMgmt(b.data(), b.size(), -40, 6, f) && f.sec.psk && !f.sec.sae && !f.sec.pmfCapable);
}

static void test_parse_survives_garbage() {
  srand(1);
  MgmtFrame f; LanRecord r;
  for (int i = 0; i < 300000; i++) {
    Bytes b(size_t(rand() % 90));
    for (auto& x : b) x = uint8_t(rand());
    if (b.size() > 24 && i % 2) { b[0] = 0x80; }
    if (b.size() > 14 && i % 3 == 0) { b[12] = 8; b[13] = uint8_t(i % 2 ? 0 : 6); if (b.size() > 24) { b[14] = 0x45; b[23] = i % 4 ? 6 : 17; } }
    // Exact-size copies so the address sanitizer catches any overread.
    parseMgmt(b.data(), b.size(), 0, 1, f);
    parseLan(b.data(), b.size(), 0, r);
    parseAdv(b.data(), b.size());
  }
  for (size_t n = 0; n < 80; n++) {  // every truncation of a real beacon
    Bytes b = beacon(kHome, "Home", 6, 2, 0xC0, true);
    if (n < b.size()) b.resize(n);
    Bytes exact(b);
    parseMgmt(exact.data(), exact.size(), 0, 1, f);
  }
  CHECK(true);
}

static void test_deauth() {
  Capture c; WifiDetector w(c); setupHome(w);
  Bytes d = mgmt(SubDeauth, mac(9), kHome, kHome); d.insert(d.end(), {7, 0});
  for (int i = 0; i < 6; i++) feed(w, d, 1000 + uint32_t(i) * 10);
  CHECK(c.ev.empty());  // a router dropping one client is normal
  for (int i = 0; i < 10; i++) feed(w, d, 1100 + uint32_t(i) * 10);
  CHECK(c.count(Threat::Deauth) == 1);
  Capture c2; WifiDetector w2(c2); setupHome(w2);
  for (uint32_t i = 0; i < 40; i++) feed(w2, d, i * 2000);
  CHECK(c2.ev.empty());  // slow trickle is not a flood
  Bytes o = mgmt(SubDeauth, Mac(kFF), mac(5), mac(5)); o.insert(o.end(), {7, 0});
  for (uint32_t i = 0; i < 30; i++) feed(w2, o, 100000 + i * 10);
  CHECK(c2.count(Threat::DeauthNearby) == 1 && c2.count(Threat::Deauth) == 0);

  // No-WiFi mode: a router dropping devices that already left repeats each message many times.
  auto say = [](WifiDetector& w, const Mac& to, uint16_t seq, uint8_t flags, uint32_t at) {
    Bytes x = mgmt(SubDeauth, to, mac(5), mac(5)); x[1] = flags; x[22] = uint8_t(seq << 4); x[23] = uint8_t(seq >> 4);
    x.insert(x.end(), {4, 0}); feed(w, x, at);
  };
  Capture c3; WifiDetector w3(c3); w3.setRoaming(true);
  for (int m = 0; m < 5; m++) for (int i = 0; i < 12; i++) say(w3, mac(uint8_t(20 + m)), uint16_t(100 + m), i ? 8 : 0, 1000 + uint32_t(m * 500 + i * 3));
  CHECK(c3.ev.empty());
  for (int i = 0; i < 60; i++) say(w3, mac(9), uint16_t(300 + i), 0x40, 20000 + uint32_t(i) * 10);  // encrypted, so not forged
  CHECK(c3.ev.empty());
  for (int i = 0; i < 14; i++) say(w3, mac(9), uint16_t(400 + i), 0, 40000 + uint32_t(i) * 50);  // one victim, new messages
  CHECK(c3.count(Threat::DeauthNearby) == 1);
  for (int i = 0; i < 10; i++) say(w3, Mac(kFF), 0, 0, 60000 + uint32_t(i) * 50);  // tools that never change the number
  CHECK(c3.count(Threat::DeauthNearby) == 2);
  for (int i = 0; i < 40; i++) say(w3, mac(9), 7, 8, 80000 + uint32_t(i) * 20);  // or mark everything as a repeat
  CHECK(c3.count(Threat::DeauthNearby) == 3);
}

static void test_network_badge() {
  Team t; t.pick(Hero::Knight);
  for (uint32_t i = 0; i < 37; i++) { t.find(Find::Network, i * 2654435761u, 1000); t.find(Find::Network, i * 2654435761u, 2000); }
  CHECK(t.badge(1, 0).have == 37 && t.found(Find::Network) == 8);  // all count for the badge, few give points
  Team u; u.loadNets(t.netsBlob(), t.netsSize());
  CHECK(u.badge(1, 0).have == 37);
  u.find(Find::Network, 5 * 2654435761u, 1000); CHECK(u.badge(1, 0).have == 37);
  for (uint32_t i = 100; i < 200; i++) u.find(Find::Network, i * 2654435761u, 1000);
  CHECK(u.badge(1, 0).have == 50 && u.badge(1, 0).done());
}

static void test_evil_twin() {
  Capture c; WifiDetector w(c); setupHome(w);
  for (uint32_t i = 0; i < 20; i++) feed(w, beacon(kHome, "Home", 6, 1), i * 100);
  CHECK(c.ev.empty());
  for (uint32_t i = 0; i < 5; i++) feed(w, beacon(mac(7), "Home", 1, 0), 3000 + i * 100, 1);
  CHECK(c.count(Threat::EvilTwin) == 1);
  CHECK(strstr(c.ev[0].detail, "no password"));
}

static void test_mesh_learned() {
  Capture c; WifiDetector w(c); setupHome(w);
  w.setLearning(true);
  feed(w, beacon(mac(8), "Home", 11, 1), 100, 11);
  feed(w, beacon(mac(9), "Home", 11, 0), 100, 11);  // open copy is never learned
  w.setLearning(false);
  for (uint32_t i = 0; i < 10; i++) feed(w, beacon(mac(8), "Home", 11, 1), 200 + i * 100, 11);
  CHECK(c.ev.empty());
  CHECK(w.trustedChanged() && w.trusted().has(mac(8)) && !w.trusted().has(mac(9)));
}

static void test_clone_and_channel_move() {
  Capture c; WifiDetector w(c); setupHome(w);
  uint32_t t = 0;
  for (int i = 0; i < 10; i++) { feed(w, beacon(kHome, "Home", 6, 1), t += 100); feed(w, beacon(kHome, "Home", 11, 1), t += 100); }
  CHECK(c.count(Threat::ClonedAp) >= 1);
  Capture c2; WifiDetector w2(c2); setupHome(w2);
  feed(w2, beacon(kHome, "Home", 6, 1), 0);
  for (uint32_t i = 0; i < 20; i++) feed(w2, beacon(kHome, "Home", 11, 1), 5000 + i * 100);
  CHECK(c2.ev.empty());  // the router itself moved
  // A scan visits other channels, and for a moment the connection seemed to be on the visited one (version 7).
  Capture c3; WifiDetector w3(c3); setupHome(w3);
  for (uint32_t i = 0; i < 10; i++) feed(w3, beacon(kHome, "Home", 6, 1), i * 100);
  w3.setConnection(kHome, 1);
  for (uint32_t i = 10; i < 25; i++) feed(w3, beacon(kHome, "Home", 6, 1), i * 100, 5);
  w3.setConnection(kHome, 6);
  for (uint32_t i = 25; i < 60; i++) feed(w3, beacon(kHome, "Home", 6, 1), i * 100);
  CHECK(c3.ev.empty());
  // A copy far away is only heard for a moment in each scan, once a minute.
  Capture c4; WifiDetector w4(c4); setupHome(w4);
  for (uint32_t s = 0; s < 300; s++) for (uint32_t i = 0; i < 9; i++) feed(w4, beacon(kHome, "Home", s % 60 == 30 && i == 4 ? 11 : 6, 1), s * 1000 + i * 100);
  CHECK(c4.count(Threat::ClonedAp) >= 1);
}

static void test_karma_flood_auth_pwn() {
  Capture c; WifiDetector w(c); setupHome(w);
  feed(w, beacon(mac(3), "CoffeeShop", 6, 0), 10); feed(w, beacon(mac(3), "Airport", 6, 0), 20);
  CHECK(c.count(Threat::Karma) == 0);
  feed(w, beacon(mac(3), "Hotel", 6, 0), 30);
  CHECK(c.count(Threat::Karma) == 1);

  // The first two minutes only learn, so a busy street is not an attack.
  for (int i = 0; i < 100; i++) feed(w, beacon(mac(20, uint8_t(i)), "n" + std::to_string(i), 6, 1), 1000 + uint32_t(i));
  CHECK(c.count(Threat::BeaconFlood) == 0);
  for (int i = 0; i < 100; i++) feed(w, beacon(mac(21, uint8_t(i)), "m" + std::to_string(i), 6, 1), 200000 + uint32_t(i) * 20);
  CHECK(c.count(Threat::BeaconFlood) >= 1);

  for (int i = 0; i < 30; i++) feed(w, mgmt(SubAuth, kHome, mac(30, uint8_t(i)), kHome), 300000 + uint32_t(i));
  CHECK(c.count(Threat::AuthFlood) == 1);

  const uint8_t p[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD};
  feed(w, beacon(Mac(p), "", 6, 0), 400000);
  CHECK(c.count(Threat::Pwnagotchi) == 1);
  feed(w, beacon(mac(40), "IPCAM-1234", 6, 0), 400001);
  CHECK(c.count(Threat::Camera) == 1);
}

static constexpr uint32_t kMe = 0xC0A80132, kGw = 0xC0A80101;
static const Mac kMyMac = mac(100), kGwMac = mac(101);

static Bytes arp(const Mac& src, uint32_t sip, uint32_t tip, uint16_t op = 1) {
  Bytes f(42, 0);
  memcpy(&f[0], kFF, 6); memcpy(&f[6], src.b, 6);
  f[12] = 8; f[13] = 6; f[15] = 1; f[16] = 8; f[18] = 6; f[19] = 4; f[21] = uint8_t(op);
  memcpy(&f[22], src.b, 6);
  for (int i = 0; i < 4; i++) { f[size_t(28 + i)] = uint8_t(sip >> (24 - 8 * i)); f[size_t(38 + i)] = uint8_t(tip >> (24 - 8 * i)); }
  return f;
}
static Bytes ip4(const Mac& src, uint32_t sip, uint32_t dip, uint8_t proto, uint16_t sp, uint16_t dp, uint8_t flags = 0) {
  Bytes f(14 + 20 + 20, 0);
  memcpy(&f[6], src.b, 6); f[12] = 8; f[14] = 0x45; f[23] = proto;
  for (int i = 0; i < 4; i++) { f[size_t(26 + i)] = uint8_t(sip >> (24 - 8 * i)); f[size_t(30 + i)] = uint8_t(dip >> (24 - 8 * i)); }
  f[34] = uint8_t(sp >> 8); f[35] = uint8_t(sp); f[36] = uint8_t(dp >> 8); f[37] = uint8_t(dp); f[47] = flags;
  return f;
}
static void feed(LanDetector& d, const Bytes& b, uint32_t now) {
  LanRecord r;
  if (parseLan(b.data(), b.size(), kMe, r)) d.onRecord(r, now);
}
static void setupLan(LanDetector& l) { l.setNetwork(kMe, kGw, kMyMac); l.setGatewayMac(kGwMac); l.setAlertNew(false); }

static void test_port_scan() {
  Capture c; LanDetector l(c); setupLan(l);
  const Mac bad = mac(66); const uint32_t bip = kMe + 5;
  for (uint16_t p = 1; p <= 7; p++) feed(l, ip4(bad, bip, kMe, 6, 40000, p, 0x02), p * 10u);
  CHECK(c.ev.empty());
  feed(l, ip4(bad, bip, kMe, 6, 40000, 8, 0x02), 100);
  CHECK(c.count(Threat::PortScan) == 1 && c.ev[0].mac == bad);
  Capture c2; LanDetector l2(c2); setupLan(l2);
  for (uint16_t p = 1; p < 60; p++) {
    feed(l2, ip4(bad, bip, kMe, 6, 40000, 80, 0x02), p * 10u);                        // same port again and again
    feed(l2, ip4(bad, bip, kMe, 6, 443, uint16_t(50000 + p), 0x12), p * 10u);         // replies to MochiGuard
    feed(l2, ip4(kGwMac, kGw, kMe, 17, 53, uint16_t(50000 + p)), p * 10u);            // DNS answers
    feed(l2, ip4(bad, bip, kMe + 1, 6, 40000, p, 0x02), p * 10u);                     // aimed at someone else
  }
  CHECK(c2.ev.empty());
  for (uint16_t p = 100; p < 110; p++) feed(l2, ip4(bad, bip, kMe, 6, 40000, p, 0x29), 5000u + p);  // stealth scan
  CHECK(c2.count(Threat::PortScan) == 1);
}

static void test_sweep_spoof_dhcp_new() {
  Capture c; LanDetector l(c); setupLan(l);
  for (uint32_t i = 1; i < 60; i++) feed(l, arp(kGwMac, kGw, kGw + i), i * 10);
  CHECK(c.ev.empty());  // routers look everyone up
  for (uint32_t i = 1; i < 30; i++) feed(l, arp(mac(50), kGw + 9, kGw + i), i * 10);
  CHECK(c.count(Threat::NetSweep) == 1);
  feed(l, arp(mac(51), kGw, kMe, 2), 1000);
  CHECK(c.count(Threat::ArpSpoof) == 1);
  CHECK(l.gatewayMac() == kGwMac);
  feed(l, ip4(kGwMac, kGw, 0xFFFFFFFF, 17, 67, 68), 1100);
  CHECK(c.count(Threat::RogueDhcp) == 0);
  feed(l, ip4(mac(52), kGw + 7, 0xFFFFFFFF, 17, 67, 68), 1200);
  CHECK(c.count(Threat::RogueDhcp) == 1);
  l.setAlertNew(true); l.setLearning(true);
  feed(l, arp(mac(53), kGw + 20, kGw), 1300);
  CHECK(c.count(Threat::NewDevice) == 0);
  l.setLearning(false);
  feed(l, arp(mac(54), kGw + 21, kGw), 1400);
  feed(l, arp(mac(54), kGw + 21, kGw), 1500);
  CHECK(c.count(Threat::NewDevice) == 1);
  Mac hik; CHECK(Mac::parse("44:19:B6:01:02:03", hik));
  feed(l, arp(hik, kGw + 22, kGw), 1600);
  CHECK(c.count(Threat::Camera) == 1);
}

static Bytes adv(uint8_t type, Bytes d) { Bytes a = {uint8_t(d.size() + 1), type}; a.insert(a.end(), d.begin(), d.end()); return a; }
static BleKind kind(const Bytes& b) { return parseAdv(b.data(), b.size()).kind; }

static void test_ble_kinds() {
  Bytes tag = {0x4C, 0, 0x12, 0x19, 0x10}; tag.resize(29);
  CHECK(kind(adv(0xFF, tag)) == BleKind::FindMyAway);
  tag[4] = 0x00; CHECK(kind(adv(0xFF, tag)) == BleKind::Other);  // a lost iPhone, not a tag
  CHECK(kind(adv(0xFF, {0x4C, 0, 0x12, 0x02, 0x10, 0})) == BleKind::FindMyNear);
  CHECK(kind(adv(0xFF, {0x4C, 0, 0x12, 0x02, 0, 0})) == BleKind::Other);  // a phone
  CHECK(kind(adv(0x16, {0x5A, 0xFD, 0x15})) == BleKind::SmartTagNear && kind(adv(0x16, {0x5A, 0xFD, 0x40})) == BleKind::Other);
  CHECK(kind(adv(0x16, {0x33, 0xFE, 1, 1})) == BleKind::Chipolo && kind(adv(0x16, {0x33, 0xFE, 1, 0})) == BleKind::ChipoloNear);
  CHECK(kind(adv(0x16, {0x25, 0xFA, 1})) == BleKind::PebbleBee && kind(adv(0x03, {0x25, 0xFA})) == BleKind::PebbleBee);
  CHECK(kind(adv(0x03, {0xA6, 0xFE})) == BleKind::GoPro && kind(adv(0xFF, {0xD7, 0x10, 1})) == BleKind::Insta360);
  CHECK(kind(adv(0xFF, {0x19, 0x0C})) == BleKind::HomeCamera && kind(adv(0xFF, {0xAA, 0x08, 1})) == BleKind::Dji);
  CHECK(isTracker(BleKind::PebbleBee) && isTracker(BleKind::ChipoloNear) && !isTracker(BleKind::GoPro) && isCamera(BleKind::Dji));
  { Capture c; BleDetector b(c); Bytes dji = adv(0xFF, {0xAA, 0x08, 1}), pro = adv(0x03, {0xA6, 0xFE});
    b.onAdv(mac(1), dji.data(), dji.size(), -50, 1000); CHECK(c.count(Threat::Camera) == 0);
    b.onAdv(mac(2), pro.data(), pro.size(), -50, 1000); CHECK(c.count(Threat::Camera) == 1); }
  CHECK(kind(adv(0xFF, {0x4C, 0, 0x10, 0x05, 1, 2, 3, 4, 5})) == BleKind::Other);
  CHECK(kind(adv(0x16, {0xB2, 0xFC, 1, 0})) == BleKind::DultAway);
  CHECK(kind(adv(0x16, {0xB2, 0xFC, 1, 1})) == BleKind::DultNear);
  CHECK(kind(adv(0x16, {0xAA, 0xFE, 0x41, 1})) == BleKind::GoogleTagAway);
  CHECK(kind(adv(0x16, {0xAA, 0xFE, 0x10, 1})) == BleKind::Other);  // Eddystone beacon
  CHECK(kind(adv(0x16, {0x5A, 0xFD, 0x13})) == BleKind::SmartTag);
  CHECK(kind(adv(0x09, {'F', 'l', 'i', 'p', 'p', 'e', 'r', ' ', 'X'})) == BleKind::Flipper);
  CHECK(kind(adv(0x09, {'H', 'C', '-', '0', '5'})) == BleKind::SkimmerModule);
}

static std::string title(const Bytes& b, bool priv = true) { BleRecord r; BleInfo i = parseAdv(b.data(), b.size()); r.kind = i.kind; r.clues = i.clues; r.privateAddress = priv; memcpy(r.name, i.name, sizeof(r.name)); char o[40]; bleTitle(r, o, sizeof(o)); return o; }

static void test_naming() {
  Bytes tag = {0x4C, 0, 0x12, 0x19, 0x10}; tag.resize(29);
  CHECK(title(adv(0xFF, tag)) == "AirTag"); tag[4] = 0x20; CHECK(title(adv(0xFF, tag)) == "Find My tag"); tag[4] = 0x30; CHECK(title(adv(0xFF, tag)) == "AirPods left behind");
  tag[4] = 0; CHECK(title(adv(0xFF, tag)) == "iPhone, iPad or Mac");
  CHECK(title(adv(0xFF, {0x4C, 0, 0x12, 0x02, 0, 0})) == "iPhone, iPad or Mac" && title(adv(0xFF, {0x4C, 0, 0x10, 0x05, 1, 2, 3, 4, 5})) == "iPhone, iPad or Mac");
  CHECK(kind(adv(0xFF, {0x4C, 0, 0x12, 0x02, 0x30, 0})) == BleKind::Other && title(adv(0xFF, {0x4C, 0, 0x12, 0x02, 0x30, 0})) == "AirPods");  // in use
  CHECK(kind(adv(0xFF, {0x4C, 0, 0x12, 0x02, 0x20, 0, 0x07, 0x19})) == BleKind::Other);  // headphones, not a tag
  CHECK(title(adv(0xFF, {0x4C, 0, 0x07, 0x19, 1, 0x0E, 0x20, 0})) == "AirPods Pro");
  CHECK(title(adv(0xFF, {0x4C, 0})) == "Apple device" && title(adv(0xFF, {0x4C, 0, 0x06, 0x03, 1, 1, 1})) == "Smart home gadget");
  CHECK(title(adv(0xFF, {0x75, 0, 9})) == "Samsung device" && title(adv(0x16, {0xF3, 0xFE, 1})) == "Android phone");
  CHECK(title(adv(0xFF, {0x06, 0, 1, 0x29, 0})) == "Windows PC" && title(adv(0x19, {0x41, 0x09})) == "Headphones");
  Bytes bose = adv(0xFF, {0x9E, 0, 1}), ap = adv(0x19, {0x41, 0x09}); bose.insert(bose.end(), ap.begin(), ap.end()); CHECK(title(bose) == "Bose headphones");
  Bytes named = adv(0x09, {'T', 'V', '1'}); CHECK(title(named) == "TV1" && title({}).empty());
  CHECK(title(adv(0x16, {0xFA, 0xFF, 0x0D, 1})) == "Drone" && kind(adv(0x03, {0x33, 0xFE})) == BleKind::Chipolo && kind(adv(0xFF, {0x5B, 0x0D, 1})) == BleKind::HomeCamera);
  CHECK(gadgetFromClass(0x240404) == Gadget::Headphones && gadgetFromClass(0x5A020C) == Gadget::Phone && gadgetFromClass(0) == Gadget::None);
  Mac apple; CHECK(Mac::parse("F0:18:98:01:02:03", apple)); CHECK(!strcmp(brandOf(apple), "Apple")); Mac priv = apple; priv.b[0] |= 2; CHECK(!brandOf(priv));
  CHECK(!strcmp(makerName(0x02E5), "Espressif") && !makerName(kNoMaker)[0]);
  // A tag that was never set up counts only once it has stayed, because pop-up floods copy it.
  Capture c; BleDetector b(c); Bytes fresh = {0x4C, 0, 0x07, 0x19, 5, 0, 0x55}; fresh.resize(29); Bytes f = adv(0xFF, fresh);
  b.onAdv(mac(1), f.data(), f.size(), -50, 0); CHECK(b.find(mac(1))->kind == BleKind::PopUp);
  for (uint32_t t = 2000; t < 30000; t += 2000) b.onAdv(mac(1), f.data(), f.size(), -50, t);
  CHECK(b.find(mac(1))->kind == BleKind::NewTag && isTracker(BleKind::NewTag) && c.count(Threat::Tracker) == 0 && c.count(Threat::TrackerFound) == 1);
}

static void test_tag_changes_address() {
  Capture c; BleDetector b(c);
  Bytes tag = {0x4C, 0, 0x12, 0x19, 0x10}; tag.resize(29); Bytes a = adv(0xFF, tag);
  Mac from, to;
  for (uint32_t t = 0; t < 400000; t += 2000) b.onAdv(mac(1), a.data(), a.size(), -60, t);
  CHECK(!b.moved(from, to));
  for (uint32_t t = 402000; t < 620000; t += 2000) b.onAdv(mac(2), a.data(), a.size(), -62, t);
  CHECK(b.moved(from, to) && from == mac(1) && to == mac(2) && !b.moved(from, to) && !b.find(mac(1)) && c.count(Threat::Tracker) == 1);
  // A second tag while the first is still talking stays a second tag.
  b.onAdv(mac(3), a.data(), a.size(), -62, 620000); CHECK(!b.moved(from, to) && b.find(mac(2)) && b.find(mac(3)));
  // Time with the owner around does not count.
  Capture c2; BleDetector b2(c2); Bytes n = adv(0xFF, {0x4C, 0, 0x12, 0x02, 0x10, 0});
  for (uint32_t t = 0; t < 3600000; t += 10000) b2.onAdv(mac(1), n.data(), n.size(), -60, t);
  for (uint32_t t = 3600000; t < 4190000; t += 10000) b2.onAdv(mac(1), a.data(), a.size(), -60, t);
  CHECK(c2.count(Threat::Tracker) == 0); b2.onAdv(mac(1), a.data(), a.size(), -60, 4200000); CHECK(c2.count(Threat::Tracker) == 1);
}

static Bytes udp(const Mac& m, uint32_t from, uint32_t to, uint16_t sp, uint16_t dp, const Bytes& body) { Bytes f = ip4(m, from, to, 17, sp, dp); f.resize(42); f.insert(f.end(), body.begin(), body.end()); return f; }

static void test_lan_names() {
  Capture c; LanDetector l(c); l.setNetwork(kMe, kGw, mac(99)); l.setGatewayMac(kGwMac);
  const uint32_t ip = kGw + 30;
  auto dns = [&](Bytes q, uint32_t src, uint16_t dport = 5353) { return udp(mac(60), src, 0xE00000FB, 5353, dport, q); };
  uint8_t ask[64]; size_t n = nameQuestion(ip, ask); CHECK(n < 64);
  Bytes ptr(ask, ask + n); ptr[2] = 0x84; ptr[7] = 1;  // the same question, now with an answer that points back at it
  for (int x : std::initializer_list<int>{0xC0, 12, 0, 12, 0, 1, 0, 0, 0, 9, 0, 14, 3, 'i', 'P', 'd', 5, 'l', 'o', 'c', 'a', 'l', 0}) ptr.push_back(uint8_t(x));
  LanRecord r; Bytes good = dns(ptr, ip); CHECK(parseLan(good.data(), good.size(), kMe, r) == false);  // the length is wrong
  ptr[n + 11] = 11; good = dns(ptr, ip); CHECK(parseLan(good.data(), good.size(), kMe, r) && r.kind == LanRecord::Named && !strcmp(r.name, "iPd"));
  Bytes other = dns(ptr, ip + 1); CHECK(!parseLan(other.data(), other.size(), kMe, r));  // an answer about somebody else
  feed(l, arp(mac(60), ip, kGw), 1000); char o[40]; lanTitle(*l.find(mac(60)), false, o, sizeof(o)); CHECK(!strcmp(o, "Phone or laptop, private"));
  l.onRecord([&] { LanRecord q; parseLan(good.data(), good.size(), kMe, q); return q; }(), 1100);
  lanTitle(*l.find(mac(60)), false, o, sizeof(o)); CHECK(!strcmp(o, "iPd"));
  Bytes a = {0, 0, 0x84, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2, 'T', 'V', 5, 'l', 'o', 'c', 'a', 'l', 0, 0, 1, 0x80, 1, 0, 0, 0, 9, 0, 4, uint8_t(ip >> 24), uint8_t(ip >> 16), uint8_t(ip >> 8), uint8_t(ip)};
  Bytes af = dns(a, ip); CHECK(parseLan(af.data(), af.size(), kMe, r) && !strcmp(r.name, "TV"));
  Bytes loop = {0, 0, 0x84, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0xC0, 12, 0, 1}; Bytes lf = dns(loop, ip); CHECK(!parseLan(lf.data(), lf.size(), kMe, r));
  // Random answers must not read outside the message.
  uint32_t s = 9; auto rnd = [&] { s = s * 1664525u + 1013904223u; return uint8_t(s >> 24); };
  for (int i = 0; i < 100000; i++) { Bytes q = i & 1 ? ptr : a; for (int k = 0; k < 3; k++) q[rnd() % q.size()] = rnd(); if (i % 3 == 0) q.resize(rnd() % q.size() + 1); Bytes w = dns(q, ip); auto* tight = new uint8_t[w.size()]; memcpy(tight, w.data(), w.size()); parseLan(tight, w.size(), kMe, r); delete[] tight; }
  // A name given while asking for an address is kept until the device itself is heard.
  Bytes d(240, 0); d[0] = 1; Mac m = mac(61); memcpy(&d[28], m.b, 6); for (int x : std::initializer_list<int>{53, 1, 3, 12, 5, 'P', 'i', 'x', 'e', 'l', 255}) d.push_back(uint8_t(x));
  feed(l, udp(mac(61), 0, 0xFFFFFFFF, 68, 67, d), 2000); feed(l, arp(mac(61), ip + 5, kGw), 2100);
  CHECK(l.find(mac(61)) && !strcmp(l.find(mac(61))->name, "Pixel"));
}

static void test_tracker_found() {
  Bytes tag = {0x4C, 0, 0x12, 0x19, 0x10}; tag.resize(29); Bytes away = adv(0xFF, tag), near = adv(0xFF, {0x4C, 0, 0x12, 0x02, 0x10, 0});
  Capture c; BleDetector b(c);
  b.onAdv(mac(1), away.data(), away.size(), -80, 1000);
  CHECK(c.count(Threat::TrackerFound) == 1 && c.ev[0].mac == mac(1));  // at its very first message, also far away
  for (uint32_t t = 3000; t < 300000; t += 2000) b.onAdv(mac(1), away.data(), away.size(), -80, t);
  CHECK(c.count(Threat::TrackerFound) == 1);
  b.onAdv(mac(2), near.data(), near.size(), -90, 301000); CHECK(c.count(Threat::TrackerFound) == 1);  // somebody's keys, further on
  b.onAdv(mac(3), near.data(), near.size(), -60, 302000); CHECK(c.count(Threat::TrackerFound) == 2);
  // A new address of the same tag is not news. A hunt can go on with it.
  Capture c2; BleDetector b2(c2); Mac to;
  for (uint32_t t = 0; t < 60000; t += 2000) b2.onAdv(mac(1), away.data(), away.size(), -60, t);
  CHECK(!b2.successor(mac(1), BleKind::FindMyAway, 58000, 66000, to));
  b2.onAdv(mac(2), near.data(), near.size(), -45, 66000);  // much closer, and with its owner by now, so the detector itself is not sure
  CHECK(b2.successor(mac(1), BleKind::FindMyAway, 58000, 67000, to) && to == mac(2));
  b2.onAdv(mac(3), away.data(), away.size(), -50, 67000);
  CHECK(!b2.successor(mac(1), BleKind::FindMyAway, 58000, 68000, to));  // two of them, so nobody can tell
  CHECK(!b2.successor(mac(1), BleKind::Tile, 58000, 68000, to));
  // A flood of made-up tags doesn't fill the log.
  Capture c3; BleDetector b3(c3);
  for (int i = 0; i < 80; i++) b3.onAdv(mac(5, uint8_t(i)), away.data(), away.size(), -50, uint32_t(i) * 500);
  CHECK(c3.count(Threat::TrackerFound) == 5);
  // On the screen: one alert for all of them, which goes away by itself, and is back after a restart.
  DeviceLists l; LogBook log; Journal j; AlertCenter a(l, log, j);
  Event e; e.threat = Threat::TrackerFound; e.source = Source::Ble; e.mac = mac(1);
  a.tick(1000); a.report(e); e.mac = mac(2); a.tick(3000); a.report(e);
  CHECK(a.openCount() == 1 && a.current()->ev.mac == mac(2) && j.size() == 2);
  a.tick(3000 + AlertCenter::kNewsMs + 1000); CHECK(a.openCount() == 0 && a.level() == AlertCenter::Level::Calm);
  AlertCenter again(l, log, j); again.recall(); again.tick(5000); again.report(e); CHECK(again.openCount() == 1);
  e.threat = Threat::Tracker; again.report(e); CHECK(again.openCount() == 1 && again.current()->ev.threat == Threat::Tracker);
  CHECK(l.set(mac(9), ListKind::Allow, "mine", 0)); e.threat = Threat::TrackerFound; e.mac = mac(9); again.report(e); CHECK(again.openCount() == 1);
  // The card's list of everything.
  char line[260]; FoundLine f{0, 125, "Bluetooth", "=cmd\"x", "Phone", mac(1), Source::Ble, -60};
  foundLine(f, 0, line, sizeof(line)); CHECK(strstr(line, "2 min after starting,Bluetooth,\"'=cmd\"\"x\",\"Phone\",") == line && strstr(line, ",Bluetooth,-60\r\n"));
}

static void test_tracker_following() {
  Capture c; BleDetector b(c);
  Bytes tag = {0x4C, 0, 0x12, 0x19, 0x10}; tag.resize(29);
  Bytes a = adv(0xFF, tag);
  for (uint32_t t = 0; t < 590000; t += 10000) b.onAdv(mac(1), a.data(), a.size(), -60, t);
  CHECK(c.count(Threat::Tracker) == 0);
  b.onAdv(mac(1), a.data(), a.size(), -60, 600000);
  b.onAdv(mac(1), a.data(), a.size(), -60, 610000);
  CHECK(c.count(Threat::Tracker) == 1);
  // A tag that passes twice, an hour apart, was not following.
  b.onAdv(mac(2), a.data(), a.size(), -60, 1000000);
  b.onAdv(mac(2), a.data(), a.size(), -60, 4600000);
  CHECK(c.count(Threat::Tracker) == 1);
  // Survives a crowd of other devices.
  Capture c2; BleDetector b2(c2);
  for (uint32_t t = 0; t <= 600000; t += 1000) {
    if (t % 10000 == 0) b2.onAdv(mac(1), a.data(), a.size(), -60, t);
    Bytes n = adv(0x09, {'x'});
    b2.onAdv(mac(9, uint8_t(t / 1000), uint8_t(t / 256000)), n.data(), n.size(), -60, t);
  }
  CHECK(c2.count(Threat::Tracker) == 1);
}

static void test_ble_spam_and_skimmer() {
  Capture c; BleDetector b(c);
  Bytes p = {0x4C, 0, 0x07, 0x19}; p.resize(29);
  Bytes a = adv(0xFF, p);
  for (uint32_t i = 0; i < 100; i++) b.onAdv(mac(1), a.data(), a.size(), -60, i);  // one real pair of AirPods
  CHECK(c.ev.empty());
  for (uint32_t i = 0; i < 60; i++) b.onAdv(mac(2, uint8_t(i)), a.data(), a.size(), -60, 1000 + i * 100);
  CHECK(c.count(Threat::BleSpam) == 1);
  { // Thirty real gadgets that stay in a busy office are not a flood, all heard at once at the start or one after another.
    Capture q; BleDetector o(q); o.setSensitivity(Sensitivity::High);
    for (uint32_t t = 0; t < 60000; t += 100) for (uint32_t i = 0; i < 30; i++) if (i < 20 || t >= i * 300) o.onAdv(mac(5, uint8_t(i)), a.data(), a.size(), -60, t);
    CHECK(q.count(Threat::BleSpam) == 0);
    for (uint32_t i = 0; i < 60; i++) o.onAdv(mac(6, uint8_t(i)), a.data(), a.size(), -48, 61000 + i * 150);  // and a flood still shows among them
    CHECK(q.count(Threat::BleSpam) >= 1);
  }
  { // Once it has listened for a while a flood is called at the 25th address. Here that is after 2.4 seconds.
    Capture q; BleDetector o(q);
    Bytes quiet = adv(0xFF, {0x59, 0, 1, 2});
    for (uint32_t t = 0; t < 40000; t += 500) o.onAdv(mac(7), quiet.data(), quiet.size(), -70, t);
    for (uint32_t i = 0; i < 25; i++) { CHECK(!q.count(Threat::BleSpam)); o.onAdv(mac(6, uint8_t(i)), a.data(), a.size(), -48, 40000 + i * 100); }
    CHECK(q.count(Threat::BleSpam) == 1);
  }
  { // One address, or a few in turn, posing as many gadgets.
    Capture q, few; BleDetector o(q), f(few);
    for (uint32_t i = 0; i < 100; i++) { Bytes s = p; s[5] = uint8_t(i % 17); Bytes m = adv(0xFF, s); o.onAdv(mac(8), m.data(), m.size(), -50, 5000 + i * 200); f.onAdv(mac(9, uint8_t(i % 4)), m.data(), m.size(), -50, 5000 + i * 200); }
    CHECK(q.count(Threat::BleSpam) >= 1 && few.count(Threat::BleSpam) >= 1);
    // The battery of a real pair changes, not what it is.
    Capture real; BleDetector z(real);
    for (uint32_t i = 0; i < 100; i++) { Bytes s = p; s[8] = uint8_t(i); Bytes m = adv(0xFF, s); z.onAdv(mac(8), m.data(), m.size(), -50, 5000 + i * 200); }
    CHECK(real.ev.empty());
  }
  // Samsung TVs and phones send this all day. The second is the pairing kind.
  { Bytes tv = adv(0xFF, {0x75, 0, 0x42, 0x04, 0x01, 0x80}), buds = adv(0xFF, {0x75, 0, 0x42, 0x09, 0x81, 0x02}); CHECK(!parseAdv(tv.data(), tv.size()).popUp && parseAdv(buds.data(), buds.size()).popUp); }
  b.onClassic(mac(3), "HC-05", -70, 5000);
  b.onClassic(mac(3), "HC-05", -70, 6000);
  b.onClassic(mac(4), "Car stereo", -70, 6000);
  CHECK(c.count(Threat::Skimmer) == 1);
}

static void test_game() {
  // Someone who knows every name keeps all shields, and one who never taps loses.
  for (uint32_t seed = 1; seed < 40; seed++) {
    Game g, idle; g.start(5000, seed); idle.start(5000, seed);
    uint32_t t = 5000;
    for (; g.running() && t < 80000; t += 30) {
      g.tick(t); idle.tick(t);
      if (t % 330 < 30) for (int i = 0; i < Game::kBoxes; i++) if (g.at(i) && g.at(i)->threat) { CHECK(g.tap(i, t) == Game::Hit::Caught); break; }
    }
    CHECK(g.shields() == 3 && !g.missed() && g.score() >= 30 && t >= 64900 && t <= 65100);
    CHECK(!idle.running() && idle.shields() == 0 && idle.score() == 0 && idle.missed() && idle.missed()->threat && !Game::prize(idle.score()));
  }
  Game g; g.start(0xFFFFFF00u, 3);  // the clock wraps round
  uint32_t t = 0xFFFFFF00u;
  int box = -1;
  while (box < 0) { t += 20; g.tick(t); for (int i = 0; i < Game::kBoxes; i++) if (g.at(i) && !g.at(i)->threat) box = i; CHECK(g.running()); }
  CHECK(g.tap(box, t) == Game::Hit::Friend && g.shields() <= 2 && g.missed() && g.tap(box, t) == Game::Hit::None);
  // On hold nothing moves, however long it takes.
  int left = g.percentLeft(t), shields = g.shields();
  g.hold(t);
  for (int i = 0; i < 1000; i++) g.tick(t + uint32_t(i) * 1000);
  CHECK(g.running() && g.shields() == shields && g.percentLeft(t + 999000) == left);
  g.resume(t + 1000000); g.tick(t + 1000000);
  CHECK(g.running() && g.shields() == shields && g.percentLeft(t + 1000800) == left);
  // Points from playing come from a budget that a restart does not refill.
  Team a; CHECK(a.pick(Hero::Knight));
  int won = 0;
  for (int i = 0; i < 50; i++) won += a.play(Game::prize(99), true);
  CHECK(won == Team::kPlayMost && a.points() == uint32_t(won) && a.play(1, false) == 0);
  Team b; b.load(a.blob(), a.blobSize()); b.loadTeam(a.teamBlob(), a.teamSize());
  CHECK(b.play(5, true) == 0 && b.points() == a.points());
  b.tick(Team::kRefillMs); CHECK(b.play(5, true) == 3);
  char n[32]; Team c; c.pick(Hero::Knight); c.stageName(n, sizeof(n)); CHECK(!strcmp(n, "Baby Taro"));
  for (int h = 0; h < int(Hero::Count); h++) { Team d; if (h) d.pick(Hero(h)); for (uint32_t i = 0; i < 30; i++) for (auto w : {Team::Touch::Tap, Team::Touch::Treat, Team::Touch::HighFive}) CHECK(d.answer(w, i, false)[0] && strlen(d.answer(w, i, i & 1)) < 56); }
}

static void test_lists_and_alerts() {
  DeviceLists l; LogBook log; Journal jr; AlertCenter ac(l, log, jr);
  auto ev = [](Threat t, const Mac& m, Source s = Source::Lan) { Event e; e.threat = t; e.mac = m; e.source = s; return e; };
  ac.tick(1000);
  ac.report(ev(Threat::NewDevice, mac(1)));
  ac.report(ev(Threat::NewDevice, mac(1)));
  CHECK(ac.count() == 1 && ac.current() && ac.current()->repeats == 2);
  ac.report(ev(Threat::PortScan, mac(2)));
  CHECK(ac.current()->ev.threat == Threat::PortScan);  // red before amber
  ac.close(ac.current()->id);
  ac.report(ev(Threat::PortScan, mac(2)));
  CHECK(ac.current()->ev.threat == Threat::NewDevice);  // stays closed for a while
  ac.tick(400000);
  ac.report(ev(Threat::PortScan, mac(2)));
  CHECK(ac.current()->ev.threat == Threat::PortScan);
  l.set(mac(2), ListKind::Allow, "Mum's laptop"); ac.closeAllFor(mac(2));
  ac.tick(900000); ac.report(ev(Threat::PortScan, mac(2)));
  CHECK(ac.current()->ev.threat == Threat::NewDevice);
  l.set(kHome, ListKind::Allow, "router");
  ac.report(ev(Threat::Deauth, kHome, Source::Wifi));
  CHECK(ac.current()->ev.threat == Threat::Deauth);  // whitelisting the router must not hide attacks on it
  ac.snooze(Threat::Deauth, 3600000);
  ac.tick(1000000 + 400000); ac.report(ev(Threat::Deauth, kHome, Source::Wifi));
  CHECK(ac.current()->ev.threat == Threat::NewDevice);
  l.set(mac(5), ListKind::Block, "Bad", Warn);
  ac.sighting(mac(5), Source::Ble, -40, 0);
  Event bad = ev(Threat::Skimmer, mac(5), Source::Ble); CHECK(log.add(bad, 1400000, 0));
  ac.sighting(mac(5), Source::Ble, -40, 0); ac.sighting(mac(1), Source::Ble, -40, 0);
  CHECK(ac.current()->ev.threat != Threat::Returned);  // still here, so not back
  ac.tick(1400000 + 700000); ac.sighting(mac(5), Source::Ble, -40, 0);
  CHECK(ac.current()->ev.threat == Threat::Returned && !strcmp(ac.current()->ev.detail, "Bad"));
  CHECK(!(actionsFor(ac.current()->ev) & ActBlock));
  DeviceLists l2; CHECK(l2.load(l.blob(), l.blobSize()) && l2.size() == 3 && l2.find(mac(5)) == ListKind::Block);
  CHECK(!l2.load(l.blob(), l.blobSize() - 1));
  for (int i = 0; i < 100; i++) l.set(mac(9, uint8_t(i)), ListKind::Block, "");
  CHECK(l.size() == DeviceLists::kMax && !l.set(mac(200), ListKind::Block, ""));
  for (int i = 0; i < 60; i++) ac.report(ev(Threat::Camera, mac(10, uint8_t(i))));
  CHECK(ac.count() == AlertCenter::kHistory);
}

static void test_one_attack_one_alert() {
  DeviceLists l; LogBook log; Journal jr; AlertCenter ac(l, log, jr);
  auto ev = [](Threat t, const Mac& m, Source s = Source::Lan) { Event e; e.threat = t; e.mac = m; e.source = s; return e; };
  auto open = [&](Threat t) { int n = 0; for (int i = 0; i < ac.count(); i++) n += ac.at(i).open && ac.at(i).ev.threat == t; return n; };
  ac.tick(1000);
  for (int i = 0; i < 37; i++) ac.report(ev(Threat::DeauthNearby, mac(7, uint8_t(i)), Source::Wifi));
  CHECK(open(Threat::DeauthNearby) == 2 && jr.size() == 2 && ac.current()->repeats == 36);  // every network at once
  for (int i = 0; i < 40; i++) ac.report(ev(Threat::EvilTwin, mac(8, uint8_t(i)), Source::Wifi));
  CHECK(open(Threat::EvilTwin) == 3);
  ac.report(ev(Threat::PortScan, mac(1))); CHECK(open(Threat::PortScan) == 1);  // another kind still gets its own
  for (int i = 0; i < 60; i++) ac.report(ev(Threat::Camera, mac(10, uint8_t(i))));
  CHECK(open(Threat::EvilTwin) + open(Threat::PortScan) == 4);  // red ones are never pushed out
  int red = open(Threat::EvilTwin) + open(Threat::PortScan), all = ac.openCount();
  ac.close(ac.at(0).id); ac.clearClosed();
  CHECK(ac.openCount() == all - 1 && ac.count() == all - 1 && open(Threat::EvilTwin) + open(Threat::PortScan) == red);
  ac.report(ev(Threat::Pwnagotchi, mac(2), Source::Wifi)); CHECK(open(Threat::Pwnagotchi) == 1);
  for (int i = ac.count() - 1; i >= 0; i--) ac.close(ac.at(i).id);
  ac.clearClosed(); CHECK(ac.count() == 0 && ac.level() == AlertCenter::Level::Calm);
}

// The counters show what is near now, and clearing them must not touch what the detectors remember.
static void test_near_and_clear() {
  Capture c; BleDetector b(c); b.setTrackerMinutes(10);
  Bytes tag = {30, 0xFF, 0x4C, 0x00, 0x12, 0x19, 0x10}; tag.resize(31);
  Bytes gadget = {5, 0x09, 'J', 'B', 'L', '1'};
  auto hear = [&](int id, const Bytes& a, uint32_t t) { b.onAdv(mac(uint8_t(id)), a.data(), a.size(), -60, t, id == 2); };
  auto near = [&](uint32_t t) { int n = 0; for (int i = 0; i < BleDetector::kMax; i++) n += b.records()[i].near(t); return n; };
  hear(1, gadget, 1000); CHECK(near(1000) == 0);             // once: only passing by
  hear(1, gadget, 2000); CHECK(near(2000) == 1 && near(61000) == 1 && near(62000) == 0);
  for (uint32_t t = 1000; t < 500000; t += 5000) hear(2, tag, t);
  CHECK(near(500000) == 1 && !c.count(Threat::Tracker));
  b.hideAll(); CHECK(near(500000) == 0);
  hear(2, tag, 501000); CHECK(near(501000) == 1);
  for (uint32_t t = 505000; t < 610000; t += 5000) hear(2, tag, t);
  CHECK(c.count(Threat::Tracker) == 1);                      // ten minutes still counts from before the clearing
  b.onClassic(mac(3), "Speaker", -50, 700000); CHECK(near(700000) == 2 && near(780000) == 2 && near(795000) == 1 && near(950000) == 0);
  WifiDetector w(c); setupHome(w);
  feed(w, beacon(mac(9), "Cafe", 6, 1), 1000);
  auto nets = [&](uint32_t t) { int n = 0; for (int i = 0; i < WifiDetector::kMaxAps; i++) n += w.aps()[i].near(t); return n; };
  CHECK(nets(2000) == 1 && nets(130000) == 0); w.hideAll(); CHECK(nets(2000) == 0 && w.findAp(mac(9)));
  feed(w, beacon(mac(9), "Cafe", 6, 1), 3000); CHECK(nets(3000) == 1);
}

// What the counters say about a crowd of simulated devices.
struct Crowd {
  Capture c; BleDetector b{c}; WifiDetector w{c}; bool rep[BleDetector::kMax]; uint8_t pts[WifiDetector::kMaxAps]; bool aprep[WifiDetector::kMaxAps];
  int ble(uint32_t t, bool close = false) {
    bleRepeats(b.records(), BleDetector::kMax, t, rep);
    int n = 0;
    for (int i = 0; i < BleDetector::kMax; i++) n += b.records()[i].near(t) && !rep[i] && !(close && b.records()[i].strength.far());
    return n;
  }
  int raw(uint32_t t) { int n = 0; for (int i = 0; i < BleDetector::kMax; i++) n += b.records()[i].near(t); return n; }
  int nets(uint32_t t, bool close = false) {
    apRepeats(w.aps(), WifiDetector::kMaxAps, t, aprep, pts);
    int n = 0;
    for (int i = 0; i < WifiDetector::kMaxAps; i++) n += w.aps()[i].near(t) && !aprep[i] && !(close && w.aps()[i].strength.far());
    return n;
  }
};
static Mac swapped(int id, int turn) { Mac m = mac(uint8_t(id), uint8_t(turn)); m.b[0] = 0x40 | uint8_t(turn & 15); m.b[1] = uint8_t(id * 7); return m; }

static void test_crowd() {
  const Bytes apple = {7, 0xFF, 0x4C, 0x00, 0x10, 0x03, 0x01, 0x02}, android = {3, 0x03, 0xF3, 0xFE}, oppo = {10, 0x09, 'O', 'P', 'P', 'O', ' ', 'T', 'e', 's', 't'}, speaker = {6, 0x09, 'S', 'o', 'n', 'g', '1'};
  auto hear = [](Crowd& q, const Mac& m, const Bytes& a, int rssi, uint32_t t, bool priv = true) { q.b.onAdv(m, a.data(), a.size(), int8_t(rssi), t, priv); };
  { // Twenty phones that swap their address every few minutes, for an hour. The old way of counting is shown by raw().
    Crowd q; uint32_t rnd = 7; auto dice = [&](int n) { rnd = rnd * 1103515245u + 12345u; return int(rnd >> 16) % n; };
    int worst = 0, least = 99, swing = 0, shown = -1; Steady s;
    for (uint32_t t = 1000; t < 3600000; t += 500) {
      for (int p = 0; p < 20; p++) if (dice(3)) hear(q, swapped(p, int((t + uint32_t(p) * 17000u) / 240000u)), p % 2 ? apple : android, (p < 8 ? -60 : -90) - p % 4 * 2 + dice(9) - 4, t);
      if (t % 3000 || t < 60000) continue;
      int n = q.ble(t), close = q.ble(t, true);
      worst = std::max(worst, n); least = std::min(least, n);
      s.add(close); if (t < 90000) continue;
      if (shown >= 0) swing = std::max(swing, abs(s.value() - shown));
      shown = s.value(); CHECK(shown == 8);
    }
    printf("crowd of 20 phones: %d to %d counted, near counter %d, biggest jump %d\n", least, worst, shown, swing);
    CHECK(least >= 19 && worst <= 22 && swing == 0 && !q.c.count(Threat::BleSpam));
  }
  { // One phone with a name that sends from two made-up addresses, and later from a third.
    Crowd q; for (uint32_t t = 1000; t < 20000; t += 1000) { hear(q, swapped(1, 1), oppo, -60, t); hear(q, swapped(1, 2), oppo, -62, t); }
    CHECK(q.raw(19000) == 2 && q.ble(19000) == 1);
    for (uint32_t t = 320000; t < 340000; t += 1000) hear(q, swapped(1, 3), oppo, -60, t);
    CHECK(q.ble(339000) == 1); const BleRecord* r = q.b.find(swapped(1, 3)); CHECK(r && r->minutes() == 5);
  }
  { // Two real speakers of the same make stay two. A speaker that uses both kinds of Bluetooth is one.
    Crowd q; for (uint32_t t = 1000; t < 5000; t += 1000) { hear(q, mac(1), speaker, -60, t, false); hear(q, mac(9), speaker, -60, t, false); }
    CHECK(q.ble(5000) == 2); q.b.onClassic(mac(33), "Song1", -60, 5000); CHECK(q.raw(5000) == 3 && q.ble(5000) == 2);
    q.b.onClassic(mac(34), "Song1", -60, 5000); q.b.onClassic(mac(35), "Song1", -60, 5000); CHECK(q.ble(5000) == 3);
    Crowd z; Bytes le = {9, 0x09, 'L', 'E', '-', 'S', 'o', 'n', 'g', '1'}; hear(z, mac(1), le, -60, 1000, false); hear(z, mac(1), le, -60, 2000, false); z.b.onClassic(mac(50), "Song1", -60, 2000);
    CHECK(z.raw(2000) == 2 && z.ble(2000) == 1);
  }
  { // Tags are never put together, whatever they look like, and the detectors notice nothing.
    Crowd q; Bytes tag = {30, 0xFF, 0x4C, 0x00, 0x12, 0x19, 0x10}; tag.resize(31);
    for (uint32_t t = 1000; t < 700000; t += 5000) for (int k = 1; k < 4; k++) hear(q, swapped(k, 1), tag, -92, t);
    CHECK(q.ble(699000) == 3 && q.c.count(Threat::Tracker) == 3);
  }
  { // A site with three access points, each with three named networks and a hidden one, on two channels. And a neighbour.
    Crowd q; const char* names[] = {"Office", "Visitors", "Tools", ""};
    for (uint32_t t = 1000; t < 9000; t += 1000) {
      for (int ap = 0; ap < 3; ap++) for (int k = 0; k < 4; k++) {
        Mac m = mac(uint8_t(ap), 5, uint8_t(0x10 + k)); m.b[0] = uint8_t(k * 4 + 2); feedAt(q.w, beacon(m, names[k], uint8_t(ap % 2 ? 6 : 1), 1), t, -55 - 10 * ap);
      }
      feedAt(q.w, beacon(mac(0xF0, 9), "Neighbour", 11, 1), t, -90);
      feedAt(q.w, beacon(mac(0xF1, 40), "", 11, 1), t, -60);
    }
    CHECK(q.nets(9000) == 5 && q.nets(9000, true) == 4);
    int three = 0; for (int i = 0; i < WifiDetector::kMaxAps; i++) three += q.w.aps()[i].near(9000) && !q.aprep[i] && q.pts[i] == 3;
    CHECK(three == 3);
    feedAt(q.w, beacon(mac(0x77, 77), "Office", 1, 0), 9000, -60); CHECK(q.nets(9000) == 6);  // an open copy stands out
  }
  Strength s; CHECK(!s.far() && !s.value()); s.hear(-70); CHECK(!s.far()); for (int i = 0; i < 60; i++) s.hear(-78); CHECK(!s.far()); for (int i = 0; i < 60; i++) s.hear(-86); CHECK(s.far()); for (int i = 0; i < 60; i++) s.hear(-78); CHECK(s.far());
  Steady y; CHECK(!y.value()); y.add(3); y.add(7); CHECK(y.value() == 7); for (int v : {8, 8, 8, 30, 8, 0}) y.add(v); CHECK(y.value() == 8); y.clear(); CHECK(!y.value());
}

static void test_log_bundles() {
  Journal j; Event f; f.threat = Threat::Flipper; f.mac = mac(1); snprintf(f.name, sizeof(f.name), "Testy");
  Event c = f; c.threat = Threat::Camera; c.mac = mac(2); c.name[0] = 0; Event p; p.threat = Threat::PortScan; p.mac = mac(3);
  j.add(f, 100); j.add(c, 200); j.add(p, 300); j.add(p, 400); j.written();
  f.mac = mac(8); j.add(f, 500);  // a new address, the same name
  CHECK(j.size() == 4 && j.at(0).clock == 500 && j.at(0).times() == 2 && j.at(0).mac == mac(8) && j.at(1).clock == 400 && j.pending(0) && !j.pending(1));
  j.changed(); j.heard(Threat::Camera, mac(2), "", 600);
  CHECK(j.size() == 4 && j.at(0).threat == Threat::Camera && j.at(0).clock == 600 && j.at(0).times() == 1 && !j.pending(0) && j.pending(1) && !j.changed());
  j.heard(Threat::Camera, mac(9), "", 700); CHECK(j.size() == 4);
  // A log from version 14: one line for each visit, and nothing useful in the spare bytes.
  JournalEntry old[5]; for (int i = 0; i < 5; i++) { old[i].threat = i == 2 ? Threat::PortScan : Threat::Camera; old[i].mac = mac(i == 4 ? 6 : 5); old[i].clock = JournalEntry::kRealTime + uint32_t(i); old[i].times_ = 0x5A; old[i].check_ = 0; }
  Journal k; CHECK(k.load(old, sizeof(old)) && k.size() == 3 && k.at(0).mac == mac(6) && k.at(1).times() == 3 && k.at(1).when() == JournalEntry::kRealTime + 3 && k.at(2).threat == Threat::PortScan);
  Journal m; CHECK(m.load(k.blob(), k.blobSize()) && m.size() == 3 && m.at(1).times() == 3);
}

static void test_weeks_of_running() {
  CHECK(due(5, 5) && due(6, 5) && !due(5, 6) && due(0x90000000u, 5) && due(5, 0xFFFFFFF0u) && !due(0xFFFFFFF0u, 5));
  Capture c; WifiDetector w(c); setupHome(w);
  uint32_t day = 86400000u;
  auto net = [&](int i, uint32_t t) { char s[16]; snprintf(s, sizeof(s), "n%d", i); feed(w, beacon(mac(uint8_t(i), uint8_t(i >> 8)), s, 6, 1), t); };
  for (int i = 0; i < 20; i++) net(i, 1000);
  net(1, 200000);
  for (int i = 0; i < 80; i++) net(100 + i, 30 * day + uint32_t(i) * 20);
  CHECK(c.count(Threat::BeaconFlood) >= 1);
}

// What the owner saw: one Flipper Zero, alerts that came back after every button.
static void test_flipper_stays_quiet() {
  DeviceLists l; LogBook log; Journal jr; AlertCenter ac(l, log, jr); BleDetector b(ac);
  auto adv = [](const char* name) { Bytes a = {3, 0x02, 0x82, 0x30, uint8_t(strlen(name) + 1), 0x09}; a.insert(a.end(), name, name + strlen(name)); return a; };
  auto hear = [&](const Mac& m, const char* name, uint32_t t) { ac.tick(t, 1800000000u + t / 1000); Bytes a = adv(name); b.onAdv(m, a.data(), a.size(), -50, t); ac.sighting(m, Source::Ble, -50, 0); };
  auto waiting = [&]() { return ac.current() != nullptr; };
  hear(mac(1), "Bobbin", 1000);
  CHECK(waiting() && ac.current()->ev.threat == Threat::Flipper && !strcmp(ac.current()->ev.name, "Bobbin"));
  // Save: written down, and quiet while it stays, leaves, returns, or changes address.
  Event e = ac.current()->ev;
  l.set(e.mac, ListKind::Save, e.name, ByName); log.add(e, 1000, 1800000001u); ac.closeAllFor(e.mac);
  for (uint32_t t = 2000; t < 3000000; t += 7000) hear(mac(1), "Bobbin", t);
  CHECK(!waiting() && log.size() == 1 && log.at(0).visits == 1 && log.at(0).best == -50 && log.at(0).seen > log.at(0).first);
  hear(mac(1), "Bobbin", 5000000); CHECK(!waiting() && log.at(0).visits == 2);
  hear(mac(2), "Bobbin", 6000000); CHECK(!waiting() && log.at(0).visits == 3);
  hear(mac(3), "Someone", 6001000); CHECK(waiting());  // a different one still counts
  // Allow: the same, with nothing logged.
  e = ac.current()->ev; l.set(e.mac, ListKind::Allow, e.name, ByName); ac.closeAllFor(e.mac);
  hear(mac(4), "Someone", 9000000); hear(mac(3), "Someone", 9001000); CHECK(!waiting());
  // Both survive a restart.
  DeviceLists l2; LogBook g2; CHECK(l2.load(l.blob(), l.blobSize()) && g2.load(log.blob(), log.blobSize()));
  Journal j2; AlertCenter a2(l2, g2, j2); BleDetector b2(a2); Bytes s = adv("Someone"), u = adv("Bobbin");
  a2.tick(500, 1800000000u + 9002); b2.onAdv(mac(9), s.data(), s.size(), -50, 500); b2.onAdv(mac(1), u.data(), u.size(), -50, 500); a2.sighting(mac(1), Source::Ble, -50, 0);
  CHECK(!a2.current());
  // Saving or allowing presence never hides an attack by a saved device.
  Event scan; scan.threat = Threat::PortScan; scan.mac = mac(1); scan.source = Source::Lan; a2.report(scan);
  CHECK(a2.current() && a2.current()->ev.threat == Threat::PortScan);
  // Names only count for Flippers: another HC-05 is a different device.
  l2.set(mac(20), ListKind::Allow, "HC-05"); Event sk; sk.threat = Threat::Skimmer; sk.mac = mac(21); snprintf(sk.name, sizeof(sk.name), "HC-05");
  a2.closeAllFor(mac(1)); a2.report(sk); CHECK(a2.current() && a2.current()->ev.threat == Threat::Skimmer);
  CHECK(!g2.load(log.blob(), log.blobSize() - 1));
  Event many; for (int i = 0; i < 40; i++) { many.mac = mac(50, uint8_t(i)); g2.add(many, 1, 0); }
  CHECK(g2.size() == LogBook::kMax); g2.remove(mac(1)); CHECK(!g2.find(mac(1)) && g2.size() == LogBook::kMax - 1);
}

static void test_journal() {
  Journal j; Event e; e.threat = Threat::PortScan;
  for (int i = 0; i < 100; i++) { e.mac = mac(1, uint8_t(i)); j.add(e, uint32_t(i)); }
  CHECK(j.size() == Journal::kMax && j.at(0).clock == 99 && j.at(Journal::kMax - 1).clock == 100 - Journal::kMax);
  Journal k; CHECK(k.load(j.blob(), j.blobSize()) && k.size() == j.size() && k.at(0).mac == mac(1, 99) && !k.load(j.blob(), 5));
  // One line per alert, not one per packet, and quiet visits are written down.
  DeviceLists l; LogBook log; Journal jr; AlertCenter ac(l, log, jr);
  ac.tick(1000, 5); for (int i = 0; i < 50; i++) ac.report(e);
  CHECK(jr.size() == 1);
  l.set(mac(7), ListKind::Save, "Van"); Event s; s.mac = mac(7); s.threat = Threat::Camera; log.add(s, 1000, 5);
  ac.tick(2000, 6); ac.sighting(mac(7), Source::Wifi, -60, 6); CHECK(jr.size() == 1);
  ac.tick(1000000, 1000); ac.sighting(mac(7), Source::Wifi, -60, 6);
  CHECK(jr.size() == 2 && jr.at(0).threat == Threat::Returned && !strcmp(jr.at(0).name, "Van") && ac.count() == 1);
}

static Bytes udp(uint16_t sport, uint16_t dport, uint32_t dst, const Mac& src, Bytes body) {
  Bytes p(14 + 20 + 8); memcpy(&p[6], src.b, 6); p[12] = 8; p[14] = 0x45; p[23] = 17;
  for (int i = 0; i < 4; i++) { p[size_t(26 + i)] = uint8_t(0xC0A80132u >> (24 - 8 * i)); p[size_t(30 + i)] = uint8_t(dst >> (24 - 8 * i)); }
  p[34] = uint8_t(sport >> 8); p[35] = uint8_t(sport); p[36] = uint8_t(dport >> 8); p[37] = uint8_t(dport);
  p.insert(p.end(), body.begin(), body.end()); return p;
}
static void test_starve_and_poison() {
  const uint32_t me = 0xC0A80102u;
  Capture c; LanDetector d(c); d.setNetwork(me, 0xC0A80101u, mac(100)); d.setGatewayMac(mac(101));
  LanRecord r;
  auto ask = [&](const Mac& m) { Bytes b(240); b[0] = 1; memcpy(&b[28], m.b, 6); return udp(68, 67, 0xFFFFFFFFu, m, b); };
  for (int i = 0; i < 12; i++) { Bytes p = ask(mac(3, uint8_t(i))); CHECK(parseLan(p.data(), p.size(), me, r) && r.kind == LanRecord::DhcpAsk && r.src == mac(3, uint8_t(i))); d.onRecord(r, 1000 + uint32_t(i)); }
  CHECK(c.count(Threat::DhcpStarve) == 0);  // a dozen devices after a power cut is normal
  for (int i = 0; i < 40; i++) { Bytes p = ask(mac(4, uint8_t(i))); parseLan(p.data(), p.size(), me, r); d.onRecord(r, 2000 + uint32_t(i)); }
  CHECK(c.count(Threat::DhcpStarve) == 1);
  Bytes answer(30); answer[2] = 0x80; answer[7] = 1; Bytes p = udp(5355, 50000, me, mac(9), answer);
  CHECK(parseLan(p.data(), p.size(), me, r) && r.kind == LanRecord::NameReply);
  d.onRecord(r, 50000); CHECK(c.count(Threat::NamePoison) == 0);  // MochiGuard had not asked
  d.baitSent(60000); d.onRecord(r, 60200); d.onRecord(r, 60300); CHECK(c.count(Threat::NamePoison) == 1 && c.ev.back().mac == mac(9));
  answer[7] = 0; p = udp(5355, 50000, me, mac(9), answer); CHECK(!parseLan(p.data(), p.size(), me, r));
  p = udp(68, 67, 0xFFFFFFFFu, mac(9), Bytes(20)); p[42] = 1; CHECK(!parseLan(p.data(), p.size(), me, r));
  const uint8_t pine[6] = {0, 0x13, 0x37, 1, 2, 3};
  CHECK(attackTool(Mac(pine), "") && attackTool(mac(1), "Pineapple_A1B2") && attackTool(mac(1), "pwned") && !attackTool(mac(1), "Pineapple_Pizza") && !attackTool(mac(1), "HomeNetwork"));
}

static void test_cameras() {
  CHECK(kind(adv(0xFF, {0x53, 0x0D, 1})) == BleKind::CameraGlasses && kind(adv(0xFF, {0xC2, 0x03})) == BleKind::CameraGlasses);
  CHECK(kind(adv(0xFF, {0xAB, 0x01, 1, 2, 3})) == BleKind::MetaGear && kind(adv(0x16, {0x5F, 0xFD, 1})) == BleKind::MetaGear && kind(adv(0x03, {0x5F, 0xFD})) == BleKind::MetaGear);
  CHECK(flockBluetoothName("Penguin-1234567890") && flockBluetoothName("FS Ext Battery") && !flockBluetoothName("Penguin-books") && !flockBluetoothName("Penguin"));
  const uint8_t f[6] = {0xB4, 0x1E, 0x52, 1, 2, 3};
  CHECK(flockWifi(Mac(f), "") && flockWifi(mac(1), "Flock-A1B2C3") && flockWifi(mac(1), "FLOCK-a1b2c3"));
  CHECK(!flockWifi(mac(1), "Flock-of-seagulls") && !flockWifi(mac(1), "") && !flockWifi(mac(1), "Flock-A1B2C"));
}

static void test_text_and_time_wrap() {
  char o[8]; const uint8_t nasty[] = {'<', 0x1B, 0xFF, 'a', 'b', 'c', 'd', 'e', 'f'};
  cleanText(o, sizeof(o), nasty, sizeof(nasty)); CHECK(!strcmp(o, "<??abcd"));
  DistinctWindow<4> w; uint32_t t = 0xFFFFFF00u;  // clock rolls over after 49 days
  CHECK(w.add(1, t, 1000) == 1 && w.add(2, t + 0x180, 1000) == 2 && w.add(3, t + 5000, 1000) == 1);
}

struct HciLog : HciSink {
  int done = 0, adverts = 0, found = 0, names = 0, ends = 0;
  uint16_t op = 0; uint8_t status = 0; Mac mac; int rssi = 0; std::string text; bool ok = false, priv = false; uint32_t cls = 0;
  void onDone(uint16_t o, uint8_t s) override { done++; op = o; status = s; }
  void onAdvert(const Mac& m, bool p, int8_t r, const uint8_t* d, size_t n) override { adverts++; priv = p; mac = m; rssi = r; text.assign(reinterpret_cast<const char*>(d), n); }
  void onFound(const Mac& m, uint32_t k, int8_t r, const uint8_t* d, size_t n) override { found++; cls = k; mac = m; rssi = r; text = d ? std::string(reinterpret_cast<const char*>(d), n) : ""; }
  void onName(const Mac& m, bool good, const uint8_t* d, size_t n) override { names++; mac = m; ok = good; text.assign(reinterpret_cast<const char*>(d), n); }
  void onInquiryEnd() override { ends++; }
};

static void test_hci() {
  HciLog l;
  const Mac a((const uint8_t[6]){6, 5, 4, 3, 2, 1});
  auto feed = [&](Bytes b) { parseHci(b.data(), b.size(), l); };
  feed({4, 0x0E, 4, 1, 0x03, 0x0C, 0}); CHECK(l.done == 1 && l.op == 0x0C03 && l.status == 0);
  feed({4, 0x0F, 4, 0x0C, 1, 0x01, 0x04}); CHECK(l.done == 2 && l.op == 0x0401 && l.status == 0x0C);
  // Two advertisements in one message.
  feed({4, 0x3E, 25, 2, 2, 0, 0, 9, 9, 9, 9, 9, 9, 1, 'x', 0xC0, 3, 1, 1, 2, 3, 4, 5, 6, 2, 'h', 'i', 0xCE});
  CHECK(l.adverts == 2 && l.mac == a && l.rssi == -50 && l.text == "hi");
  feed({4, 0x3E, 14, 2, 1, 0, 0, 1, 2, 3, 4, 5, 6, 200, 'h', 'i', 0xCE}); CHECK(l.adverts == 2);  // lies about its length
  feed({4, 0x22, 15, 1, 1, 2, 3, 4, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0xC4}); CHECK(l.found == 1 && l.mac == a && l.rssi == -60 && l.text.empty());
  Bytes e = {4, 0x2F, 255, 1, 1, 2, 3, 4, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0xC4, 6, 0x09, 'H', 'C', '-', '0', '5'};
  e.resize(258); feed(e); CHECK(l.found == 2 && l.text == "HC-05");
  Bytes n = {4, 0x07, 255, 0, 1, 2, 3, 4, 5, 6, 'l', 'i', 'n', 'v', 'o', 'r'};
  n.resize(258); feed(n); CHECK(l.names == 1 && l.ok && l.mac == a && l.text == "linvor");
  feed({4, 0x01, 1, 0}); CHECK(l.ends == 1);
  HciCommand c = hciAskName(a); CHECK(c.len == 14 && c.bytes[1] == 0x19 && c.bytes[2] == 4 && c.bytes[4] == 1 && c.bytes[9] == 6);
  c = hciScanParams(true, 0x140, 0x60); CHECK(c.len == 11 && c.bytes[4] == 1 && c.bytes[5] == 0x40 && c.bytes[6] == 1 && c.bytes[7] == 0x60);
  // Noise with believable headers must not read outside the message.
  const uint8_t kinds[] = {1, 2, 0x22, 0x2F, 7, 0x0E, 0x0F, 0x3E};
  uint32_t r = 7;
  auto rnd = [&]() { r = r * 1664525u + 1013904223u; return uint8_t(r >> 24); };
  for (int i = 0; i < 200000; i++) {
    Bytes b(rnd() % 80);
    for (auto& x : b) x = rnd();
    if (b.size() > 4) { b[0] = 4; b[1] = kinds[rnd() % 8]; if (rnd() % 4) b[2] = uint8_t(b.size() - 3); if (rnd() % 2) b[3] = b[1] == 0x3E ? 2 : 1; }
    // An exact heap copy, so the memory checker sees one byte too many.

    auto* tight = new uint8_t[b.empty() ? 1 : b.size()]; if (!b.empty()) memcpy(tight, b.data(), b.size());
    parseHci(tight, b.size(), l);
    delete[] tight;
  }
  CHECK(true);
}

static void test_firmware_file() {
  CHECK(firmwareVersion() == 30);
  Bytes app(5000, 0x4D);  // full of the stamp's first letter
  app[0] = 0xE9; app[12] = app[13] = 0;
  std::string stamp = "MoonCake-firmware:30;";
  std::copy(stamp.begin(), stamp.end(), app.begin() + 3000);
  Bytes full(0x10000, 0xFF); full.insert(full.end(), app.begin(), app.end());
  for (const Bytes* file : {&app, &full}) for (size_t step : {1u, 7u, 1436u, 70000u}) {
    FirmwareReader r;
    Bytes got; bool ok = true;
    for (size_t i = 0; i < file->size() && ok; i += step) {
      const uint8_t* p; size_t n;
      ok = r.feed(file->data() + i, std::min(step, file->size() - i), p, n);
      got.insert(got.end(), p, p + n);
    }
    CHECK(ok && r.complete() && r.version() == 30 && got == app);
  }
  auto refused = [](Bytes b) { FirmwareReader r; const uint8_t* p; size_t n; return !r.feed(b.data(), b.size(), p, n) || !r.complete(); };
  Bytes other = app; other[3001] = 'x'; CHECK(refused(other));    // someone else's program
  other = app; other[12] = 9; CHECK(refused(other));              // for an ESP32-S3
  other = app; other[0] = 'P'; CHECK(refused(other));             // a photo
  other = full; other[0x10000] = 0; CHECK(refused(other));
  CHECK(refused(Bytes(100, 0xFF)));
}

static void test_clock_and_csv() {
  CHECK(localHour(0, 0) == -1 && localHour(1798554240, 0) == 14 && localHour(1798554240, 600) == 0 && localHour(1798554240, -300) == 9);
  CHECK(inHours(23, 22, 7) && inHours(6, 22, 7) && !inHours(7, 22, 7) && !inHours(12, 22, 7));
  CHECK(inHours(9, 9, 17) && !inHours(17, 9, 17) && !inHours(3, 3, 3) && !inHours(-1, 22, 7));
  JournalEntry e;
  e.clock = 1798554240; e.threat = Threat::PortScan; e.source = Source::Lan; e.mac = mac(1); e.rssi = -60;
  snprintf(e.name, sizeof(e.name), "=1+\"2\",x");
  char line[160];
  size_t n = csvLine(e, 60, line, sizeof(line));
  CHECK(std::string(line, n) == "2026-12-29 15:24:00,Red,Port scan,\"'=1+\"\"2\"\",x\",02:11:22:01:00:00,Your network,-60\r\n");
  for (uint32_t c = 1700000000; c < 4200000000u; c += 7654321) {  // against the C library
    e.clock = c; csvLine(e, 0, line, sizeof(line));
    char want[24]; time_t tt = c; strftime(want, sizeof(want), "%Y-%m-%d %H:%M:%S", gmtime(&tt));
    if (strncmp(line, want, 19)) { CHECK(!"date"); break; }
  }
  memset(e.name, '"', 20); CHECK(csvLine(e, 0, line, sizeof(line)) < sizeof(line) - 1);
  for (int i = 0; i < int(Threat::Count); i++) { e.threat = Threat(i); csvLine(e, 0, line, sizeof(line)); CHECK(line[strlen(line) - 1] == '\n'); }
  Journal j; Event ev; ev.threat = Threat::PortScan;
  for (int i = 0; i < 70; i++) j.add(ev, 1);
  auto waiting = [&] { int n = 0; for (int i = 0; i < j.size(); i++) n += j.pending(i); return n; };
  CHECK(waiting() == 60); j.written(); CHECK(!j.pending()); j.add(ev, 1); CHECK(waiting() == 1 && j.pending(0)); j.clear(); CHECK(!j.pending());
}

static void test_team() {
  Team c; uint32_t now = 1000; char name[32];
  using L = AlertCenter::Level;
  CHECK(c.stage() == 0 && c.points() == 0 && c.nextAt() == 12 && c.progress() == 0 && !c.unlocked(Extra::Radar) && c.pointsFor(Extra::Radar) == 12);
  CHECK(c.hero() == Hero::None && c.choice() == Choice::Starter && !c.tool(Skill::Wifi));
  CHECK(c.find(Find::Tracker, 1, now) && c.points() == 3 && c.mood(L::Calm, false, now) == Mood::Happy);
  for (int i = 0; i < 100; i++) CHECK(!c.find(Find::Tracker, 1, now));  // the same one again
  for (uint32_t i = 100; i < 400; i++) c.find(Find::Tracker, i * 7919, now);  // one tag changing its address
  CHECK(c.found(Find::Tracker) == 4 && c.points() == 12 && c.grew() && !c.grew() && c.stage() == 1 && !strcmp(c.why(), "Grew from 4 gadgets") && c.unlocked(Extra::Radar));
  // Attacks earn nothing by themselves. Learning about one does, and practising it later a little.
  CHECK(c.find(Find::Attack, 5, now) && c.meet(Topic::BleSpam) && c.points() == 12 && c.met(Topic::BleSpam));
  CHECK(c.learn(Topic::BleSpam) == 5 && c.points() == 17 && c.learned(Topic::BleSpam) && c.learnedCount() == 1);
  int practice = 0; for (int i = 0; i < 20; i++) practice += c.learn(Topic::BleSpam);
  CHECK(practice == 10 && c.points() == 27);
  CHECK(c.meet(Topic::Trackers) && !c.meet(Topic::Trackers) && c.points() == 30 && !c.meet(Topic::Count) && !c.learn(Topic::Count));
  c.tick(now + Team::kRefillMs + 1); CHECK(c.points() == 31);  // an hour or more on guard
  int got = 0;
  for (uint32_t i = 5000; i < 5100; i++) got += c.find(Find::Tracker, i * 31, now);
  CHECK(got == 1 && !c.choose(Power::Nova) && c.learn(Topic::BleSpam) == 2 && !c.learn(Topic::BleSpam));
  // Saved as versions 6 to 9 did, so their progress loads, and whoever is picked first takes the points.
  Team d; d.load(c.blob(), c.blobSize()); d.loadGuide(c.guideBlob(), c.guideSize());
  struct V6 { uint32_t points, seen[32]; uint16_t bits, found[8]; uint8_t left[8]; uint16_t spare; };
  CHECK(c.blobSize() == sizeof(V6));
  CHECK(d.points() == c.points() && !d.find(Find::Attack, 5, now) && d.found(Find::Tracker) == 5 && !d.grew() && d.learned(Topic::BleSpam) && d.met(Topic::Trackers));
  d.load("x", 1); CHECK(d.points() == c.points());
  V6 old; memcpy(static_cast<void*>(&old), c.blob(), sizeof(old)); old.points = 170; reinterpret_cast<uint8_t*>(&old.spare)[0] = 2;  // a version 9 Ranger
  Team v9; v9.load(&old, sizeof(old)); v9.loadGuide(c.guideBlob(), c.guideSize());
  CHECK(v9.hero() == Hero::None && v9.choice() == Choice::Starter && v9.points() == 170 && v9.unlocked(Extra::Icing));
  CHECK(v9.pick(Hero::Boba) && v9.points() == 170 && v9.stage() == 4 && v9.learned(Topic::BleSpam) && v9.choice() == Choice::Join);
  v9.nameOf(Hero::Boba, name, sizeof(name)); CHECK(!strcmp(name, "Moon Mage"));
  CHECK(c.mood(L::Attack, true, now) == Mood::Wary && c.mood(L::Calm, true, now) == Mood::Sleepy);
  CHECK(c.mood(L::Calm, false, now + 700000) == Mood::Calm && c.mood(L::Calm, false, now + 11000000) == Mood::Bored);
  // Skills: ahead in one, all equal at the end, and never fewer with age.
  for (Hero h : {Hero::Knight, Hero::Mochi, Hero::Boba}) {
    Team t; int before[3] = {0};
    CHECK(t.pick(h) && t.tool(Team::bestAt(h)) && t.points() == 0);
    for (int i = 0; i < 3; i++) CHECK(t.tool(Skill(i)) == (Skill(i) == Team::bestAt(h)));
    for (int turn = 0; turn < 3000 && t.stage() < 6; turn++) {
      for (int i = 0; i < 3; i++) { int s = t.skill(Skill(i)); CHECK(s >= before[i] && s >= 1 && s <= Team::kSkillTop && s <= t.skill(Team::bestAt(h))); before[i] = s; }
      t.tick(now += Team::kRefillMs + 1); t.learn(Topic(turn % int(Topic::Count)));
    }
    CHECK(t.stage() == 6 && t.skill(Skill::Wifi) == 5 && t.skill(Skill::Bluetooth) == 5 && t.skill(Skill::Tracking) == 5);
    for (int m = 0; m < 5; m++) for (uint32_t k = 0; k < 12; k++) CHECK(t.remark(Mood(m), k, now)[0] && strlen(t.remark(Mood(m), k, now)) <= 28);
    for (int s = 0; s < 7; s++) { t.stageName(name, sizeof(name)); CHECK(strlen(name) <= 20); }
  }
  // Double points for the hero's own subject.
  { Team t; t.pick(Hero::Mochi); CHECK(t.learn(Topic::Trackers) == 10 && t.learn(Topic::BleSpam) == 5 && t.find(Find::Camera, 9, now) && t.points() == 21); }
  // The whole journey: one hero, room for another, separate points, and all three together.
  Team j;
  auto train = [&](uint32_t upTo) { for (int k = 0; j.points() < upTo && k < 5000; k++) { j.tick(now += Team::kRefillMs + 1); j.learn(Topic(k % int(Topic::Count))); } };
  CHECK(j.pick(Hero::Knight) && !j.pick(Hero::Mochi) && !j.pick(Hero::Eclipse) && !j.fuse() && j.choice() == Choice::None);
  {
    Team q = j, was = j; j = q; train(Team::kJoinAt - 11); CHECK(j.points() < Team::kJoinAt && j.choice() == Choice::None && !j.pick(Hero::Boba));
    train(Team::kJoinAt); CHECK(j.stage() == 2 && j.choice() == Choice::Join && j.pick(Hero::Boba) && j.choice() == Choice::None && !j.pick(Hero::Mochi));
    train(Team::kJoinAt); CHECK(j.choice() == Choice::Join && j.pick(Hero::Mochi) && !j.heroesLeft() && j.choice() == Choice::None);
    j = was;
  }
  train(130); CHECK(j.stage() == 4 && j.choice() == Choice::Join && j.unlocked(Extra::Icing));
  uint32_t crumb = j.points();
  CHECK(j.pick(Hero::Mochi) && j.points() == 0 && j.stage() == 0 && j.pointsOf(Hero::Knight) == crumb && !j.pick(Hero::Boba));
  CHECK(j.unlocked(Extra::Icing) && j.tool(Skill::Wifi) && !j.learned(Topic::BleSpam) && j.learn(Topic::BleSpam) == 5);  // nothing locks again, and there is new to learn
  // Saved and loaded with everybody's points, also when only half was written.
  {
    Team k; k.load(j.blob(), j.blobSize()); k.loadGuide(j.guideBlob(), j.guideSize()); k.loadTeam(j.teamBlob(), j.teamSize());
    CHECK(k.hero() == Hero::Mochi && k.points() == 5 && k.pointsOf(Hero::Knight) == crumb && k.joined(Hero::Knight) && !k.joined(Hero::Boba));
    Team half; Team was = j; was.pick(Hero::Knight);  // the first part is of Crumb, the last still of Mochi
    half.load(was.blob(), was.blobSize()); half.loadTeam(j.teamBlob(), j.teamSize());
    CHECK(half.hero() == Hero::Mochi && half.points() == 5 && half.pointsOf(Hero::Knight) == crumb);
    half.loadTeam("x", 1); CHECK(half.points() == 5);
  }
  train(300); CHECK(j.stage() == 6 && !j.readyToFuse() && j.pick(Hero::Knight) && j.points() == crumb);
  CHECK(j.choice() == Choice::Join); train(200); CHECK(j.choice() == Choice::Power && j.choose(Power::Storm)); train(300);
  j.stageName(name, sizeof(name)); CHECK(!strcmp(name, "Eternal Storm Knight") && j.progress() == 100 && j.nextAt() == 0);
  CHECK(j.pick(Hero::Boba) && j.power() == Power::None); train(288); CHECK(!j.fuse()); train(300);
  CHECK(j.choice() == Choice::Fuse && j.fullyGrown() == 3 && j.fuse() && j.hero() == Hero::Eclipse && j.stage() == 6 && j.level() == 1);
  CHECK(!j.fuse() && j.skill(Skill::Tracking) == 5 && j.nextAt() == 200 && j.learnedCount() == int(Topic::Count));
  j.learn(Topic::BleSpam); CHECK(j.pick(Hero::Knight) && j.power() == Power::Storm && j.pick(Hero::Eclipse));
  { Team k; k.load(j.blob(), j.blobSize()); k.loadTeam(j.teamBlob(), j.teamSize()); CHECK(k.hero() == Hero::Eclipse && k.joined(Hero::Boba) && k.choice() == Choice::Power); }
  { Team t; t.pick(Hero::Knight); CHECK(t.pick(Hero::Boba, true) && !t.pick(Hero::Eclipse, true)); }  // a grown-up opened everything, but not the ending
  for (uint32_t day = 0, id = 1; day < 4000; day++) { j.tick(now += Team::kRefillMs + 1); for (int k = 0; k < 7; k++) j.find(Find(k), id++ * 104729, now); }
  CHECK(j.level() > 100 && j.found(Find::Camera) > 3000);  // memory filling up does not stop growth
  for (int i = 0; i < int(Topic::Count); i++) {
    LessonText l; CHECK(l.load(Topic(i)));
    CHECK(strlen(lesson(Topic(i)).title) <= 24 && strlen(l.question) <= 80 && l.right < 3 && strlen(l.because) <= 110);
    for (auto* p : l.part) CHECK(strlen(p) > 30 && strlen(p) <= 172);
    for (auto* a : l.answer) CHECK(strlen(a) <= 28);
  }
  for (int i = 0; i < int(Threat::Count); i++) CHECK((topicOf(Threat(i)) == Topic::Count) == (Threat(i) == Threat::Returned));
}

// Without a Save button, a device that stays or comes back must not keep raising the same alert.
static void test_no_nagging() {
  DeviceLists l; LogBook log; Journal j; AlertCenter a(l, log, j);
  auto say = [&](Threat t, uint8_t m, const char* name, uint32_t now) {
    a.tick(now, 0); Event e; e.threat = t; e.source = Source::Ble; e.mac = mac(m); snprintf(e.name, sizeof(e.name), "%s", name); a.report(e);
    const Alert* c = a.current(); if (c) a.close(c->id); return c != nullptr; };
  const uint32_t H = 3600000;
  CHECK(say(Threat::Flipper, 1, "Bobbin", 1000));
  CHECK(!say(Threat::Flipper, 1, "Bobbin", H) && j.size() == 1 && j.at(0).times() == 2 && j.at(0).clock == H / 1000 + 1);   // back after a while: logged, not shown
  CHECK(!say(Threat::Flipper, 2, "Bobbin", 2 * H));                // the same one with a new address
  CHECK(say(Threat::Flipper, 3, "Other", 2 * H));
  CHECK(!say(Threat::Flipper, 1, "Bobbin", 25 * H));               // a day counts from the last visit
  CHECK(say(Threat::Flipper, 1, "Bobbin", 50 * H));
  CHECK(say(Threat::Tracker, 9, "", 51 * H) && !say(Threat::Tracker, 9, "", 52 * H) && say(Threat::Tracker, 9, "", 58 * H));  // still serious
  CHECK(say(Threat::Deauth, 9, "", 60 * H) && say(Threat::Deauth, 9, "", 61 * H));  // attacks always alert
  AlertCenter b(l, log, j); b.recall(); b.tick(1000, 0);          // after a restart
  Event e; e.threat = Threat::Flipper; e.mac = mac(1); snprintf(e.name, sizeof(e.name), "Bobbin"); b.report(e); CHECK(!b.current());
  e.threat = Threat::Tracker; e.mac = mac(9); b.report(e); CHECK(b.current());
}

static void test_all_clear() {
  DeviceLists l; LogBook log; Journal j; AlertCenter a(l, log, j);
  using L = AlertCenter::Level;
  Event e; e.threat = Threat::Deauth; e.mac = mac(1);
  a.tick(1000, 0); a.report(e); a.allClear(); CHECK(a.level() == L::Attack && a.openCount() == 1);  // an open alert still counts
  a.close(a.current()->id); CHECK(a.level() == L::High);
  a.tick(5000, 0); a.allClear(); CHECK(a.level() == L::Calm);
  uint32_t s = a.attackSigns(); a.tick(6000, 0); a.report(e); CHECK(a.attackSigns() == s + 1);  // noticed even while the alert is quiet
  a.tick(400000, 0); a.report(e); CHECK(a.level() == L::Attack);  // and a new one raises the level again
  Event f; f.threat = Threat::Flipper; f.mac = mac(2); s = a.attackSigns(); a.report(f); CHECK(a.attackSigns() == s);
}

static void test_huntable() {
  JournalEntry e; CHECK(!e.huntable());
  e.mac = mac(1); e.source = Source::Ble; e.threat = Threat::Flipper; CHECK(e.huntable());
  e.source = Source::Lan; CHECK(e.huntable()); e.source = Source::Wifi; e.threat = Threat::Deauth; CHECK(!e.huntable());
  CHECK(cameraSsid("GP12345678") && cameraSsid("X3 ABC123.OSC") && cameraSsid("Tapo_Cam_1A2B") && !cameraSsid("GP Surgery") && !cameraSsid("MV Aurora") && !cameraSsid("OSC"));
}

static void test_late_clock() {
  DeviceLists l; LogBook log; Journal j; AlertCenter a(l, log, j);
  Event e; e.threat = Threat::Camera; e.mac = mac(1);
  a.tick(59000, 0); a.report(e);
  CHECK(j.size() == 1 && j.at(0).when() == 0 && j.at(0).clock == 60);
  Journal old; CHECK(old.load(j.blob(), j.blobSize()) && old.at(0).clock == 0);  // a restart loses it
  old.clockSet(1798554240, 500); CHECK(old.at(0).when() == 0);
  j.clockSet(1798554240, 100); CHECK(j.at(0).when() == 1798554200);
  j.clockSet(1798559999, 200); CHECK(j.at(0).when() == 1798554200);
}

static void test_level_and_theft() {
  DeviceLists l; LogBook log; Journal j; AlertCenter a(l, log, j);
  auto has = [&](Threat t) { for (int i = 0; i < a.count(); i++) if (a.at(i).ev.threat == t) return true; return false; };
  using L = AlertCenter::Level;
  a.tick(1000); CHECK(a.level() == L::Calm);
  Event cam; cam.threat = Threat::Camera; cam.mac = mac(9); a.report(cam); CHECK(a.level() == L::Raised);
  Event d; d.threat = Threat::Deauth; d.mac = mac(1); a.report(d);
  CHECK(a.level() == L::Attack && !has(Threat::WifiTheft));
  a.tick(60000);
  Event t; t.threat = Threat::EvilTwin; t.mac = mac(2); a.report(t);
  CHECK(has(Threat::WifiTheft) && a.current()->ev.mac == mac(2));
  int n = a.count(); a.report(t); a.report(d); CHECK(a.count() == n);  // said once
  a.closeAllOf(Threat::Deauth); a.closeAllOf(Threat::EvilTwin); a.closeAllOf(Threat::WifiTheft);
  CHECK(a.level() == L::High);
  a.tick(60000 + 1800001); CHECK(a.level() == L::Calm);
  a.report(t); CHECK(!has(Threat::WifiTheft) || a.current()->ev.threat != Threat::WifiTheft);  // the disconnects are long over
  AlertCenter b(l, log, j); l.set(mac(2), ListKind::Allow, "mine");
  b.tick(1000); b.report(t); b.report(d); CHECK(b.count() == 1);  // an allowed access point is no fake
}

static void test_roaming() {
  Capture c; WifiDetector w(c);
  w.setHome("Hotel", false); w.setRoaming(true); w.setLearning(true);
  MgmtFrame f;
  auto hear = [&](Bytes b, uint32_t now) { if (parseMgmt(b.data(), b.size(), -50, 6, f)) w.onFrame(f, now); };
  hear(beacon(mac(1), "Hotel", 6, 1), 1000);
  CHECK(w.trusted().has(mac(1)));
  w.setLearning(false);
  for (int i = 0; i < 6; i++) hear(beacon(mac(7), "Hotel", 1, 0), 2000 + i);
  CHECK(c.count(Threat::EvilTwin) >= 1);
  for (int i = 0; i < 8; i++) hear(mgmt(SubDeauth, Mac(kFF), mac(1), mac(1)), 3000 + i);
  CHECK(c.count(Threat::Deauth) >= 1);
  for (int i = 0; i < 8; i++) hear(mgmt(SubDeauth, Mac(kFF), mac(5), mac(5)), 4000 + i);
  CHECK(c.count(Threat::DeauthNearby) >= 1);
}

// ---- the well-known tools, as they sound on the air ----

static Mac hw(uint32_t oui, uint8_t a, uint8_t b = 0) { uint8_t m[6] = {uint8_t(oui >> 16), uint8_t(oui >> 8), uint8_t(oui), 1, a, b}; return Mac(m); }
static constexpr uint32_t kEsp = 0x246F28, kRouterA = 0x50C7BF, kRouterB = 0x3C3786;  // Espressif, TP-Link, Netgear
static Bytes with(Bytes b, const Bytes& extra) { b.insert(b.end(), extra.begin(), extra.end()); return b; }

static void test_wifi_tools() {
  auto one = [](const Bytes& b, Threat t) { Capture c; WifiDetector w(c); setupHome(w); for (int i = 0; i < 5; i++) feed(w, b, 1000 + uint32_t(i) * 100); return c.count(t) == 1 && c.ev.size() == 1; };
  // Their own hotspots and fake sign-in pages.
  CHECK(one(beacon(hw(kEsp, 1), "PORTAL", 1, 0), Threat::HackGadget));
  CHECK(one(beacon(hw(kEsp, 1), "MarauderOTA", 1, 1), Threat::HackGadget));
  for (const char* n : {"BruceNet", "GhostNet", "Nemo Free WiFi", "Evil-M5Core2", "Evil-Cardputer", "Pineapple_1A2B", "pwned"}) CHECK(one(beacon(hw(kEsp, 1), n, 1, 0), Threat::HackGadget));
  CHECK(!one(beacon(hw(kRouterA, 1), "PORTAL", 1, 0), Threat::HackGadget) && !one(beacon(hw(kEsp, 1), "PORTAL", 1, 1), Threat::HackGadget));
  // Porkchop signs its messages, whatever its name.
  CHECK(one(with(beacon(mac(5), "whatever", 6, 0), {221, 5, 0x50, 0x52, 0x4B, 1, 2}), Threat::HackGadget));
  // A Pwnagotchi introduces itself in a message of its own, from its usual address or any other.
  std::string hi = "{\"grid_version\":\"1.10.3\",\"name\":\"alpha\",\"pwnd_run\":3,\"pwnd_tot\":40}";
  Bytes grid = {222, uint8_t(hi.size())}; grid.insert(grid.end(), hi.begin(), hi.end());
  const uint8_t p[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD};
  for (const Mac& m : {Mac(p), mac(77)}) {
    Capture c; WifiDetector w(c); feed(w, with(beacon(m, "", 6, 0), grid), 1000);
    CHECK(c.count(Threat::Pwnagotchi) == 1 && c.ev.size() == 1 && c.ev[0].mac == m && w.findAp(m));  // so a fox hunt can follow it
  }
  // Marauder, Bruce, GhostESP and others: a list of made-up networks, each from a random address.
  { Capture c; WifiDetector w(c); setupHome(w);
    feed(w, beacon(kHome, "Home", 6, 1), 1000);
    for (int i = 0; i < 60; i++) feed(w, beacon(mac(uint8_t(rand()), uint8_t(rand()), uint8_t(i)), "spam" + std::to_string(i), 6, i & 1), 200000 + uint32_t(i) * 60);
    CHECK(c.count(Threat::BeaconFlood) == 1 && !c.count(Threat::EvilTwin)); }
  // Porkchop's slow knock-off: two at first, then one every quarter of a second, in both directions.
  { Capture c; WifiDetector w(c); setupHome(w); Mac phone = mac(50);
    for (int i = 0; i < 40; i++) { bool down = i & 1; Bytes d = mgmt(down ? SubDeauth : SubDisassoc, down ? phone : kHome, down ? kHome : phone, kHome); d.push_back(down ? 7 : 8); d.push_back(0); feed(w, d, 1000 + uint32_t(i) * 250); }
    CHECK(c.count(Threat::Deauth) >= 1); }
  // Evil-Cardputer's trap answers with one name after another, spending a while on each.
  { Capture c; WifiDetector w(c); int k = 0;
    for (const char* n : {"CoffeeShop", "HomeOfBob", "Airport"}) for (int i = 0; i < 100; i++) feed(w, beacon(hw(0x001A2B, 9), n, 6, 0), 1000 + uint32_t(k++) * 150);
    CHECK(c.count(Threat::Karma) == 1); }
}

static void test_fake_hotspots() {
  auto hear = [](WifiDetector& w, const Bytes& b, uint32_t from, int n) { for (int i = 0; i < n; i++) feed(w, b, from + uint32_t(i) * 100); };
  // An open copy of a neighbour's locked network, sent by a hobby chip. And it stays a row of its own.
  { Capture c; WifiDetector w(c); setupHome(w);
    hear(w, beacon(hw(kRouterA, 1), "TheSmiths", 6, 1), 1000, 5); hear(w, beacon(hw(kEsp, 2), "TheSmiths", 1, 0), 3000, 20);
    CHECK(c.count(Threat::FakeHotspot) == 1 && c.ev.size() == 1 && c.ev[0].mac == hw(kEsp, 2));
    bool rep[WifiDetector::kMaxAps]; uint8_t pts[WifiDetector::kMaxAps]; apRepeats(w.aps(), WifiDetector::kMaxAps, 6000, rep, pts);
    int shown = 0; for (int i = 0; i < WifiDetector::kMaxAps; i++) shown += w.aps()[i].used && !rep[i];
    CHECK(shown == 2); }
  // The copied network has no password either.
  { Capture c; WifiDetector w(c); hear(w, beacon(hw(kRouterA, 1), "Cafe Uno", 6, 0), 1000, 5); hear(w, beacon(hw(kEsp, 2), "Cafe Uno", 1, 0), 3000, 20); CHECK(c.count(Threat::FakeHotspot) == 1); }
  // A laptop does the copying, and turns up later.
  { Capture c; WifiDetector w(c); hear(w, beacon(hw(kRouterA, 1), "TheSmiths", 6, 1), 1000, 1800); hear(w, beacon(hw(kRouterB, 2), "TheSmiths", 1, 0), 181000, 20); CHECK(c.count(Threat::FakeHotspot) == 1); }
  // A hobby chip that calls itself free WiFi, though nothing is copied.
  { Capture c; WifiDetector w(c); hear(w, beacon(hw(kEsp, 2), "Free WiFi", 1, 0), 3000, 20); CHECK(c.count(Threat::FakeHotspot) == 1); }
  // Your own name is told as the more serious thing it is.
  { Capture c; WifiDetector w(c); setupHome(w); hear(w, beacon(kHome, "Home", 6, 1), 1000, 5); hear(w, beacon(hw(kEsp, 2), "Home", 1, 0), 3000, 20); CHECK(c.count(Threat::EvilTwin) == 1 && !c.count(Threat::FakeHotspot)); }
  // No alarm: an office with many access points of one maker, each with an open and a locked network, under one name or two.
  { Capture c; WifiDetector w(c);
    for (int t = 0; t < 400; t++) for (int i = 0; i < 12; i++) { feed(w, beacon(hw(kRouterA, uint8_t(i), 0), "Office", 6, 1), 1000 + uint32_t(t) * 1000 + uint32_t(i)); if (t > 200) feed(w, beacon(hw(kRouterA, uint8_t(i), 1), "Office", 6, 0), 1000 + uint32_t(t) * 1000 + uint32_t(i)); }
    CHECK(c.ev.empty()); }
  // No alarm: a neighbour with two different routers under one name, both locked. Two phones sharing their internet. A hobby project. A cafe.
  { Capture c; WifiDetector w(c);
    hear(w, beacon(hw(kRouterA, 1), "Upstairs", 6, 1), 1000, 5); hear(w, beacon(hw(kRouterB, 1), "Upstairs", 11, 1), 200000, 50);
    hear(w, beacon(mac(61), "AndroidAP", 6, 1), 1000, 5); hear(w, beacon(mac(62), "AndroidAP", 6, 0), 200000, 50);
    hear(w, beacon(hw(kEsp, 7), "WLED-Setup", 6, 0), 200000, 50); hear(w, beacon(hw(kRouterB, 9), "Hotel Guest WiFi", 6, 0), 200000, 50);
    CHECK(c.ev.empty()); }
}

static void test_forged_moves() {
  auto csa = [](const Mac& m, uint8_t left) { return with(beacon(m, "Home", 6, 1), {37, 3, 1, 11, left}); };
  { Capture c; WifiDetector w(c); setupHome(w); for (int i = 0; i < 60; i++) feed(w, csa(kHome, 3), 1000 + uint32_t(i) * 100); CHECK(c.count(Threat::Deauth) >= 1); }
  { Capture c; WifiDetector w(c); setupHome(w); for (int i = 0; i < 60; i++) feed(w, csa(kHome, uint8_t(60 - i)), 1000 + uint32_t(i) * 100); CHECK(c.ev.empty()); }  // a router that counts down
  { Capture c; WifiDetector w(c); setupHome(w); Bytes q = with(beacon(kHome, "Home", 6, 1), {40, 6, 1, 1, 0xFF, 0xFF, 0, 0}); for (int i = 0; i < 60; i++) feed(w, q, 1000 + uint32_t(i) * 100); CHECK(c.count(Threat::Deauth) >= 1); }
}

static Bytes join(std::initializer_list<Bytes> parts) { Bytes b; for (auto& p : parts) b.insert(b.end(), p.begin(), p.end()); return b; }
static Bytes named(const std::string& n) { return adv(0x09, Bytes(n.begin(), n.end())); }

static void test_keyboards() {
  const Bytes open = adv(0x01, {6}), hid = adv(0x03, {0x12, 0x18}), looks = adv(0x19, {0xC1, 0x03}), mouse = adv(0x19, {0xC2, 0x03});
  auto run = [](const Mac& m, const Bytes& b, int hits, int rssi = -55, bool priv = false) { Capture c; BleDetector d(c); for (int i = 0; i < hits; i++) d.onAdv(m, b.data(), b.size(), int8_t(rssi), 1000 + uint32_t(i) * 100, priv); CHECK(int(c.ev.size()) == c.count(Threat::FakeKeyboard)); return c.count(Threat::FakeKeyboard); };
  Mac flip = hw(0x80E126, 1), esp = hw(kEsp, 1);
  CHECK(run(flip, join({open, hid, looks, named("Control Tester")}), 1) == 1);      // told at the first message: once paired it is quick
  CHECK(run(flip, join({open, hid, looks, named("Control Tester")}), 20, -90) == 1);  // and from far away
  CHECK(run(esp, join({open, hid, looks, named("ESP32 Keyboard")}), 20) == 1);
  CHECK(run(mac(4), join({open, hid, looks, named("Logitech K380")}), 20, -55, true) == 1);  // whatever name it takes
  CHECK(run(esp, join({open, hid}), 20) == 1 && run(esp, join({open, hid}), 2) == 0);  // does not say what it is
  CHECK(run(esp, join({open, hid, looks}), 20, -90) == 0);                         // an ordinary one far away
  CHECK(run(esp, join({hid, looks, named("K380")}), 20) == 0);                      // calling its own computer
  CHECK(run(esp, join({open, hid, mouse, named("Mouse")}), 20) == 0);
  // From classic Bluetooth, a keyboard and one with a touch pad.
  for (uint32_t cod : {0x002540u, 0x0025C0u}) { Capture c; BleDetector d(c); d.onClassic(mac(9), "Air keys", -50, 1000, cod); CHECK(c.count(Threat::FakeKeyboard) == 1); }
  { Capture c; BleDetector d(c); Bytes b = join({open, hid, looks}); d.onAdv(flip, b.data(), b.size(), -50, 1000); CHECK(d.find(flip)->near(120000)); }  // heard once, and still there to be hunted
  // Allowed: quiet. Otherwise told again when it is back after ten minutes, but not all the time.
  DeviceLists l; LogBook log; Journal j; AlertCenter a(l, log, j); BleDetector d(a);
  Bytes k = join({open, hid, looks, named("K380")});
  auto hear = [&](uint32_t t) { a.tick(t); d.onAdv(esp, k.data(), k.size(), -50, t); };
  for (uint32_t t = 1000; t < 60000; t += 500) hear(t);
  CHECK(a.count() == 1 && a.current() && threatInfo(a.current()->ev.threat).critical && (actionsFor(a.current()->ev) & ActHunt));
  a.closeAllOf(Threat::FakeKeyboard); hear(200000); CHECK(a.count() == 1); hear(900000); CHECK(a.count() == 2);
  a.closeAllOf(Threat::FakeKeyboard); l.set(esp, ListKind::Allow, "mine"); hear(1800000); CHECK(a.openCount() == 0);
}

static void test_pairing_mode() {
  // Someone opens the Bluetooth page of a phone, and later again.
  { Capture c; BleDetector d(c); const Mac tv = mac(1), phone = mac(2), car = mac(3);
    for (uint32_t t = 20000; t < 1300000; t += 45000) {
      d.onClassic(tv, "Living room TV", -50, t, 0x08043C);
      d.onClassic(car, "Always open", -50, t, 0x240408);                     // open since before the start
      if ((t > 300000 && t < 420000) || t > 1200000) d.onClassic(phone, t % 2 ? "" : "Pixel 8", -50, t, 0x5A020C);
    }
    CHECK(c.count(Threat::PairingMode) == 2 && c.ev.size() == 2 && c.ev[0].mac == phone); }
  { Capture c; BleDetector d(c); d.onClassic(mac(1), "TV", -50, 1000, 0x08043C); for (int i = 0; i < 4; i++) d.onClassic(mac(2), "Pixel 8", -92, 400000 + uint32_t(i) * 45000, 0x5A020C); CHECK(c.ev.empty()); }  // far away
  // Headphones in pairing mode, each in its own way. And the same ones just being used.
  auto run = [](const Bytes& b, int hits, uint32_t gap = 500) { Capture c; BleDetector d(c); for (int i = 0; i < hits; i++) d.onAdv(mac(7), b.data(), b.size(), -50, 100000 + uint32_t(i) * gap, true); CHECK(int(c.ev.size()) == c.count(Threat::PairingMode)); return c.count(Threat::PairingMode); };
  Bytes apple = {0x4C, 0, 0x07, 0x19, 0x07, 0x0E, 0x20}; apple.resize(27); Bytes used = apple; used[4] = 1;
  CHECK(run(join({adv(0x01, {5}), named("Buds")}), 20) == 1 && run(adv(0x16, {0x2C, 0xFE, 1, 2, 3}), 20) == 1 && run(adv(0xFF, {6, 0, 3, 0, 0x80}), 20) == 1 && run(adv(0xFF, apple), 20) == 1);
  CHECK(run(adv(0xFF, used), 20) == 0 && run(join({adv(0x01, {6}), named("Buds")}), 50) == 0 && run(join({adv(0x01, {5}), named("Buds")}), 5, 100) == 0);
  // A flood of pop-ups is told as a flood only.
  { Capture c; BleDetector d(c); Bytes b = adv(0xFF, apple);
    for (int i = 0; i < 1200; i++) d.onAdv(mac(uint8_t(i / 3), uint8_t(i / 768)), b.data(), b.size(), -50, 100000 + uint32_t(i) * 30, true);
    CHECK(c.count(Threat::BleSpam) >= 1 && !c.count(Threat::PairingMode)); }
  // A fair full of people pairing things: one at a time, and only once each.
  { Capture c; BleDetector d(c); Bytes b = join({adv(0x01, {5}), named("Buds")});
    for (uint32_t t = 0; t < 100000; t += 1000) for (int i = 0; i < 3; i++) d.onAdv(mac(uint8_t(i), 9), b.data(), b.size(), -50, 200000 + t, true);
    CHECK(c.count(Threat::PairingMode) == 3); }
}

static void test_name_floods() {
  { Capture c; BleDetector d(c); for (int i = 0; i < 40; i++) { Bytes b = named("LOL" + std::to_string(i)); d.onAdv(mac(7), b.data(), b.size(), -50, 100000 + uint32_t(i) * 200); } CHECK(c.count(Threat::BleSpam) >= 1); }
  { Capture c; BleDetector d(c); for (int i = 0; i < 400; i++) { Bytes b = named(i % 2 ? "Speaker" : "Speaker in kitchen"); d.onAdv(mac(7), b.data(), b.size(), -50, 100000 + uint32_t(i) * 200); } CHECK(c.ev.empty()); }
  { Capture c; BleDetector d(c); Bytes one = named("Me"); d.onAdv(mac(1), one.data(), one.size(), -50, 1000);
    for (uint32_t t = 2000; t < 200000; t += 1000) d.onAdv(mac(1), one.data(), one.size(), -50, t);
    for (int i = 0; i < 60; i++) { Bytes b = named("LOL" + std::to_string(i)); d.onAdv(mac(uint8_t(i), 3), b.data(), b.size(), -50, 200000 + uint32_t(i) * 100, true); }
    CHECK(c.count(Threat::BleSpam) >= 1); }
}

static void test_attackers() {
  DeviceLists l; LogBook log; Journal j; AlertCenter a(l, log, j);
  const Alert* who[12];
  auto n = [&] { return a.attackers(who, 12); };
  auto rep = [&](Threat t, const Mac& m) { Event e; e.threat = t; e.mac = m; a.report(e); };
  a.tick(1000); CHECK(n() == 0);
  rep(Threat::Flipper, mac(1)); rep(Threat::PairingMode, mac(2)); CHECK(n() == 0);               // only around, not attacking
  rep(Threat::Deauth, mac(3)); rep(Threat::DeauthNearby, mac(4)); rep(Threat::DeauthNearby, mac(5)); CHECK(n() == 1);  // one sender, many targets
  rep(Threat::PortScan, mac(6)); rep(Threat::NetSweep, mac(6)); CHECK(n() == 2);                 // one device, two attacks
  rep(Threat::PortScan, mac(7)); CHECK(n() == 3);
  rep(Threat::EvilTwin, mac(8)); CHECK(n() == 4);                                                 // and the theft alert it adds isn't another one
  l.set(mac(7), ListKind::Allow, "mine"); CHECK(n() == 3);
  for (int t = 0; t < int(Threat::Count); t++) a.closeAllOf(Threat(t));
  a.tick(1000 + 1700000); CHECK(n() == 3);
  a.tick(1000 + 1900000); CHECK(n() == 0);
  Mac f = hw(0x80E126, 5), k = f; k.b[3]++; k.b[5] ^= 2; Mac o = k; o.b[4]++;
  CHECK(sameFlipper(f, k) && sameFlipper(k, f) && !sameFlipper(f, o) && !sameFlipper(mac(1), mac(1)));
  // A Raspberry Pi has no name of its own on the air, but its maker shows.
  Capture c; BleDetector d(c); d.onClassic(hw(0xB827EB, 1), "Keys", -50, 1000, 0x002540);
  CHECK(c.count(Threat::FakeKeyboard) == 1 && strstr(c.ev[0].detail, "Raspberry Pi posing"));
}

// ---- the animations on the card ----
struct FakeCard : Pack::Source {
  std::vector<uint8_t> d;
  bool read(uint32_t sector, void* to, int n) override {
    if ((size_t(sector) + size_t(n)) * 512 > d.size()) return false;
    memcpy(to, d.data() + sector * 512, size_t(n) * 512);
    return true;
  }
  void put(size_t at, std::vector<int> v) { for (int b : v) d[at++] = uint8_t(b); }
};
struct FakeCanvas : Stage::Canvas {
  uint16_t px[252][240] = {};
  void line(int x, int y, int n, const uint16_t* p) override { CHECK(x >= 0 && y >= 0 && n > 0 && x + n <= 240 && y < 252); for (int i = 0; i < n; i++) px[y][x + i] = p[i]; }
};
static void testStage() {
  static FakeCard card;
  card.d.assign(512 * 8, 0);
  memcpy(card.d.data(), "SNTRYPK3", 8);
  card.put(8, {1, 0, 0, 0});
  card.d[24] = 8;                                                   // sectors
  card.put(512, {7, 0, 0, 1, 2, 0, 0, 0});                          // clip 0x01000007 at sector 2
  card.put(1024, {10, 20, 4, 2, 1, 15, 1, 0, 2, 0, 0, 0, 0, 0, 0, 0});
  size_t at = 1024 + 16 + 484, start = at - 1024;
  card.put(1024 + 12, {int(start & 255), int(start >> 8), 0, 0});
  card.put(1024 + 16, {0x12, 0x34, 0x56, 0x78});
  card.put(at, {9, 0, 0, 1, 0, 0, 0});
  Pack p;
  uint8_t buf[1024];
  CHECK(p.open(card) && p.find(0x01000007) == 2 && !p.find(0x01000008) && !p.fit(3));
  Layer l(buf, 2);
  // Whatever is on a damaged card, it must never crash the sentry.
  srand(5);
  static FakeCanvas c;
  for (int round = 0; round < 3000; round++) {
    for (size_t i = at; i < at + 200; i++) card.d[i] = uint8_t(rand());
    if (round & 1) for (int i = 0; i < 12; i++) card.d[size_t(1024 + rand() % 16)] = uint8_t(rand());
    else card.put(1024, {10, 20, 4, 2, 1, 15, 1, 0, 2, 0, 0, 0, int(start & 255), int(start >> 8), 0, 0});
    if (!l.open(card, 2, rand() % 3, Tint())) continue;
    l.put(rand() % 300 - 150, rand() % 300 - 150, rand() & 1);
    Stage s;
    s.layer[0] = &l;
    for (int pic = 0; pic < 3 && l.active(); pic++) {
      s.begin();
      Stage::Step r;
      int n = 0;
      while ((r = s.step(c)) == Stage::Step::More) CHECK(++n < 2000);
      if (r == Stage::Step::Failed || !l.next(1)) break;
    }
  }
  // The small picture only sends what moved, and has to end up the same as one drawn afresh.
  struct Screen : Stage::Canvas { uint16_t px[168][160] = {}; void line(int x, int y, int n, const uint16_t* p) override { CHECK(x >= 0 && y >= 0 && x + n <= 160 && y < 168); memcpy(&px[y][x], p, size_t(n) * 2); } };
  static Screen kept, fresh;
  std::vector<int> clip = {40, 31, 8, 20, 1, 15, 2, 0, 6, 0, 0, 0, int(start & 255), int(start >> 8), 0, 0}, body;
  for (int pic = 0; pic < 6; pic++) {  // a bar that moves one pixel to the right each time, over 20 rows
    std::vector<int> rows; int second = 0; const int first = int(body.size()) + 27;
    for (int y = 0; y < 20; y++) { if (y == 16) second = first + int(rows.size()); for (int x = 0; x < 8; x++) { if (!x) rows.push_back(0x87); rows.push_back(x == pic || x == pic + 1 ? 0 : 255); } }
    int len = int(rows.size()) + 24;
    body.insert(body.end(), {len & 255, len >> 8, 0, 3, 0, first & 255, first >> 8, 0, second & 255, second >> 8, 0});
    for (int i = 0; i < 8; i++) { body.push_back(0); body.push_back(7); }
    body.insert(body.end(), rows.begin(), rows.end());
  }
  card.d.resize(at + body.size() + 2048);
  for (size_t i = 0; i < clip.size(); i++) card.d[1024 + i] = uint8_t(clip[i]);
  card.d[1040] = 0x12; card.d[1041] = 0x34;
  for (size_t i = 0; i < body.size(); i++) card.d[at + i] = uint8_t(body[i]);
  CHECK(l.open(card, 2, 0, Tint()));
  l.put(0, 0, false);
  Stage s;
  s.small = true; s.layer[0] = &l;
  for (int pic = 0; pic < 13; pic++) {
    if (pic) CHECK(l.next(1));
    s.begin();
    Stage::Step r;
    while ((r = s.step(kept)) == Stage::Step::More) {}
    CHECK(r == Stage::Step::Done);
    uint8_t buf2[1024]; Layer l2(buf2, 2); CHECK(l2.open(card, 2, 0, Tint(), pic % 6));
    Stage t; t.small = true; t.layer[0] = &l2; t.begin();
    while (t.step(fresh) == Stage::Step::More) {}
    CHECK(!memcmp(kept.px, fresh.px, sizeof(kept.px)));
  }
  int lit = 0; for (auto& row : kept.px) for (uint16_t v : row) lit += v != 0;
  CHECK(lit >= 13 && lit <= 45);
  CHECK(crc32(0, reinterpret_cast<const uint8_t*>("123456789"), 9) == 0xCBF43926u);
  Tint night{20, 22, 30, 0, 0};
  CHECK(Tint().on(0xFFFF) == 0xFFFF && night.on(0xFFFF) != 0xFFFF && night.on(0) == 0);
  card.d[0] = 'X';
  CHECK(!p.open(card));
}

static void testPet() {
  Pet p;
  CHECK(p.fresh());
  p.hatch(4);
  CHECK(!p.fresh() && !strcmp(p.name(), CAT_DOG("Yoru", "Hoshi")) && p.stage() == 0 && p.guarding() && !p.warned() && p.favourite() == 4);
  while (p.need(Need::Food) < 10 && p.feed(1) == Care::Done) {}
  CHECK(p.feed(1) == Care::Enough && p.tasted(1) && !p.tasted(2));
  p.wash(); while (p.percent(Need::Happy) < 99) p.play(0);
  // A day alone leaves it hungry for a meal, not poorly.
  Pet day = p; day.pass(1440);
  CHECK(!day.ill() && day.guarding() && day.percent(Need::Food) >= 34 && day.percent(Need::Food) < 60);
  // The clock jumping by days gives the same as living through them.
  Pet slow = p; for (int i = 0; i < 1440; i++) slow.pass(1);
  CHECK(abs(slow.percent(Need::Food) - day.percent(Need::Food)) <= 1 && abs(slow.percent(Need::Clean) - day.percent(Need::Clean)) <= 1);
  Pet week = p; week.pass(1440 * 7);
  CHECK(week.guarding());
  Pet gone = p;
  int days = 0;
  while (gone.guarding() && days < 100) { gone.pass(1440); days++; }
  CHECK(days >= 9 && days <= 21 && gone.ill() && gone.feeling() == Feeling::Cross && !gone.canTrain());
  printf("  stops guarding after %d days alone\n", days);
  // Care brings it back.
  Pet back = gone;
  back.medicine();
  int steps = 0;
  while (!back.guarding() && steps++ < 20) { back.feed(2); back.wash(); back.play(1); }
  CHECK(back.guarding() && steps < 8 && !back.ill() && back.canTrain() == (back.percent(Need::Energy) >= 12));
  gone.setAlways(true);
  CHECK(gone.guarding());
  // Sleep fills it up again, and it wakes by itself.
  Pet tired = p; while (tired.canTrain()) tired.train(true);
  CHECK(tired.level(true) > 1 && tired.level(false) == 1);
  tired.sleep(true); CHECK(tired.asleep() && tired.feed(1) == Care::Asleep);
  tired.pass(120); CHECK(!tired.asleep() && tired.percent(Need::Energy) > 90);
  CHECK(p.scanMs(false) == 20000);
  Pet best = p; for (int i = 0; i < 200; i++) best.train(false);
  CHECK(best.level(false) == Pet::kLevels && best.scanMs(false) == 2000 && best.levelPercent(false) == 100);
  // Growing up.
  Pet g = p; CHECK(!g.grew()); g.gain(60); CHECK(g.stage() >= 1 && g.grew() && !g.grew()); g.gain(2000); CHECK(g.stage() == 3 && g.nextAt() == 0 && g.growth() == 100);
  // Missions: three different ones, each rewarded once.
  Pet m = p; m.tick(0, 1800000000, false);
  CHECK(m.mission(0) != m.mission(1) && m.mission(1) != m.mission(2) && m.mission(0) != m.mission(2));
  m.justFinished();
  uint32_t before = m.xp();
  for (int i = 0; i < 3; i++) for (int k = 0; k < 5; k++) m.did(m.mission(i));
  CHECK(m.finished(0) && m.finished(1) && m.finished(2) && m.xp() == before + 20 && m.justFinished() == 2 && m.justFinished() == -1);
  m.tick(1000, 1800000000 + 86400, false); CHECK(m.streak() == 1 && !m.finished(0));
  m.tick(2000, 1800000000 + 3 * 86400, false); CHECK(m.streak() == 0);
  // Every stage gets hungry more slowly, and a kitten asks for food after a few hours.
  int asks[4];
  for (int st = 0; st < 4; st++) {
    static constexpr int kXp[] = {0, 60, 250, 900};
    Pet h; h.hatch(1); h.gain(kXp[st] - int(h.xp())); while (h.feed(0) == Care::Done) {}
    if (h.stage() != st) { CHECK(st == 0); }
    asks[st] = 0; while (h.percent(Need::Food) >= 40 && asks[st] < 5000) { h.pass(10); asks[st] += 10; }
  }
  CHECK(asks[0] >= 180 && asks[0] <= 300 && asks[1] > asks[0] && asks[2] > asks[1] && asks[3] > asks[2] && asks[3] < 1440);
  // Something broke: it sulks but guards, and playing or two hours make it better. A weekend away does not make it ill.
  Pet u = p; u.sleep(false); u.broke(3); CHECK(u.upset() && u.feeling() == Feeling::Upset && u.guarding() && u.broken() == 3);
  Pet v = u; CHECK(v.play(0) == Care::Done && !v.upset()); u.pass(119); CHECK(u.upset()); u.pass(1); CHECK(!u.upset());
  Pet away = p; away.pass(60 * 62); CHECK(!away.ill() && away.guarding());
  Fights fi; CHECK(fi.begin(6, 1000) && !fi.begin(6, 60000) && !fi.begin(2, 90000) && fi.begin(3, 400000) && !fi.begin(6, 1700000) && !fi.begin(6, 3000000) && fi.begin(6, 5000000) && !fi.begin(-1, 0) && !fi.begin(99, 0));
  // A present a day, and more for a week in a row.
  { Pet q; q.hatch(12345); q.tick(0, 1800000000, false); CHECK(q.gift() == 1 && q.gift() == 0); q.tick(1000, 1800000000 + 86400, false); CHECK(q.gift() == 2); q.tick(2000, 1800000000 + 3 * 86400, false); CHECK(q.gift() == 1); }
  for (uint32_t r = 0; r < 3000000; r += 4999) { Pet q; q.hatch(r * 977); CHECK(q.cantStand() != q.favourite() && q.cantStand() < 10 && q.favouriteToy() < 5 && Pet::traitName(q.trait())[0]); }
  // The quiz: ten right of fifteen open the next level, wrong ones come back, and nothing counts twice.
  { Pet q; q.hatch(7); int before = -1, asked = 0, ups = 0; uint32_t rr = 1;
    while (q.quizLevel() < kQuizLevels && asked < 500) {
      rr = rr * 1103515245u + 12345u;
      int k = q.quizNext(rr >> 8, before); CHECK(k != before && k / kQuizEach == q.quizLevel());
      bool good = asked % 3 != 0; ups += q.quizAnswer(k, good); before = k; asked++;
    }
    CHECK(ups == kQuizLevels && asked < 120); uint32_t xp = q.xp(); int k = q.quizNext(5, before); q.quizAnswer(0, true); q.quizAnswer(0, true); CHECK(q.xp() <= xp + 1 + 15 && k >= 0 && k < 75 && !q.quizAnswer(99, true));
    Pet z; CHECK(z.load(q.blob(), q.blobSize()) && z.quizLevel() == kQuizLevels); }
  for (int i = 0; i < kQuizLevels * kQuizEach; i++) { Question q; CHECK(q.load(i)); CHECK(strlen(q.ask) <= 62 && strlen(q.because) <= 130 && strcmp(q.answer[1], q.answer[2])); for (auto* x : q.answer) CHECK(strlen(x) >= 1 && strlen(x) <= 27); }
  // One fight a day teaches it something.
  uint32_t x = m.xp(); m.fought(1800000000 + 3 * 86400); m.fought(1800000000 + 3 * 86400 + 50); CHECK(m.xp() == x + 4 && m.fights() == 2);
  CHECK(m.meet(77) && !m.meet(77) && m.friends() == 1);
  // Saved and loaded.
  Pet l; CHECK(l.load(m.blob(), m.blobSize()) && l.xp() == m.xp() && !l.load(m.blob(), 3));
  std::vector<uint8_t> junk(m.blobSize(), 0xFF); junk[0] = 1;
  for (size_t i = 6; i < 12; i++) junk[i] = 1;
  CHECK(l.load(junk.data(), junk.size()) && l.name() && l.level(true) == Pet::kLevels && l.scanMs(true) == 2000);
  l.tick(5, 0, true); l.missionText(l.mission(0));
}

static void testFun() {
  CHECK(against(Move::Wall, Move::Bug) == 1 && against(Move::Bug, Move::Trick) == 1 && against(Move::Trick, Move::Wall) == 1 && against(Move::Bug, Move::Wall) == -1 && !against(Move::Bug, Move::Bug) && against(Move::None, Move::Bug) == -1);
  int won = 0, rounds = 0;
  for (uint32_t seed = 1; seed < 400; seed++) {
    Duel d; d.start(seed * 77777);
    int n = 0;
    while (!d.over()) { Move h = d.hint(), m = Move((int(h) + 2) % 3); CHECK(against(m, h) == 1); d.play(m); CHECK(++n < 60); }
    won += d.other() == 0; rounds += n;
  }
  CHECK(won > 250 && won < 399);  // watching pays, but not always
  printf("  battle: %d of 399 won by trusting the hint, %d rounds each\n", won, rounds / 399);
  CopyCat c; c.start(9);
  int seen[4] = {0};
  for (int i = 0; i < 40; i++) seen[c.move(i)]++;
  for (int n : seen) CHECK(n > 2);
  CHECK(c.length() == 1 && c.press(c.move(0)) == 2); c.more(); CHECK(c.press(c.move(0)) == 1 && c.press((c.move(1) + 1) % 4) == 0);
  // Whatever was chosen, and whatever it grows into, the cat wears something that is drawn in its size.
  for (int st = 0; st < Pet::kStages; st++) for (int f = 0; f < 256; f++) for (int t = 0; t < cast::kThemes; t++) {
    const int w = fitForStage(f, st, t);
    if (!fitsStage(w, st) || (f > 0 && w == 0)) CHECK(false);
    if (f < cast::kFits && fitsStage(f, st) && w != f) CHECK(false);
  }
  for (int c = cast::kCollarAt; c < cast::kCollarAt + cast::kCollars; c++) for (int st = 0; st < Pet::kStages; st++) CHECK(isCollar(c) == CAT_DOG(false, true) && fitForStage(c, st, 0) == CAT_DOG(fitForStage(255, st, 0), c));
  CHECK(!isCollar(cast::kFits - 1) && !isCollar(cast::kCollarAt + cast::kCollars) && !isCollar(255));
  CHECK(!strcmp(petName(0, false), "Yoru") && !strcmp(petName(0, true), "Hoshi") && !strcmp(petName(1, true), petName(1, false)) && !strcmp(petName(-3, false), "Yoru"));
  for (const DogName& d : kDogNames) CHECK(d.at < kNameCount && strcmp(kNames[d.at], d.name));
  for (int i = 0; i < kNameCount; i++) for (int k = 0; k < i; k++) if (!strcmp(petName(i, true), petName(k, true))) CHECK(false);
  CHECK(fitsStage(fitForStage(255, 0, 3), 0) && cast::kFitStage[fitForStage(255, 0, 3)] == 1 && cast::kFitStage[fitForStage(255, 3, 3)] == 8);
  CHECK(!fitsStage(-1, 0) && !fitsStage(cast::kFits, 2) && !fitsStage(2, 0) && fitsStage(2, 2) && fitsStage(2, 3));
  for (int m = 0; m <= 12; m++) for (int h = -1; h < 24; h++) CHECK(seasonTheme(m, 15, h) >= 0 && seasonTheme(m, 15, h) < cast::kThemes);
  CHECK(!strcmp(cast::kTheme[seasonTheme(12, 31, 9)].name, "New Year") && !strcmp(cast::kTheme[seasonTheme(12, 24, 9)].name, "Christmas") && !strcmp(cast::kTheme[seasonTheme(7, 4, 12)].name, "Caribbean"));
  int d; CHECK(localMonth(1798675200, 0, d) == 12 && d == 31 && localMonth(1798675200, 1440, d) == 1 && d == 1 && !localMonth(0, 0, d));
}

// Boards in one room, each hearing the others five times a second, with some of it lost.
struct Room {
  std::vector<PlayDate> p;
  uint32_t now = 1000;
  int loss = 30;
  std::vector<bool> yes;
  int8_t rssi[6][6];
  explicit Room(int n) : p(size_t(n)), yes(size_t(n), true) { for (int i = 0; i < n; i++) p[size_t(i)].setMe(uint16_t(100 + i * 7), uint8_t(i), 0, 1, 2); for (auto& r : rssi) for (auto& v : r) v = -60; }
  void step() {
    now += 200;
    for (size_t i = 0; i < p.size(); i++) { uint8_t b[PlayDate::kBytes]; p[i].say(b); for (size_t k = 0; k < p.size(); k++) if (k != i && rand() % 100 >= loss) p[k].hear(b, sizeof(b), rssi[i][k], now); }
    for (auto& q : p) q.tick(now, uint32_t(rand()));
  }
  void run(uint32_t ms, bool answer = true) {
    for (uint32_t end = now + ms; now < end;) {
      step();
      if (answer) for (size_t i = 0; i < p.size(); i++) { uint16_t who; if (p[i].ask(who) != PlayDate::Ask::None && rand() % 6 == 0) p[i].answer(yes[i], now); }
    }
  }
};
static void testPlayDate() {
  { PlayDate dog, cat; uint8_t b[PlayDate::kBytes];  // the kind of animal travels along and changes nothing else
    dog.setMe(9, 1, 2, 3, 3, PlayDate::kDog); dog.open(1); dog.say(b); cat.setMe(5, 0, 0, 1, 0); cat.hear(b, sizeof(b), -50, 1);
    CHECK(cat.find(9) && cat.find(9)->kind == PlayDate::kDog && cat.find(9)->stage == 3 && cat.find(9)->open && !cat.find(9)->full);
    cat.say(b); CHECK(b[2] == 1 && !(b[8] & 0xF0) && b[5] == PlayDate::kNameless && !b[6]); }
  { Room r(2);  // the code for the list of friends only goes to those it is together with, and never through a closed door
    uint8_t b[PlayDate::kBytes];
    r.p[0].setCode(0xA1B2C3D4); r.p[1].setCode(77);
    r.p[0].say(b); CHECK(!(b[8] & 64));
    r.p[0].open(r.now); r.p[0].say(b); CHECK(!(b[8] & 64) && b[5] == 0);
    r.run(20000); CHECK(r.p[1].friends() == 1 && r.p[1].mate(0)->code == 0xA1B2C3D4 && r.p[0].mate(0)->code == 77);
    r.p[1].propose(Date::Race, r.now, 5, 4321); r.run(9000);
    CHECK(r.p[0].state() == PlayDate::State::On && r.p[0].target() == 4321 && r.p[0].mate(0)->code == 77);
    r.p[0].say(b); CHECK(!(b[8] & 64)); }
  { Pals l; Pal p; l.setMine(5); p.code = 5; CHECK(!l.meet(p, 1, false));  // itself
    for (int i = 0; i < 20; i++) { p.code = uint32_t(100 + i); CHECK(l.meet(p, uint16_t(i + 1), false)); if (i == 2) l.setFriend(102, true); }
    CHECK(l.size() == Pals::kMax && l.at(0)->code == 119 && l.find(102) && !l.find(101));
    p.code = 102; l.played(102); CHECK(l.meet(p, 0, false) && l.at(0)->code == 102 && l.at(0)->dates == 2 && l.at(0)->games == 1 && l.at(0)->friends && l.at(0)->day == 3);
    l.meet(p, 9, true); CHECK(l.at(0)->dates == 2 && l.at(0)->day == 9);
    for (int i = 0; i < l.size(); i++) l.setFriend(l.at(i)->code, true);
    p.code = 500; CHECK(!l.meet(p, 9, false));
    Pals m; CHECK(m.load(l.blob(), Pals::blobSize()) && m.size() == Pals::kMax && !m.load(l.blob(), 9));
    m.remove(102); CHECK(m.size() == Pals::kMax - 1 && !m.find(102) && m.at(0)->code == l.at(1)->code); m.remove(1); }
  using A = PlayDate::Ask; using S = PlayDate::State;
  uint16_t who = 0;
  { Room r(2);  // a Sentry nearby that isn't at the den bothers nobody
    r.run(3000, false); CHECK(r.p[0].ask(who) == A::None);
    r.p[0].open(r.now); r.run(3000, false); CHECK(r.p[1].ask(who) == A::Play && who == 100 && r.p[0].ask(who) == A::None);
    r.p[1].answer(false, r.now); r.run(5000, false); CHECK(r.p[1].ask(who) == A::None && !r.p[1].friends()); }
  for (int seed = 0; seed < 40; seed++) {
    srand(unsigned(seed));
    int n = 2 + seed % 3;
    Room r(n);
    for (auto& q : r.p) { q.open(r.now); r.run(3000); }
    r.run(20000);
    for (auto& q : r.p) CHECK(q.friends() == n - 1);
    // A battle: everybody ends with the same winner.
    r.p[0].propose(Date::Battle, r.now, uint32_t(rand()));
    for (int i = 0; i < 1500 && r.p[0].state() != S::Over; i++) { r.run(200); for (auto& q : r.p) if (!q.moved() && !q.showing() && rand() % 5 == 0) q.move(rand() % 3); }
    r.run(4000);
    for (auto& q : r.p) CHECK(q.winner() == r.p[0].winner() && q.winner());
    r.run(12000);
    for (auto& q : r.p) CHECK(q.state() == S::None && q.friends() == n - 1);
    // The same bugs for everybody.
    r.p[size_t(n - 1)].propose(Date::BugHunt, r.now, uint32_t(rand())); r.run(12000);
    for (auto& q : r.p) CHECK(q.state() == S::On && q.seed() == r.p[0].seed());
    for (int i = 0; i < n; i++) { r.p[size_t(i)].finished(10 + i); r.run(1000); }
    r.run(1500);
    for (auto& q : r.p) CHECK(q.winner() == r.p[size_t(n - 1)].me().id);
    r.run(12000);
    // Hide and seek, twice: somebody else hides the second time.
    uint16_t before = 0;
    for (int k = 0; k < 2; k++) {
      r.p[size_t(k % n)].propose(Date::Hide, r.now, uint32_t(rand())); r.run(10000);
      int hiders = 0; for (auto& q : r.p) { CHECK(q.state() == S::On); hiders += q.hider(); }
      CHECK(hiders == 1 && r.p[0].target() != before); before = r.p[0].target();
      r.run(PlayDate::kHideMs + 3000);
      size_t finder = 0; while (r.p[finder].hider()) finder++;
      r.p[finder].reached(r.now); r.run(4000);
      for (auto& q : r.p) CHECK(q.state() == S::Over && q.winner() == r.p[finder].me().id);
      r.run(12000);
    }
    // One says no to a game, the others play without it.
    if (n > 2) {
      r.yes[2] = false; r.p[0].propose(Date::Race, r.now, uint32_t(rand()), 4242); r.run(12000);
      CHECK(r.p[0].state() == S::On && r.p[1].state() == S::On && r.p[1].target() == 4242 && r.p[2].state() == S::None && r.p[0].players() == n - 1);
      r.yes[2] = true; r.p[1].reached(r.now); r.run(4000); CHECK(r.p[0].winner() == r.p[1].me().id); r.run(12000);
    }
    // Leaving is noticed, by saying so or by going quiet.
    r.p[0].close(); r.run(5000, false); for (int i = 1; i < n; i++) CHECK(r.p[size_t(i)].friends() == n - 2);
  }
  { srand(3); Room r(5); r.yes[4] = false;  // a fifth finds the den full, and gets a turn when the one that played longest agrees
    for (int i = 0; i < 4; i++) { r.p[size_t(i)].open(r.now); r.run(20000); }
    for (int i = 0; i < 4; i++) CHECK(r.p[size_t(i)].friends() == 3);
    r.run(130000);
    r.yes[4] = true; r.p[4].open(r.now); r.run(8000, false);
    CHECK(!r.p[4].friends() && r.p[4].find(100)->full && r.p[4].ask(who) == A::None);
    r.p[4].wantSwap(100); r.run(4000, false);
    int asked = 0, whom = -1; for (int i = 0; i < 4; i++) if (r.p[size_t(i)].ask(who) == A::Swap) { asked++; whom = i; CHECK(who == r.p[4].me().id); }
    CHECK(asked == 1);
    if (whom >= 0) { r.p[size_t(whom)].answer(true, r.now); r.yes[size_t(whom)] = false; }
    r.run(40000);
    CHECK(r.p[4].friends() == 3 && whom >= 0 && !r.p[size_t(whom)].isOpen()); }
  // Nonsense from strangers does no harm.
  srand(8); PlayDate q; q.setMe(5, 0, 0, 1, 0); q.open(0);
  for (uint32_t i = 0; i < 60000; i++) { uint8_t b[PlayDate::kBytes]; for (auto& v : b) v = uint8_t(rand()); b[0] = 'M'; b[1] = 'S'; b[2] = 1; if (i % 3) { b[3] = uint8_t(i % 4 + 9); b[4] = 0; b[9] = 5; b[10] = 0; } q.hear(b, sizeof(b), -50, i * 40); q.tick(i * 40, i); if (rand() % 9 == 0) q.answer(rand() & 1, i * 40); if (rand() % 50 == 0) q.propose(Date(1 + rand() % 4), i * 40, uint32_t(rand())); q.move(rand() % 4); }
  CHECK(!q.hear(reinterpret_cast<const uint8_t*>("MS"), 2, 0, 0));
}

// A pretend network: what is asked of whom, and when.
struct Doors : NetCheck::Wire {
  std::vector<std::pair<uint32_t, uint16_t>> tries; std::vector<uint32_t> at; std::vector<std::pair<uint32_t, uint32_t>> asks;
  uint32_t now = 0; int live = 0, most = 0; bool room = true;
  int knock(uint32_t ip, uint16_t p) override { tries.push_back({ip, p}); at.push_back(now); most = std::max(most, ++live); return int(tries.size()) - 1; }
  NetCheck::Answer answer(int h) override { auto t = tries[size_t(h)]; if ((t.first & 255) == 9) return NetCheck::Waiting; return t.second == 23 || t.second == 80 ? NetCheck::Open : NetCheck::Shut; }
  void hangUp(int) override { live--; }
  void ask(uint32_t ip) override { asks.push_back({now, ip}); }
  bool roomy() override { return room; }
};
static void test_netcheck() {
  static LanHost h[LanDetector::kMaxHosts];
  const uint32_t net = 0xC0A80100;
  auto host = [&](int i, uint8_t a, uint8_t b, uint8_t c, uint32_t ip) { h[i] = LanHost(); h[i].used = true; uint8_t m[6] = {a, b, c, 1, 2, uint8_t(i)}; h[i].mac = Mac(m); h[i].ip = net + ip; };
  host(0, 0x3C, 0x84, 0x6A, 1); host(1, 0x24, 0x0A, 0xC4, 5); host(2, 0xDA, 1, 2, 9);
  CHECK(brandOf(h[1].mac) && !strncmp(brandOf(h[1].mac), "ESP32", 5));
  // Also when the clock starts again in the middle.
  Doors w; NetCheck n; uint32_t from = 0xFFFFFFFFu - 60000;
  n.start(h, net + 1, net + 254, from);
  uint32_t t = 0;
  for (; n.running() && t < 1300000; t += 20) { w.now = from + t; n.tick(w, h, net + 77, w.now); }
  CHECK(n.ended() && !n.ended() && t < 400000 && w.live == 0 && w.most <= 3);
  CHECK(w.tries.size() == size_t(3 * kPorts) && w.asks.size() == 254 - 4);  // not itself, nor those it knows
  CHECK(h[0].answered && __builtin_popcount(h[0].open) == 2 && port(worstPort(h[0])).number == 23 && !h[2].answered && !h[2].open && h[2].checked == (1 << kPorts) - 1 && worstPort(h[2]) < 0);
  int slow = 0;
  for (size_t i = 0; i < w.tries.size(); i++) if (w.tries[i].first == net + 5) { int k = 0; for (size_t j = i; j < w.tries.size() && w.at[j] - w.at[i] < 60000; j++) k += w.tries[j].first == net + 5; slow = std::max(slow, k); }
  CHECK(slow == 4);  // another Sentry never sees a port scan in it
  size_t wide = 0;
  for (size_t i = 0; i < w.asks.size(); i++) { size_t j = i; while (j < w.asks.size() && w.asks[j].first - w.asks[i].first < 10000) j++; wide = std::max(wide, j - i); }
  CHECK(wide < 14);
  // One device only, and the others keep what is known.
  Doors v; n.one(h, h[0].mac, 5000);
  CHECK(n.on(h[0].mac) && !n.on(h[1].mac) && !h[0].checked && h[1].checked);
  for (t = 5000; n.running() && t < 60000; t += 20) { v.now = t; n.tick(v, h, net + 77, t); }
  CHECK(n.ended() && t < 12000 && v.tries.size() == size_t(kPorts) && v.asks.empty());
  // No memory: it waits. No WiFi: it stops. Stopping leaves nothing open.
  Doors x; x.room = false; n.start(h, net + 1, net + 254, 0);
  for (t = 0; t < 5000; t += 20) n.tick(x, h, net + 77, t);
  CHECK(n.running() && x.tries.empty() && x.asks.empty());
  x.room = true; for (; t < 9000; t += 20) n.tick(x, h, net + 77, t);
  CHECK(!x.tries.empty()); n.tick(x, h, 0, t); CHECK(!n.running() && !n.ended() && x.live == 0);
  // What a device is.
  bool sure; auto is = [&](const LanHost& d, const char* k, bool s) { return !strcmp(lanType(d, false, sure), k) && sure == s; };
  LanHost d; CHECK(is(d, "Unknown", false) && !strcmp(lanType(d, true, sure), "Router"));
  d.mac = h[2].mac; CHECK(is(d, "Phone or laptop", false));
  strcpy(d.name, "Sams-iPhone"); CHECK(is(d, "iPhone", false));
  d.name[0] = 0; d.open = 1 << (kPorts - 1); CHECK(is(d, "iPhone or iPad", true));
  char text[330]; h[0].fresh = true; reportText(h[0], false, 120000, text, sizeof(text));
  CHECK(strstr(text, "New device.") && strstr(text, "IP 192.168.1.1.") && strstr(text, "23 Telnet, 80 Web page"));
  h[0].open = 0xFFFF; char tiny[40]; reportText(h[0], false, 0, tiny, sizeof(tiny)); CHECK(strlen(tiny) == 39);
  for (int i = 0; i < kPorts; i++) { CHECK(strlen(port(i).text) < 260 && strlen(port(i).name) < 20); if (i) CHECK(port(i).risk <= port(i - 1).risk); }
  Event e; e.threat = Threat::NewDevice; e.source = Source::Lan; e.mac = h[0].mac; CHECK(actionsFor(e) & ActDetails && !(actionsFor(e) & ActLearn));
}

static void test_roadside() {
  CHECK(flockWifi(Mac(), "Flock") && !flockWifi(Mac(), "Flock of sheep"));
  const uint8_t pack[] = {4, 0xFF, 0xC8, 0x09, 1}, named[] = {4, 0xFF, 0xC8, 0x09, 1, 11, 9, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0'}, axon[] = {5, 0xFF, 0x4D, 0x03, 1, 2};
  CHECK(parseAdv(pack, sizeof(pack)).kind == BleKind::Other && parseAdv(named, sizeof(named)).kind == BleKind::FlockGear);
  Capture sink; BleDetector d(sink); d.onAdv(Mac(axon), axon, sizeof(axon), -50, 1000, false); CHECK(!sink.count(Threat::Camera));
}

// The levels come from a film of a hunt on a real board: -70 to -74 with the Flipper at 2 feet, -46 to -52 right beside it.
static void test_places() {
  Places p; Net a[] = {{1, -50}, {2, -60}, {3, -70}, {4, -80}, {5, -85}, {6, -88}, {7, -90}}, b[] = {{1, -55}, {2, -66}, {3, -62}, {4, -84}, {5, -80}};
  Net half[] = {{1, -75}, {2, -80}, {3, -88}, {9, -55}}, other[] = {{11, -50}, {12, -60}, {13, -70}};
  CHECK(p.match(mac(1), a, 7) == -1 && p.wants(mac(1), -73, 1000));
  p.hear(mac(1), -73, 1000, a, 1); CHECK(!p.knows(mac(1)));  // one network says too little
  p.hear(mac(1), -73, 1000, a, 7); CHECK(p.knows(mac(1)) && p.changed() && !p.changed());
  CHECK(p.match(mac(1), a, 7) == 100 && p.match(mac(1), b, 5) >= 70 && p.match(mac(1), other, 3) == 0 && p.match(mac(1), a, 0) == -1);
  int m = p.match(mac(1), half, 4); CHECK(m > 10 && m < 45);
  // At the same place only a stronger signal counts, elsewhere every one does.
  CHECK(!p.wants(mac(1), -72, 30000) && p.wants(mac(1), -60, 30000) && p.wants(mac(1), -80, 62000));
  p.hear(mac(1), -80, 62000, b, 5); CHECK(!p.changed() && !p.wants(mac(1), -80, 63000));
  p.hear(mac(1), -80, 130000, other, 3); CHECK(p.changed() && p.match(mac(1), other, 3) == 100);
  p.moved(mac(1), mac(2)); CHECK(!p.knows(mac(1)) && p.knows(mac(2)));
  for (int i = 10; i < 19; i++) p.hear(mac(i), -70, 200000, a, 7);
  CHECK(p.knows(mac(2))); p.hear(mac(30), -70, 200000, a, 7); CHECK(!p.knows(mac(2)) && p.knows(mac(10)) && p.knows(mac(30)));  // the oldest goes
  Places q; CHECK(!q.load(p.blob(), 10) && q.load(p.blob(), Places::blobSize()) && q.knows(mac(30)) && q.wants(mac(30), -90, 5));
  q.hear(mac(31), -70, 9, a, 7); CHECK(!q.knows(mac(10)) && q.knows(mac(31)));
  p.clear(); CHECK(!p.knows(mac(30)));
}

// Tags as studies describe them: a message every 2 to 5 seconds, a new address every 15 minutes.
static void test_tags_that_move() {
  auto samsung = [](int state, int id, int age) { Bytes d = {0x5A, 0xFD, uint8_t(0x10 | state), uint8_t(age), 1, 2}; for (int i = 0; i < 8; i++) d.push_back(uint8_t(id + i)); d.resize(22); return adv(0x16, d); };
  { Capture c; BleDetector b(c); Mac from, to; int moves = 0;
    for (uint32_t t = 0; t < 3600000; t += 2000) {  // no pause at all between the addresses, and as strong
      Bytes a = samsung(2, int(t / 900000) * 20, int(t / 900000)); b.onAdv(mac(1 + int(t / 900000)), a.data(), a.size(), int8_t(-60 - (t / 2000) % 4), t); moves += b.moved(from, to); }
    CHECK(moves == 3 && c.count(Threat::TrackerFound) == 1 && c.count(Threat::Tracker) == 1); }
  { Capture c; BleDetector b(c); Mac from, to; Bytes a = samsung(3, 50, 1), a2 = samsung(3, 50, 2), o = samsung(3, 90, 2);  // lost for a day: its number stays
    for (uint32_t t = 0; t < 60000; t += 2000) { b.onAdv(mac(1), a.data(), a.size(), -60, t); b.onAdv(mac(3), o.data(), o.size(), -60, t + 500); }
    b.onAdv(mac(2), a2.data(), a2.size(), -85, 60000); CHECK(b.moved(from, to) && from == mac(1) && to == mac(2) && b.find(mac(3))); }
  { Capture c; BleDetector b(c); Bytes a = samsung(2, 1, 1), o = samsung(2, 90, 1);  // two tags in one place are two
    for (uint32_t t = 0; t < 60000; t += 2000) { b.onAdv(mac(1), a.data(), a.size(), -60, t); if (t > 20000) b.onAdv(mac(2), o.data(), o.size(), -61, t + 700); }
    Mac from, to; CHECK(!b.moved(from, to) && c.count(Threat::TrackerFound) == 2); }
  { Capture c; BleDetector b(c); Bytes a = samsung(2, 1, 1), o = samsung(2, 90, 1); Mac to;  // the hunted one went quiet, and two are new
    b.onAdv(mac(1), a.data(), a.size(), -50, 1000); b.onAdv(mac(2), a.data(), a.size(), -52, 9000); b.onAdv(mac(3), o.data(), o.size(), -85, 9000);
    CHECK(!b.successor(mac(1), BleKind::SmartTag, 1000, 9500, to) && b.successor(mac(1), BleKind::SmartTag, 1000, 9500, to, -50) && to == mac(2)); }
}

static void test_phone_hunt() {
  Capture c; BleDetector b(c); Mac to; Bytes a = adv(0xFF, {0x4C, 0, 0x10, 5, 1, 2, 3, 4, 5});
  auto ph = [](int i) { Mac m = mac(i); m.b[0] = 0x4A; return m; };
  for (uint32_t t = 0; t < 30000; t += 1000) { b.onAdv(ph(1), a.data(), a.size(), -60, t, true); b.onAdv(ph(9), a.data(), a.size(), -62, t, true); }
  for (uint32_t t = 30000; t < 40000; t += 1000) { b.onAdv(ph(2), a.data(), a.size(), -61, t, true); b.onAdv(ph(9), a.data(), a.size(), -62, t, true); }
  CHECK(b.successor(ph(1), BleKind::Other, 29000, 40000, to) && to == ph(2));
  for (uint32_t t = 40000; t < 44000; t += 1000) { b.onAdv(ph(3), a.data(), a.size(), -61, t, true); b.onAdv(ph(2), a.data(), a.size(), -61, t, true); }
  CHECK(!b.successor(ph(1), BleKind::Other, 29000, 44000, to));  // two candidates
}

static void test_slow_tags() {
  static uint32_t n = 99; auto rnd = [&](int k) { n = n * 1103515245u + 12345u; return int(n >> 16) % k; };
  for (int each : {2000, 4000, 5000}) {
    Warmth w; w.start(loudness(BleKind::FindMyAway)); uint32_t t = 1000; int flips = 0, late = 0;
    auto go = [&](int level, int secs) { for (uint32_t end = t + uint32_t(secs) * 1000; t < end; t += uint32_t(each)) { if (!rnd(8)) continue; int was = w.step(); w.hear(int8_t(level - rnd(9)), t); if (!rnd(2)) w.hear(int8_t(level - rnd(9)), t + 1); flips += was != w.step(); } };
    go(-66, 20); CHECK(w.step() == Warmth::Hot); flips = 0; go(-66, 900); CHECK(w.step() == Warmth::Hot && flips <= 6);
    go(-85, 25); CHECK(w.step() <= Warmth::VeryWarm && w.spot() < 0 && w.trend() <= 0);
    while (w.step() < Warmth::OnIt && late++ < 6) go(-44, each / 1000);  // beside it: told within a few messages
    CHECK(w.step() == Warmth::OnIt && late <= 4 && w.spot() == 1);
  }
  // Much louder than thought: once it was held against the board, the steps fit it.
  Warmth w; w.start(3); uint32_t t = 0; for (int i = 0; i < 10; i++) w.hear(-25, t += 2000);
  CHECK(w.step() == Warmth::OnIt); for (int i = 0; i < 6; i++) w.hear(-50, t += 2000); CHECK(w.step() == Warmth::Hot || w.step() == Warmth::VeryHot);
}

static void test_warmth() {
  auto play = [](Warmth& w, int level, int secs, uint32_t& t, int& changes, int each = 300) {
    static uint32_t n = 7;
    for (uint32_t end = t + uint32_t(secs) * 1000; t < end; t += uint32_t(each)) { n = n * 1103515245u + 12345u; int was = w.step(); w.hear(int8_t(level - int(n >> 20) % 9), t); changes += w.step() != was; }
  };
  for (int each : {100, 300, 1000}) {
    Warmth w; w.start(0); uint32_t t = 5000; int c = 0;
    CHECK(!w.percent());
    play(w, -92, 30, t, c, each); CHECK(w.step() == Warmth::Cold);
    play(w, -69, 20, t, c, each); CHECK(w.step() == Warmth::Hot);
    c = 0; play(w, -69, 600, t, c, each); CHECK(!c && w.step() == Warmth::Hot);          // two feet, for ten minutes: it holds still
    play(w, -57, 10, t, c, each); CHECK(w.step() == Warmth::VeryHot);
    play(w, -46, 10, t, c, each); CHECK(w.step() == Warmth::OnIt && w.percent() > 83);
    play(w, -84, 15, t, c, each); CHECK(w.step() == Warmth::Warm || w.step() == Warmth::Cold);
  }
  Warmth r; r.start(20); r.hear(-50, 1); CHECK(r.step() == Warmth::Hot);
}

struct WordsFile : Pack::Source {
  std::vector<uint8_t> d; bool gone = false;
  bool read(uint32_t s, void* to, int n) override { if (gone) return false; memset(to, 0, size_t(n) * 512); size_t a = size_t(s) * 512; if (a < d.size()) memcpy(to, &d[a], std::min(size_t(n) * 512, d.size() - a)); return true; }
};
// Every way through every talk, for one age. Nothing may be missing, and what isn't safe must never be written down.
static void walk(uint16_t from, Age age, bool diary) {
  std::vector<uint16_t> todo = {from}, seen;
  while (todo.size()) {
    uint16_t at = todo.back(); todo.pop_back();
    bool known = false; for (uint16_t s : seen) known = known || s == at;
    if (known) continue;
    seen.push_back(at);
    for (uint32_t r = 0; r < 6; r++) {
      Talk t;
      CHECK(t.go(at, age, diary, "Fifteen letters", r * 1000003u)); CHECK(t.lines >= 1 && t.buttons >= 1);
      for (int i = 0; i < t.lines; i++) CHECK(t.line[i].text[0] && strlen(t.line[i].text) < 83 && t.line[i].act <= uint8_t(cast::Act::Shrug) && t.line[i].prop <= int(cast::Fx::BrokeYarn));
      if (!diary) for (int i = 0; i < t.lines; i++) CHECK(!strstr(t.line[i].text, "in our diary") && !strstr(t.line[i].text, "in the diary"));
      for (int i = 0; i < t.buttons; i++) { CHECK(t.button[i].label[0]); if (t.button[i].next < Talk::FirstDeed) todo.push_back(t.button[i].next); }
    }
  }
  CHECK(from == words::FeelStep ? seen.size() > 45 : seen.size() >= 1);
}
static void test_words(const char* path) {
  words::close();
  char b[200];
  CHECK(!words::open() && words::count(words::Group::Chat) >= 6 && words::get(words::Group::Chat, 3, b, sizeof(b)) > 5 && !words::count(words::Group::Quiz));
  { Question q; LessonText l; CHECK(!q.load(0) && !l.load(Topic::Skimmer) && strstr(l.part[2], "memory card") && !l.answer[0][0]); }
  for (Age a : {Age::Unknown, Age::Child, Age::Teen, Age::Adult}) { walk(words::BasicStep, a, false); Talk t; CHECK(t.go(words::AgeStep, a, false, "x", 1) && t.buttons == 3 && t.button[2].next == Talk::AgeAdult && !t.go(words::FeelStep, a, false, "x", 1)); }
  CHECK(!strcmp(makerName(0x004C), "Apple") && !makerName(0x0301)[0] && makerWanted() == 0x0301); makerFound(0x0301, "Somebody"); CHECK(!strcmp(makerName(0x0301), "Somebody") && makerWanted() == kNoMaker);
  static WordsFile f;  // stays open for the other tests
  if (FILE* in = fopen(path, "rb")) { int c; while ((c = fgetc(in)) != EOF) f.d.push_back(uint8_t(c)); fclose(in); }
  const uint32_t n = uint32_t(f.d.size() / 512);
  WordsFile bad = f; bad.d[9000] ^= 4; CHECK(!words::open(bad, n)); bad = f; bad.d[2] = 'x'; CHECK(!words::open(bad, n)); CHECK(!words::open(f, n - 1));
  CHECK(words::open(f, n) && words::open());
  for (int g = 0; g < int(words::Group::Step); g++) {
    char big[1200];
    CHECK(words::count(words::Group(g)) > 0);
    for (int i = 0; i < words::count(words::Group(g)); i++) CHECK(words::get(words::Group(g), i, big, sizeof(big)) > 0);
    if (g >= int(words::Group::Quiz)) CHECK(!words::get(words::Group(g), words::count(words::Group(g)), big, sizeof(big)));
  }
  CHECK(!words::get(words::Group::Chat, 0, b, 3) && !b[0]);
  for (Age a : {Age::Unknown, Age::Child, Age::Teen, Age::Adult}) for (bool d : {false, true}) for (uint16_t s : {uint16_t(words::FeelStep), uint16_t(words::AgainStep), uint16_t(words::AgeStep), uint16_t(words::DiaryStep), uint16_t(words::BasicStep), uint16_t(words::HelpStep)}) walk(s, a, d);
  // A talk about a bad day goes into the diary, one about not being safe never does.
  { Talk t; auto press = [&](const char* l) { for (int i = 0; i < t.buttons; i++) if (!strcmp(t.button[i].label, l)) { uint16_t n = t.choose(i); return n < Talk::FirstDeed ? t.go(n, Age::Child, true, "Alex", 4) : true; } return false; };
    CHECK(t.go(words::FeelStep, Age::Child, true, "Alex", 3) && !t.worth() && press("Sad") && press("Friends") && press("We argued") && press("Maybe") && press("Yes") && press("A teacher") && !t.write() && press("Okay") && t.write() && t.worth());
    CHECK(!strcmp(t.feeling, "Sad") && !strcmp(t.why, "Friends") && !strcmp(t.more, "What happened: We argued. Someone to talk to: Yes. Who: A teacher"));
    char l[320]; diaryLine(1800000000, 5, 60, t.feeling, t.why, t.more, l, sizeof(l)); CHECK(!strcmp(l, "2027-01-15 09:00,Sad,Friends,\"What happened: We argued. Someone to talk to: Yes. Who: A teacher\"\r\n"));
    diaryLine(0, 700, 60, "Good", "", "", l, sizeof(l)); CHECK(!strcmp(l, "time not known (11 min after starting),Good,,\"\"\r\n"));
    t.fresh(); CHECK(t.go(words::FeelStep, Age::Child, true, "Alex", 3) && press("Sad") && press("Family") && press("No") && t.secret() && !t.worth() && press("I get hurt") && press("Okay") && press("No") && !t.worth());
    CHECK(strstr(t.line[t.lines - 1].text, "0800 1111")); }
  f.gone = true; CHECK(words::get(words::Group::Chat, 2, b, sizeof(b)) > 0 && !words::open());  // pulled out: what is built in takes over
  f.gone = false; CHECK(words::open(f, n));
}

int main(int argc, char** argv) {
  test_words(argc > 1 ? argv[1] : "");
  test_warmth(); test_slow_tags(); test_phone_hunt(); test_tags_that_move(); test_places();
  test_roadside();
  test_netcheck();
  testStage();
  testPet();
  testFun();
  testPlayDate();
  test_attackers();
  test_wifi_tools(); test_fake_hotspots(); test_forged_moves(); test_keyboards(); test_pairing_mode(); test_name_floods();
  test_parse_security(); test_parse_survives_garbage(); test_deauth(); test_evil_twin(); test_mesh_learned();
  test_clone_and_channel_move(); test_karma_flood_auth_pwn(); test_port_scan(); test_sweep_spoof_dhcp_new();
  test_ble_kinds(); test_naming(); test_tag_changes_address(); test_lan_names(); test_tracker_found(); test_tracker_following(); test_ble_spam_and_skimmer(); test_game(); test_lists_and_alerts(); test_one_attack_one_alert(); test_near_and_clear(); test_crowd(); test_log_bundles(); test_weeks_of_running(); test_text_and_time_wrap(); test_flipper_stays_quiet(); test_cameras(); test_journal(); test_starve_and_poison(); test_hci();
  test_firmware_file(); test_clock_and_csv(); test_late_clock(); test_team(); test_network_badge(); test_no_nagging(); test_all_clear(); test_huntable(); test_level_and_theft(); test_roaming();
  printf("%d checks, %d failed\n", checks, failures);
  return failures ? 1 : 0;
}
