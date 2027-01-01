// Runs the whole program, apart from the drivers, on a computer: the real main loop, screens, cat, card files and play dates.
// It reads commands from a script, one a line, and writes pictures. See tools/host.sh
//   run MS | tap X Y | hero | knob I N | menu I N | row I | tile I | shot NAME | film NAME PICTURES
//   gap N: bluetooth gadgets | tracker | flood | deauth N | twin | buddy N | byes | card PATH.. | xp N | days N | wear COAT FIT THEME | hour H
#include <Arduino.h>
#include <deque>
#include <iostream>
#include <sstream>
#include <memory>
#include <string>
#include <vector>

#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include "../../src/app.h"
#include "../../src/around.h"
#include "../../src/bootguard.h"
#include "../../src/bt.h"
#include "../../src/card.h"
#include "../../src/core/playdate.h"
#include "../../src/friends.h"
#include "../../src/lan.h"
#include "../../src/core/clock.h"
#include <map>
#include <set>
#include "../../src/player.h"
#include "../../src/portal.h"
#include "../../src/radio.h"
#include "../../src/sound.h"
#include "../../src/ui.h"
#include "../../src/update.h"
#include "../../src/yoru.h"
#include <WiFi.h>

using namespace mc;
uint64_t hostMicros = 1000000;
time_t hostClock = 1767170000;
HostSerial Serial; HostEsp ESP; HostWifi WiFi;
static uint32_t seed = 12345;
uint32_t esp_random() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
void setup(); void loop();

// ---- the screen ----
static int W = 320, H = 240;
struct Panel : lgfx::Panel_FrameBufferBase {
  std::vector<uint8_t> mem; std::vector<uint8_t*> rows;
  bool init(bool r) override {
    _write_depth = _read_depth = lgfx::rgb565_2Byte;
    size_t w = size_t(_cfg.panel_width) * 2;
    mem.assign(w * _cfg.panel_height, 0); rows.resize(_cfg.panel_height);
    for (size_t i = 0; i < rows.size(); i++) rows[i] = mem.data() + i * w;
    _lines_buffer = rows.data();
    return Panel_FrameBufferBase::init(r);
  }
};
static std::deque<Screen::Tap> taps;
void Screen::begin(const Settings& s, const BoardInfo& b, bool, bool) {
  board_ = &b;
  static Panel p;
  auto c = p.config();
  c.memory_width = c.panel_width = uint16_t(W); c.memory_height = c.panel_height = uint16_t(H); c.pin_cs = c.pin_rst = c.pin_busy = -1; c.readable = true;
  p.config(c);
  gfx_.setPanel(&p);
  gfx_.init();
  gfx_.setColorDepth(16);
}
void Screen::brightness(uint8_t) {}
Screen::Tap Screen::poll() { if (taps.empty()) return {}; Tap t = taps.front(); taps.pop_front(); return t; }
uint32_t Screen::buttonHeldMs() const { return 0; }
void Screen::led(bool, bool, bool) {}
void Screen::calibrate(Settings&) {}
void Screen::off() {}
bool Screen::buttonDown() const { return false; }
const BoardInfo kBoards[] = {{"host", "A computer", PanelType::ST7789, TouchType::ResistiveOwnBus, 240, 320, 21, false, 0, 0, false, true}};
const int kBoardCount = 1;
int detectBoard() { return 0; }
void readScreenChip() {}
int nextBoard(int) { return 0; }

// ---- what the board would hear and keep ----
static std::deque<bt::Seen> air;
static std::deque<MgmtFrame> frames;
static uint8_t spoken[27]; static bool speaks = false;
namespace bt { bool begin() { return true; } void end() {} void tick() {} void focus(bool) {} void trail(bool) {} bool next(Seen& o) { if (air.empty()) return false; o = air.front(); air.pop_front(); return true; }
  void shout(const uint8_t* w, bool) { speaks = w; if (w) memcpy(spoken, w, 27); } }
static bool online_ = false;
namespace radio { bool roaming() { return !online_; } void begin(const char*, bool) {} void end() {} void join(const Settings&) {} void leave() {} bool online() { return online_; } bool everFailed() { return false; } uint8_t channel() { return 6; } Mac connectedBssid() { return Mac(); } void tick() {}
  bool next(MgmtFrame& o) { if (frames.empty()) return false; o = frames.front(); frames.pop_front(); return true; } uint32_t dropped() { return 0; } void openHotspot(const char*, const char*) {} void closeHotspot() {} bool hotspotOpen() { return false; } int hotspotClients() { return 0; }
  void scan() {} void scanChannel(uint8_t, const Mac&) {} bool scanning() { return false; } void follow(const Mac&) {} int8_t followed() { return 0; } void allowBackgroundScan(bool) {} void favourite(uint8_t) {} void linger() {} }
// Devices on a pretend WiFi, with their open doors.
struct Home { uint8_t mac[6]; const char* name; std::vector<int> ports; bool quiet; };
static std::vector<Home> homes = {
  {{0x3C,0x84,0x6A,1,2,1}, "", {80}, false}, {{0xB8,0x27,0xEB,1,2,3}, "raspberrypi", {22, 5900}, false}, {{0xDA,0x11,0x22,1,2,3}, "Sams-iPhone", {62078}, false},
  {{0x24,0x0A,0xC4,1,2,3}, "", {}, false}, {{0xC6,0x11,0x22,1,2,4}, "", {}, true}, {{0x00,0x00,0x01,9,9,9}, "tv-box", {5555, 8080, 23}, false}};  // the last one only comes when told to
static std::deque<LanRecord> lans;
static std::vector<std::pair<uint32_t, uint32_t>> asks;  // when, and whose address
static std::map<uint32_t, std::deque<std::pair<uint32_t, uint16_t>>> knocks;
static constexpr uint32_t kNet = 0xC0A80100;
static void hello(size_t i, LanRecord::Kind k = LanRecord::Arp) { LanRecord r; r.kind = k; r.src = Mac(homes[i].mac); r.srcIp = kNet + 1 + uint32_t(i) * 9; r.targetIp = kNet + 200; snprintf(r.name, sizeof(r.name), "%s", homes[i].name); lans.push_back(r); }
static size_t whose(uint32_t ip) { return ip > kNet && (ip - kNet - 1) % 9 == 0 ? (ip - kNet - 1) / 9 : 999; }
static void asked(uint32_t ip) { uint32_t now = millis(); asks.push_back({now, ip}); std::set<uint32_t> s; for (auto& a : asks) if (now - a.first < 10000) s.insert(a.second); if (s.size() >= 16) printf("  ! %zu addresses in 10 seconds\n", s.size()); }
struct FakeWire : NetCheck::Wire {
  struct K { uint32_t ip; uint16_t port; uint32_t at; }; std::map<int, K> open; int n = 0;
  int knock(uint32_t ip, uint16_t port) override {
    static uint32_t last = 0; if (ip != last) asked(ip); last = ip;
    auto& q = knocks[ip]; uint32_t now = millis(); q.push_back({now, port}); while (now - q.front().first > 60000) q.pop_front();
    if (whose(ip) == 3 && q.size() >= 5) printf("  ! %zu doors of a Sentry in a minute\n", q.size());
    open[++n] = {ip, port, now}; if (open.size() > 3) puts("  ! too many at once"); return n; }
  NetCheck::Answer answer(int h) override { K k = open[h]; size_t i = whose(k.ip); if (i >= homes.size() || homes[i].quiet || millis() - k.at < 40) return NetCheck::Waiting; for (int p : homes[i].ports) if (p == k.port) return NetCheck::Open; return NetCheck::Shut; }
  void hangUp(int h) override { open.erase(h); }
  void ask(uint32_t ip) override { asked(ip); if (whose(ip) < homes.size()) hello(whose(ip)); }
  bool roomy() override { return true; } };
namespace lan { void begin() {} void tick(bool) {} bool next(LanRecord& r) { if (!online_ || lans.empty()) return false; r = lans.front(); lans.pop_front(); return true; } void setBlocked(const DeviceLists&) {} void setGateway(uint32_t, const Mac&) {} uint32_t blockedCount() { return 0; } uint32_t myIp() { return online_ ? kNet + 77 : 0; } uint32_t gatewayIp() { return kNet + 1; } void sendBait() {} void startSweep() { for (size_t i = 0; i + 1 < homes.size(); i++) hello(i); } bool sweeping() { return false; } void ask(uint32_t) {} void askName(uint32_t ip) { if (whose(ip) < homes.size() && homes[whose(ip)].name[0]) hello(whose(ip), LanRecord::Named); } void checkCamera(LanHost&) {} NetCheck::Wire& wire() { static FakeWire w; return w; } void range(uint32_t& a, uint32_t& b) { a = kNet + 1; b = kNet + 254; } }
namespace portal { void open() {} void close() {} bool isOpen() { return false; } bool openUpdates() { return false; } void closeUpdates() {} bool updatesOpen() { return false; } const char* updateAddress() { return ""; } const char* updateCode() { return ""; } void tick() {} bool finished(uint32_t) { return false; } }
namespace update { void tick() {} void trust() {} bool wentBack() { return false; } }
namespace bootguard { void begin() {} void reached(Stage) {} void watch() {} void alive() {} void restart(bool) { puts("RESTART"); exit(3); } void tick() {} bool crashed() { return false; } bool skipBluetooth() { return false; } bool weakPower() { return false; } const char* story() { return ""; } }
static const char* const kTune[] = {"none", "SIREN", "chirp", "tick", "happy", "win", "lose", "meow", "purr", "hiss", "crunch", "bubbles"};
namespace sound { void begin(bool) {} bool possible() { return true; } void play(Tune t, bool) { printf("  ~ %s\n", kTune[int(t)]); } void young(bool) {} void stop() {} bool playing() { return false; } void tick(uint32_t) {} }
static int coat = 0, fit = 255, theme = 255; static uint32_t xp = 0;
namespace store {
void load(Settings& s, DeviceLists&, MacSet<96>&, MacSet<12>&, LogBook&, Journal&, Team&) { s.setupDone = true; s.v4.noJoin = true; s.board = 0; }
void saveSettings(const Settings&) {} void saveLists(const DeviceLists&) {} void saveLog(const LogBook&) {} void saveJournal(const Journal&) {} void saveTeam(Team&) {} void savePlaces(const Places&) {} void loadPlaces(Places&) {} void savePals(const Pals& p) { printf("  pals saved, %d\n", p.size()); } void loadPals(Pals&) {} void savePet(const Pet&) {} void saveKnown(const MacSet<96>&) {} void saveTrusted(const MacSet<12>&) {} bool saveFailed() { return false; } void wipe() {}
void loadPet(Pet&) {} }

static std::vector<FILE*> paks; static FILE *text = nullptr, *guestPak = nullptr;
namespace card {
uint32_t bytesRead = 0, microsRead = 0;
void begin(bool) {} extern bool awake_; bool hold(uint32_t) { return awake_ = !paks.empty(); } void release() { awake_ = false; } void tick(uint32_t) {} void flush() {}
bool File::read(uint32_t s, void* to, int n) { uint32_t us = uint32_t(n) * 512 * 1000 / 1600 + 60; hostMicros += us; bytesRead += uint32_t(n) * 512; memset(to, 0, size_t(n) * 512); return [&] { FILE* o = piece[0].from == 1000 ? text : piece[0].from == 1001 ? guestPak : paks[piece[0].from]; return !fseek(o, long(s) * 512, SEEK_SET) && fread(to, 1, size_t(n) * 512, o) > 0; }(); }
bool awake_ = false, low_ = false;
bool nearlyFull() { return low_; } bool erase() { puts("  card logs deleted"); low_ = false; return true; }
bool awake() { return awake_ && !paks.empty(); }
bool diary(const char* l, uint32_t n) { if (paks.empty()) return false; printf("  diary: %.*s\n", int(n) - 2, l); return true; }
bool eraseDiary() { puts("  diary deleted"); return !paks.empty(); }
Found find(int i, File& f) { if (i == kGuests) { if (!guestPak) return Found::No; fseek(guestPak, 0, SEEK_END); f.sectors = uint32_t(ftell(guestPak) / 512); f.piece[0].from = 1001; f.pieces = 1; return Found::Yes; } if (i == kWords) { if (!text) return Found::No; fseek(text, 0, SEEK_END); f.sectors = uint32_t(ftell(text) / 512); f.piece[0].from = 1000; f.pieces = 1; return Found::Yes; } if (i >= int(paks.size())) return Found::No; fseek(paks[size_t(i)], 0, SEEK_END); f.sectors = uint32_t(ftell(paks[size_t(i)]) / 512); f.piece[0].from = uint32_t(i); f.pieces = 1; return Found::Yes; }
}

// ---- other Sentries ----
struct Peer { PlayDate d; Mac mac; int rssi = -55; bool yes = true; uint32_t next = 0; };
static std::vector<std::unique_ptr<Peer>> peers;
static Mac made(int kind, int i) { const uint8_t m[6] = {uint8_t(0xC0 | kind), 0x4F, 0x1A, 0x9C, uint8_t(i >> 8), uint8_t(i)}; return Mac(m); }
static void adv(const Mac& m, std::vector<uint8_t> d, int rssi) { bt::Seen s; s.mac = m; s.rssi = int8_t(rssi); s.len = uint8_t(d.size()); memcpy(s.data, d.data(), d.size()); s.privateAddress = true; air.push_back(s); }

static int peerFit = 1;
static int gadgets = 0; static bool tracker = false, wifis = false; static int tagNow = 500, stroll = 0;
static uint32_t slowest = 0;
static int flipper = 0;  // its signal, 0 for none
static double speed = -1, along = 0;  // metres a second past houses with a router each 15 metres, below 0 for none
static void world() {
  static uint32_t next = 0, count = 0;
  uint32_t now = millis();
  for (auto& p : peers) if (int32_t(now - p->next) >= 0) {
    p->next = now + 100;
    if (speaks) p->d.hear(spoken, 27, int8_t(p->rssi), now);
    p->d.tick(now, esp_random());
    uint16_t who; if (p->d.ask(who) != PlayDate::Ask::None) p->d.answer(p->yes, now);
    if (p->d.game() == Date::Battle) p->d.move(int(esp_random() % 3));
    if (p->d.game() == Date::BugHunt && p->d.since(now) > 9000) p->d.finished(7);
    if (p->d.game() == Date::Hide && !p->d.hider() && p->d.since(now) > 80000) p->d.reached(now);
    std::vector<uint8_t> v = {30, 0xFF, 0xFF, 0xFF}; uint8_t b[27]; p->d.say(b); v.insert(v.end(), b, b + 27);
    adv(p->mac, v, p->rssi);
    for (auto& q : peers) if (q != p) q->d.hear(b, 27, -50, now);
  }
  static uint32_t flipAt = 0;
  if (flipper && int32_t(now - flipAt) >= 0) { flipAt = now + 250; adv(made(0, 777), {2, 1, 6, 3, 3, 0x81, 0x30, 14, 9, 'F', 'l', 'i', 'p', 'p', 'e', 'r', ' ', 'N', 'e', 'm', 'o', 'x'}, flipper - int(esp_random() % 9)); }
  static uint32_t hopAt = 0; static int ch = 0;
  if (speed >= 0 && int32_t(now - hopAt) >= 0) {
    hopAt = now + 350; ch = ch % 13 + 1; along += speed * 0.35;
    for (int k = int(along / 15) - 8; k <= int(along / 15) + 8; k++) {
      if (k * 5 % 13 + 1 != ch) continue;
      double x = k * 15 - along, m = std::sqrt(x * x + 144 + (k & 3) * 200);
      int r = int(-37 - 30 * std::log10(m)) - int(esp_random() % 6);
      if (r < -92) continue;
      MgmtFrame f; f.subtype = 8; f.sa = f.bssid = made(4, k * 16); f.bssid.b[1] = uint8_t(k * 7); f.rssi = int8_t(r); f.rxChannel = f.apChannel = uint8_t(ch); snprintf(f.ssid, sizeof(f.ssid), "House %d", k); frames.push_back(f);
    }
  }
  if (int32_t(now - next) < 0) return;
  next = now + 1000; count++;
  static const char* const things[] = {"Headphones", "Smart TV", "Fitness band", "Soundbar", "Keyboard", "Smart watch", "Toothbrush", "Car kit", "Game pad", "Lamp"};
  for (int i = 0; i < gadgets; i++) {
    std::string n = things[i % 10]; if (i > 9) n += " " + std::to_string(i / 10 + 1);
    std::vector<uint8_t> v = {2, 1, 6, uint8_t(n.size() + 1), 9}; v.insert(v.end(), n.begin(), n.end());
    adv(made(0, i), v, -50 - i % 40 - int(count % 3));
  }
  if (tracker) { std::vector<uint8_t> v = {30, 0xFF, 0x4C, 0x00, 0x12, 0x19, 0x10}; v.resize(31, 0x5A); adv(made(0, tagNow), v, -58 - int(count % 5)); }
  if (wifis) for (int i = 0; i < 8; i++) { MgmtFrame f; f.subtype = 8; f.sa = f.bssid = made(1, i + stroll / 10); f.rssi = int8_t(-45 - i * 5 - stroll % 10 * 2 - int(esp_random() % 5)); f.rxChannel = f.apChannel = uint8_t(1 + i); static const char* const nets[] = {"Home WiFi", "Maple House", "Blue Door", "Corner Cafe", "Number 12", "The Nest", "Garden Flat", "Top Floor"}; snprintf(f.ssid, sizeof(f.ssid), "%s", nets[i]); frames.push_back(f); }
}
static void run(uint32_t ms) { uint32_t end = millis() + ms; while (int32_t(end - millis()) > 0) { world(); uint32_t a = millis(); loop(); if (millis() - a > 60) printf("  slow round, %u ms\n", millis() - a); slowest = std::max(slowest, millis() - a); } }
static std::string out = ".";
// Waits until the picture has been drawn to the end, because it is drawn a slice at a time.
static uint32_t look() { auto& g = app.screen.gfx(); static std::vector<uint16_t> l(1024); uint32_t h = 2166136261u; for (int y = 0; y < H; y += 2) { g.readRect(0, y, W, 1, reinterpret_cast<lgfx::rgb565_t*>(l.data())); for (int x = 0; x < W; x++) h = (h ^ l[size_t(x)]) * 16777619u; } return h; }
static void settle() {
  uint32_t last = look(), from = millis(), same = from; bool moved = false;
  while (millis() - from < 250) { run(3); uint32_t h = look(); if (h != last) { last = h; same = millis(); moved = true; } else if (moved && millis() - same >= 12) return; }
}
static void shot(const std::string& name) {
  settle();
  LGFX_Sprite s; s.setColorDepth(16); s.createSprite(W, H);
  auto& g = app.screen.gfx();
  std::vector<uint16_t> l(static_cast<size_t>(W));
  for (int y = 0; y < H; y++) { g.readRect(0, y, W, 1, reinterpret_cast<lgfx::rgb565_t*>(l.data())); s.pushImage(0, y, W, 1, reinterpret_cast<lgfx::rgb565_t*>(l.data())); }
  size_t len = 0; void* png = s.createPng(&len, 0, 0, W, H);
  FILE* f = fopen((out + "/" + name + ".png").c_str(), "wb"); fwrite(png, 1, len, f); fclose(f); free(png);
}
static void tap(int x, int y) { Screen::Tap t; t.tapped = true; t.x = x; t.y = y; taps.push_back(t); run(120); }
template <class F> static void tapWhere(F f, const char* what) { for (int y = 2; y < H; y += 3) for (int x = 2; x < W; x += 3) if (f(x, y)) { tap(x + 4 < W ? x + 4 : x, y + 4 < H ? y + 4 : y); return; } printf("  ! no place for %s\n", what); }

int main(int argc, char** argv) {
  if (argc > 1) out = argv[1];
  if (argc > 3) { W = atoi(argv[2]); H = atoi(argv[3]); }
  std::string line;
  bool up = false;
  while (std::getline(std::cin, line)) {
    std::istringstream i(line); std::string c; i >> c; if (c.empty() || c[0] == '#') continue;
    int a = 0, b = 0, d = 0;
    printf("%7.1f %s\n", hostMicros / 1e6, line.c_str());
    if (c == "guests") { std::string p; i >> p; guestPak = fopen(p.c_str(), "rb"); continue; }
    if (c == "words") { std::string p; i >> p; text = fopen(p.c_str(), "rb"); continue; }
    if (c == "card") { std::string p; while (i >> p) if (FILE* f = fopen(p.c_str(), "rb")) paks.push_back(f); continue; }
    if (c == "hour") { i >> a; hostClock = 1767139200 + a * 3600; continue; }
    if (!up) { up = true; setup(); }
    auto& g = app.screen.gfx();
    if (c == "run") { i >> a; run(uint32_t(a)); }
    else if (c == "tap") { i >> a >> b; tap(a, b); }
    else if (c == "hero") { tapWhere([&](int x, int y) { return yoru::onCat(x, y) && yoru::onCat(x + 40, y + 40); }, "cat"); run(700); }
    else if (c == "beside") { tapWhere([&](int x, int y) { return ui::homeHeroHit(g, x, y) && !yoru::onCat(x, y) && y > H / 3; }, "place"); run(700); printf("  %s\n", yoru::at() == yoru::Scr::Home ? "still home" : "! opened"); }
    else if (c == "double") { tap(W / 3, H / 2 - 20); tap(W / 3, H / 2 - 20); run(300); }
    else if (c == "knob") { i >> a >> b; tapWhere([&](int x, int y) { return ui::knobHit(g, b, x, y) == a; }, "knob"); }
    else if (c == "menu") { i >> a >> b; tapWhere([&](int x, int y) { return ui::menuHit(g, b, x, y) == a; }, "menu"); }
    else if (c == "tile") { i >> a; tapWhere([&](int x, int y) { return ui::homeTile(g, false, x, y) == a; }, "tile"); run(700); }
    else if (c == "row") { i >> a; tapWhere([&](int x, int y) { int r = -1; return ui::listHit(g, x, y, r) == ui::ListHit::Row && r == a; }, "row"); }
    else if (c == "back") tapWhere([&](int x, int y) { int r = -1; return ui::listHit(g, x, y, r) == ui::ListHit::Back; }, "back");
    else if (c == "shot") { std::string n; i >> n; shot(n); }
    else if (c == "film") { std::string n; i >> n >> a; for (int k = 0; k < a; k++) { char t[16]; snprintf(t, sizeof(t), "-%04d", k); shot(n + t); } }
    else if (c == "gap") i >> gadgets;
    else if (c == "tracker") tracker = !tracker;
    else if (c == "retag") tagNow++;
    else if (c == "flipper") i >> flipper;
    else if (c == "stroll") i >> stroll;  // tenths of the way to the next network
    else if (c == "huntit") tap(W < H ? 60 : 40, W < H ? 250 : 208);
    else if (c == "moods") { for (a = 0; a < 48; a++) { run(6500); shot("m" + std::to_string(100 + a)); } }
    else if (c == "do") { i >> a; yoru::enter(yoru::Scr(a)); run(1500); }
    else if (c == "left") { tap(W / 4, H - 12); }
    else if (c == "right") tap(W * 3 / 4, H - 12);
    else if (c == "follow") { app.huntDevice(made(0, 777)); }
    else if (c == "speed") { i >> speed; }
    else if (c == "axon") adv(made(0, 900), {5, 0xFF, 0x4D, 0x03, 1, 2}, -60);
    else if (c == "flock") { MgmtFrame f; f.subtype = 8; f.sa = f.bssid = Mac((const uint8_t*)"\xB4\x1E\x52\x01\x02\x03"); f.rssi = -60; f.rxChannel = 6; strcpy(f.ssid, "Flock-A1B2C3"); frames.push_back(f); }
    else if (c == "wifi") wifis = !wifis;
    else if (c == "joins") { i >> a; hello(size_t(a)); }
    else if (c == "learned") { app.settings.learned = true; app.lan.setLearning(false); }
    else if (c == "action") tapWhere([&](int x, int y) { int r = -1; return ui::listHit(g, x, y, r, "Clear") == ui::ListHit::Action; }, "action");
    else if (c == "alertbutton") { i >> a; const Alert* al = app.alerts.current(); if (al) { ui::Button bs[4]; int n = ui::alertButtons(W, H, al->ev, bs); if (a < n) { printf("  %s\n", bs[a].label); tap(bs[a].x + 5, bs[a].y + 5); } } else puts("  ! no alert"); }
    else if (c == "portscan") for (int k = 0; k < 10; k++) { LanRecord r; r.kind = LanRecord::TcpProbe; r.src = Mac((const uint8_t*)"\x00\x0C\x29\x01\x02\x03"); r.srcIp = kNet + 66; r.port = uint16_t(20 + k); lans.push_back(r); run(200); }
    else if (c == "reports") for (int k = 0; k < LanDetector::kMaxHosts; k++) { const LanHost& h = app.lan.hosts()[k]; if (!h.used) continue; char w[330], l[480]; reportText(h, h.mac == app.lan.gatewayMac(), millis(), w, sizeof(w)); reportLine({hostClock, 1, "Device report", h.name, w, h.mac, Source::Lan, 0}, 0, l, sizeof(l)); printf("  %s", l); }
    else if (c == "online") { i >> a; online_ = a; }
    else if (c == "deauth") { i >> a; for (int k = 0; k < a; k++) { MgmtFrame f; f.subtype = 12; f.sa = f.bssid = made(1, 0); f.da = made(2, 1); f.reason = 7; f.rssi = -50; f.rxChannel = 6; f.seq = uint16_t(k * 3); frames.push_back(f); if (k % 5 == 4) run(100); } }
    else if (c == "flood") { i >> a; for (int k = 0; k < a; k++) { adv(made(0, 1000 + int(esp_random() % 60000)), {16, 0xFF, 0x4C, 0, 0x0F, 5, 0xC1, uint8_t(k), 0x60, 0x4C, 0x95, 0, 0, 0x10, 0, 0, 0}, -45); if (k % 5 == 4) run(50); } }
    else if (c == "buddy" || c == "dog" || c == "closed") { i >> a; auto p = std::make_unique<Peer>(); p->d.setMe(uint16_t(1000 + a), uint8_t(a * 7), uint8_t(a * 5 % 24), uint8_t(peerFit), uint8_t(a & 3), uint8_t(c == "dog")); p->d.setCode(uint32_t(70000 + a)); p->mac = made(3, a); if (c != "closed") p->d.open(millis()); peers.push_back(std::move(p)); }
    else if (c == "near") { i >> a; for (auto& p : peers) p->rssi = a; }
    else if (c == "propose") { i >> a; peers[0]->d.propose(Date(a), millis(), esp_random()); }
    else if (c == "peermood") { i >> a; peers[0]->d.mood(uint8_t(a)); }
    else if (c == "byes") peers.clear();
    else if (c == "xp") { i >> a; yoru::pet.gain(a); }
    else if (c == "poke") { i >> a >> b; tapWhere([&](int x, int y) { return yoru::onCat(x, y) && !yoru::onCat(x, y - H * a / 100 - 3) && yoru::onCat(x, y - H * a / 100) && x > W * b / 100; }, "poke"); }
    else if (c == "rub") { Screen::Tap t; t.rub = true; i >> t.x >> t.y; taps.push_back(t); run(120); }
    else if (c == "owner") i >> app.settings.v25.owner;
    else if (c == "age") { i >> a >> b; app.settings.v27.age = uint8_t(a); app.settings.v27.diary = uint8_t(b); app.settings.v27.asked = 1; }
    else if (c == "broke") { i >> a; yoru::pet.broke(a); }
    else if (c == "days") { i >> a; yoru::pet.pass(uint32_t(a) * 1440); }
    else if (c == "wear") { i >> a >> b >> d; yoru::pet.dress(a, b); yoru::pet.decorate(d); yoru::paint(); }
    else if (c == "peerfit") i >> peerFit;
    else if (c == "cardlow") card::low_ = true;
    else if (c == "named") yoru::pet.rename(0);
    else if (c == "fuzz") { i >> a; for (int k = 0; k < a; k++) { tap(int(esp_random() % uint32_t(W)), int(esp_random() % uint32_t(H))); run(esp_random() % 900); if (!(esp_random() % 9)) { Screen::Tap r; r.rub = true; r.x = int(esp_random() % uint32_t(W)); r.y = int(esp_random() % uint32_t(H)); taps.push_back(r); } if (!(esp_random() % 400)) yoru::pet.gain(120); if (!(esp_random() % 300)) yoru::pet.pass(esp_random() % 6000); if (!(esp_random() % 150)) for (int q = 0; q < 200; q++) { adv(made(0, 1000 + int(esp_random() % 60000)), {16, 0xFF, 0x4C, 0, 0x0F, 5, 0xC1, uint8_t(q), 0x60, 0x4C, 0x95, 0, 0, 0x10, 0, 0, 0}, -45); if (q % 5 == 4) run(50); } if (!(esp_random() % 60) && peers.size()) peers[0]->d.propose(Date(1 + esp_random() % 4), millis(), esp_random(), uint16_t(esp_random())); } }
    else if (c == "seed") { i >> a; seed = uint32_t(a) * 7919 + 1; }
    else if (c == "scr") { i >> a; yoru::enter(yoru::Scr(a)); }
    else if (c == "stats") printf("  slowest round %u ms, %.1f pictures a second, %u KB/s\n", slowest, double(player::stats().average), player::stats().used), slowest = 0;
    else printf("  ? %s\n", c.c_str());
  }
}
