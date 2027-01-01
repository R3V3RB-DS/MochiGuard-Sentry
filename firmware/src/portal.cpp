#include "core/name.h"
#include "portal.h"

#include <DNSServer.h>
#include <WebServer.h>
#include <memory>
#include <new>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_timer.h>

#include "app.h"
#include "core/art.h"
#include "core/fun.h"
#include "library.h"
#include "core/names.h"
#include "player.h"
#include "yoru.h"
#include "around.h"
#include "bt.h"
#include "card.h"
#include "core/camera_match.h"
#include "core/firmware_file.h"
#include "packin.h"
#include "lan.h"
#include "radio.h"
#include "sound.h"
#include "sweep.h"
#include "ui.h"
#include "update.h"
#ifdef SENTRY_DOG
#include "web_page_dog.h"
#else
#include "web_page.h"
#endif

namespace portal {

using namespace mc;

static WebServer server(80);
static DNSServer dns;
static bool opened = false, routed = false;
static uint32_t lastUse = 0, aloneSince = 0;
static bool visited = false;  // a phone has joined since the portal opened
static char token[33] = {0};
static int badLogins = 0;
static uint32_t lockedUntil = 0;
static const char kHome[] = "http://4.3.2.1/";

// The update page on the home WiFi. Phones often refuse to pick files in the hotspot's sign-in window.
static bool updates = false;
static char updCode[9] = {0}, updUrl[32] = {0};
static int updWrong = 0;
static uint32_t updSince = 0;
static constexpr uint32_t kUpdatesMs = 600000;

// ---- small JSON writer. Everything from the air goes through str(). ----
struct Json {
  String s;
  bool streaming = false;
  char last = 0;  // the final character already sent
  Json() { s.reserve(1024); }
  void comma() {
    char c = s.length() ? s[s.length() - 1] : last;
    if (c && c != '{' && c != '[') s += ',';
  }
  // Long lists go out in pieces, so they never need one big block of memory.
  Json& stream() {
    streaming = true;
    s.reserve(1800);
    server.sendHeader("Cache-Control", "no-store");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "application/json", "");
    return *this;
  }
  void flush() {
    if (!s.length()) return;
    last = s[s.length() - 1];
    server.sendContent(s);
    s = "";
  }
  Json& open(char c) { comma(); s += c; return *this; }
  Json& close(char c) { s += c; return *this; }
  Json& key(const char* k) { comma(); s += '"'; s += k; s += "\":"; return *this; }
  void raw(const char* v) { s += v; }
  void quoted(const char* v) {
    s += '"';
    for (; *v; v++) {
      char c = *v;
      if (c == '"' || c == '\\') { s += '\\'; s += c; }
      else if (uint8_t(c) < 0x20 || c == '<') { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); s += b; }
      else s += c;
    }
    s += '"';
  }
  Json& str(const char* k, const char* v) { key(k); quoted(v); return *this; }
  Json& num(const char* k, long v) { key(k); s += v; return *this; }
  Json& yes(const char* k, bool v) { key(k); s += v ? "true" : "false"; return *this; }
  Json& mac(const char* k, const Mac& m) { char b[18]; m.str(b); return str(k, b); }
  Json& list(const char* k) { key(k); s += '['; return *this; }
  Json& obj() { if (streaming && s.length() > 1200) flush(); comma(); s += '{'; return *this; }
};

static void sendJson(Json& j, int code = 200) {
  if (j.streaming) { j.flush(); server.sendContent(""); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", j.s);
}
static void reply(bool ok, const char* msg, int code = 0) {
  Json j; j.obj().yes("ok", ok).str("message", msg).close('}');
  sendJson(j, code ? code : ok ? 200 : 400);
}

// Only people on MochiGuard's own hotspot may use the page, never the home WiFi.
static bool viaHotspot() { return server.client().localIP() == WiFi.softAPIP(); }

static bool viaHome() { return updates && WiFi.isConnected() && server.client().localIP() == WiFi.localIP(); }

static bool sameSecret(const char* a, const char* b, size_t n) {
  uint8_t d = 0;
  for (size_t i = 0; i < n; i++) d |= uint8_t(a[i]) ^ uint8_t(b[i]);
  return d == 0;
}
static bool signedIn() {
  if (!token[0]) return false;
  String c = server.header("Cookie");
  int i = c.indexOf("mc=");
  if (i < 0 || c.length() < size_t(i) + 35) return false;
  return sameSecret(c.c_str() + i + 3, token, 32);
}

enum Access { Anyone, SetupOrSignedIn, SignedIn };
static bool allowed(Access a) {
  if (!server.hasArg("auto")) lastUse = millis();  // a page refreshing itself does not count
  if (!viaHotspot()) { server.send(403, "text/plain", "Use " PRODUCT_NAME "'s own WiFi"); return false; }
  // Pages from other sites cannot add this header, so they cannot press buttons here.
  if (server.method() == HTTP_POST && server.header("X-Sentry") != "1") { reply(false, "Blocked", 403); return false; }
  if (a == Anyone || signedIn() || (a == SetupOrSignedIn && !app.settings.setupDone)) return true;
  reply(false, "Please sign in", 401);
  return false;
}
static void on(const char* path, HTTPMethod m, Access a, void (*fn)()) {
  server.on(path, m, [a, fn]() { if (allowed(a)) fn(); });
}

static void newSession() {
  uint8_t r[16];
  esp_fill_random(r, sizeof(r));
  for (int i = 0; i < 16; i++) snprintf(token + i * 2, 3, "%02x", r[i]);
  server.sendHeader("Set-Cookie", String("mc=") + token + "; HttpOnly; SameSite=Strict; Path=/");
}

static const char* nameFor(const Mac& m) {
  for (int i = 0; i < app.lists.size(); i++) if (app.lists.at(i).mac == m && app.lists.at(i).name[0]) return app.lists.at(i).name;
  return "";
}
static const char* kindName(ListKind k) { return k == ListKind::Allow ? "allow" : k == ListKind::Block ? "block" : k == ListKind::Save ? "save" : ""; }
static long ago(uint32_t t) { return long((millis() - t) / 1000); }

// ---- pages ----

static void getStatus() {
  Json j;
  j.obj().yes("setupDone", app.settings.setupDone).yes("signedIn", signedIn()).str("name", app.apName);
  if (signedIn() || !app.settings.setupDone) {
    int open = 0;
    for (int i = 0; i < app.alerts.count(); i++) open += app.alerts.at(i).open;
    j.str("ssid", app.settings.ssid).yes("online", radio::online()).num("channel", radio::channel())
     .num("open", open).num("level", long(app.alerts.level())).yes("noJoin", app.settings.v4.noJoin || !app.settings.ssid[0]).yes("clock", time(nullptr) > 1700000000).yes("learned", app.settings.learned).yes("bluetooth", app.btOk || !app.btTried)
     .num("blocked", long(lan::blockedCount())).num("dropped", long(radio::dropped()))
     .num("uptime", long(millis() / 1000)).num("heap", long(ESP.getFreeHeap()))
     .yes("scanning", radio::scanning()).yes("lanScanning", app.lanScanning());
  }
  j.close('}');
  sendJson(j);
}

static void getBoards() {
  Json j;
  j.obj().num("current", app.board).yes("guessed", app.settings.board == Settings::kAutoBoard)
   .num("rotation", app.settings.rotation).yes("invert", app.settings.invert)
   .yes("swap", app.settings.swapColours).yes("mirror", app.settings.mirror).list("boards");
  for (int i = 0; i < kBoardCount; i++) { j.comma(); j.quoted(kBoards[i].label); }
  j.close(']').close('}');
  sendJson(j);
}

static bool flag(const char* k) { return server.arg(k) == "1"; }

static void postDisplay() {
  int b = server.arg("board").toInt();
  if (b < 0 || b >= kBoardCount) return reply(false, "Unknown board");
  Settings& s = app.settings;
  if (s.board != b) s.hasTouchCal = false;
  s.board = uint8_t(b);
  s.rotation = uint8_t(server.arg("rotation").toInt() & 3);
  s.invert = flag("invert"); s.swapColours = flag("swap"); s.mirror = flag("mirror");
  store::saveSettings(s);
  reply(true, PRODUCT_NAME " is restarting with the new screen settings");
  app.restartSoon(800);
}

static void setOwner(const String& name) { cleanText(app.settings.v25.owner, sizeof(app.settings.v25.owner), reinterpret_cast<const uint8_t*>(name.c_str()), name.length()); }

static void setAge(long a) { app.settings.v27.age = uint8_t(a >= 1 && a <= 3 ? a : 0); }
// The cat itself tells a child or teenager about the diary, and asks. An adult who turns it on knows.
static void setDiary(bool on) { app.settings.v27.diary = !on ? 2 : app.settings.v27.age == 3 ? 1 : 0; app.settings.v27.asked = 0; }

static void postSetup() {
  if (app.settings.setupDone) return reply(false, "Already set up", 403);
  String pw = server.arg("password"), ssid = server.arg("ssid"), pass = server.arg("pass");
  if (pw.length() < 8 || pw.length() > 64) return reply(false, "Choose a password of 8 to 64 characters");
  if (ssid.length() > 32 || (pass.length() && (pass.length() < 8 || pass.length() > 64)))
    return reply(false, "WiFi passwords are 8 to 64 characters");
  Settings& s = app.settings;
  store::setPassword(s, pw.c_str());
  snprintf(s.ssid, sizeof(s.ssid), "%s", ssid.c_str());
  snprintf(s.pass, sizeof(s.pass), "%s", pass.c_str());
  if (s.board == Settings::kAutoBoard) s.board = uint8_t(app.board);
  s.v4.noJoin = flag("noJoin") || !ssid.length();
  if (s.v4.noJoin) s.pass[0] = 0;
  setOwner(server.arg("owner"));
  setAge(server.arg("age").toInt());
  setDiary(flag("diary"));
  s.setupDone = true;
  store::saveSettings(s);
  newSession();
  reply(true, "All set. " PRODUCT_NAME " is going on guard.");
  app.closePortalSoon(2500);
  app.useNewWifi();
}

static void postLogin() {
  if (badLogins >= 5 && !due(millis(), lockedUntil)) return reply(false, "Too many tries. Wait a minute.", 429);
  if (!app.settings.setupDone || !store::checkPassword(app.settings, server.arg("password").c_str())) {
    badLogins++;
    if (badLogins >= 5) lockedUntil = millis() + 60000;
    return reply(false, "Wrong password", 401);
  }
  badLogins = 0;
  newSession();
  reply(true, "Welcome back");
}
static void postLogout() { token[0] = 0; reply(true, "Signed out"); }

static void postPassword() {
  String n = server.arg("new");
  if (!store::checkPassword(app.settings, server.arg("old").c_str())) return reply(false, "Your current password is wrong");
  if (n.length() < 8 || n.length() > 64) return reply(false, "Choose a password of 8 to 64 characters");
  store::setPassword(app.settings, n.c_str());
  store::saveSettings(app.settings);
  newSession();
  reply(true, "Password changed");
}

static void securityJson(Json& j, const Security& s) {
  j.str("security", s.sae ? (s.psk ? "WPA3 and WPA2" : "WPA3") : s.rsn ? "WPA2" : s.wpa ? "WPA (old)" : s.privacy ? "WEP (broken)" : "None")
   .str("pmf", s.pmfRequired ? "required" : s.pmfCapable ? "optional" : "off").yes("wps", s.wps).yes("tkip", s.tkip);
}

static void getNetworks() {
  Json j;
  j.stream();
  j.obj().yes("scanning", radio::scanning()).list("items");
  const ApRecord* a = app.wifi.aps();
  for (int i = 0; i < WifiDetector::kMaxAps; i++) {
    if (!a[i].used || a[i].hidden || millis() - a[i].lastSeen > 600000) continue;
    j.obj().mac("mac", a[i].bssid).str("ssid", a[i].ssid).num("rssi", a[i].rssi).num("channel", a[i].channel).num("ago", ago(a[i].lastSeen));
    securityJson(j, a[i].sec);
    const char* brand = brandOf(a[i].bssid);
    j.str("maker", brand ? brand : "");
    const char* cam = flockWifi(a[i].bssid, a[i].ssid) ? "Flock Safety" : cameraMaker(a[i].bssid);
    j.str("camera", cam ? cam : cameraSsid(a[i].ssid) ? "Camera hotspot" : "")
     .yes("mine", app.wifi.trusted().has(a[i].bssid)).str("list", kindName(app.lists.find(a[i].bssid))).close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void getBluetooth() {
  Json j;
  j.stream();
  j.obj().yes("ok", app.btOk).list("items");
  const BleRecord* r = app.ble.records();
  for (int i = 0; i < BleDetector::kMax; i++) {
    if (!r[i].near(millis()) || around::repeated(i)) continue;
    char title[40];
    bleTitle(r[i], title, sizeof(title));
    j.obj().mac("mac", r[i].mac).str("name", r[i].name).str("title", title).str("kind", r[i].kind == BleKind::PopUp ? "" : bleKindName(r[i].kind)).yes("tracker", isTracker(r[i].kind)).yes("camera", isCamera(r[i].kind))
     .yes("classic", r[i].source == Source::Classic).num("rssi", r[i].strength.value()).yes("far", r[i].strength.far()).num("ago", ago(r[i].lastSeen))
     .num("near", long(r[i].minutes())).str("list", kindName(app.lists.find(r[i].mac)))
     .str("label", nameFor(r[i].mac)).close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void getDevices() {
  Json j;
  j.stream();
  j.obj().yes("scanning", app.lanScanning()).yes("online", radio::online()).list("items");
  LanHost* h = app.lan.hosts();
  for (int i = 0; i < LanDetector::kMaxHosts; i++) {
    if (!h[i].used || h[i].hidden) continue;
    char ip[16]; ipStr(h[i].ip, ip);
    const char* cam = cameraMaker(h[i].mac);
    char title[40];
    lanTitle(h[i], h[i].mac == app.lan.gatewayMac(), title, sizeof(title));
    const char* brand = brandOf(h[i].mac);
    j.obj().mac("mac", h[i].mac).str("ip", ip).str("title", title).str("maker", brand ? brand : "").num("ago", ago(h[i].lastSeen))
     .str("camera", cam ? cam : h[i].rtsp ? "Streams video" : "").yes("router", h[i].mac == app.lan.gatewayMac())
     .str("list", kindName(app.lists.find(h[i].mac))).str("label", nameFor(h[i].mac)).close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void postScan() {
  String t = server.arg("type");
  if (t == "wifi") radio::scan();
  else if (t == "bluetooth") app.startBluetoothScan();
  else if (t == "lan") {
    if (!radio::online()) return reply(false, PRODUCT_NAME " is not on your WiFi yet");
    app.startLanScan();
  } else return reply(false, "Unknown scan");
  reply(true, "Scanning");
}

static void getSweep() {
  const sweep::Result& s = sweep::result();
  Json j;
  j.obj().yes("running", sweep::running()).num("percent", sweep::percent()).str("step", sweep::running() ? sweep::stepName(sweep::step()) : "").yes("done", !sweep::running() && sweep::recent());
  if (!sweep::running() && sweep::recent()) {
    char text[128];
    sweep::verdict(text, sizeof(text));
    j.yes("clean", s.clean()).str("verdict", text).yes("home", s.home).str("tip", s.wifiTip).num("attacks", s.attacks).list("items");
    // Only what is worth a look. The other scans show the rest.
    around::each([](const around::Item& i, void* v) {
      if (i.group >= around::OtherBluetooth || i.ownerNear) return;
      const ListEntry* l = app.lists.match(i.mac, i.group == around::Flippers ? i.name : nullptr);
      if (l && l->kind == ListKind::Allow) return;
      static_cast<Json*>(v)->obj().mac("mac", i.mac).str("name", i.name).str("type", around::title(i.group)).num("rssi", i.rssi).yes("hunt", true).num("topic", int(i.topic)).close('}');
    }, &j);
    j.close(']');
  }
  j.close('}');
  sendJson(j);
}
static void postSweep() { sweep::start(); reply(true, "Sweeping. This takes about 40 seconds."); }

static void getAlerts() {
  Json j;
  j.stream();
  j.obj().list("items");
  for (int i = 0; i < app.alerts.count(); i++) {
    const Alert& a = app.alerts.at(i);
    const ThreatInfo& t = threatInfo(a.ev.threat);
    j.obj().num("id", long(a.id)).str("title", t.title).str("detail", a.ev.detail).str("advice", t.advice).yes("critical", t.critical)
     .yes("open", a.open).num("ago", ago(a.at)).num("repeats", a.repeats).num("rssi", a.ev.rssi).num("actions", actionsFor(a.ev)).num("topic", int(topicOf(a.ev.threat)));
    if (!a.ev.mac.isZero()) j.mac("mac", a.ev.mac);
    j.close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void postAct() {
  uint32_t id = uint32_t(server.arg("id").toInt());
  int action = server.arg("action").toInt();
  const Alert* a = app.alerts.byId(id);
  if (!a) return reply(false, "That alert is gone");
  if (action == 0) { app.alerts.close(id); return reply(true, "Dismissed"); }
  if (!(actionsFor(a->ev) & action) || (action & (action - 1))) return reply(false, "Not possible for this alert");
  if (action == ActLearn || action == ActDetails) return reply(false, "Not possible for this alert");
  reply(true, app.act(id, Action(action)));
}

static void getLists() {
  Json j;
  j.stream();
  j.obj().list("items");
  for (int i = 0; i < app.lists.size(); i++) {
    const ListEntry& e = app.lists.at(i);
    j.obj().mac("mac", e.mac).str("name", e.name).str("list", kindName(e.kind)).yes("byName", e.flags & ByName).yes("warn", e.flags & Warn);
    if (const LogEntry* l = app.log.find(e.mac)) {
      j.str("what", l->what).str("type", l->source == Source::Lan ? "On your WiFi" : l->source == Source::Wifi ? "WiFi network" : "Bluetooth")
       .num("best", l->best).num("last", l->last).num("visits", l->visits).num("first", long(l->first)).num("seen", long(l->seen));
    }
    j.close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void postLists() {
  Mac m;
  if (!Mac::parse(server.arg("mac").c_str(), m) || m.isZero() || m.isBroadcast()) return reply(false, "Type the address like A1:B2:C3:D4:E5:F6");
  String k = server.arg("list");
  if (k == "none") { app.forget(m); return reply(true, "Removed"); }
  ListKind kind = k == "allow" ? ListKind::Allow : k == "save" ? ListKind::Save : k == "block" ? ListKind::Block : ListKind::None;
  if (kind == ListKind::None) return reply(false, "Unknown list");
  if (kind == ListKind::Block && m == app.lan.gatewayMac()) return reply(false, "That is your router. Blocking it would cut " PRODUCT_NAME " off.");

  Event e;  // what MochiGuard knows about it, for the log
  e.mac = m;
  bool flipper = false;
  char given[21];
  cleanText(given, sizeof(given), reinterpret_cast<const uint8_t*>(server.arg("name").c_str()), server.arg("name").length());
  if (const BleRecord* r = app.ble.find(m)) {
    e.source = r->source; e.rssi = r->rssi;
    char title[40];
    bleTitle(*r, title, sizeof(title));
    snprintf(e.name, sizeof(e.name), "%.20s", title);
    flipper = r->kind == BleKind::Flipper;
    if (flipper) e.threat = Threat::Flipper;
    else if (isTracker(r->kind)) e.threat = Threat::Tracker;
  } else if (const ApRecord* a = app.wifi.findAp(m)) {
    e.source = Source::Wifi; e.rssi = a->rssi; e.channel = a->channel;
    snprintf(e.name, sizeof(e.name), "%.20s", a->ssid);
  } else {
    e.source = Source::Lan;
    if (const LanHost* h = app.lan.find(m)) { char title[40]; lanTitle(*h, false, title, sizeof(title)); snprintf(e.name, sizeof(e.name), "%.20s", title); }
  }
  if (!e.name[0]) snprintf(e.name, sizeof(e.name), "%s", given);
  uint8_t flags = uint8_t((flag("warn") ? Warn : 0) | (flipper && e.name[0] ? ByName : 0));
  if (const ListEntry* old = app.lists.match(m, nullptr)) flags |= old->flags & ByName;
  if (!app.keep(e, kind, given[0] ? given : e.name, flags)) return reply(false, "The list is full. Remove something first.");
  reply(true, kind == ListKind::Allow ? "Allowed" : kind == ListKind::Save ? "Saved to your log" : "Blocked");
}

// Turns the "tell me when it returns" choice on or off, keeping the log as it is.
static void postWarn() {
  Mac m;
  const ListEntry* l = Mac::parse(server.arg("mac").c_str(), m) ? app.lists.match(m, nullptr) : nullptr;
  if (!l) return reply(false, "That device is no longer on a list");
  ListEntry e = *l;
  bool on = flag("warn");
  app.lists.set(m, e.kind, e.name, uint8_t(on ? e.flags | Warn : e.flags & ~Warn));
  app.listsChanged();
  reply(true, on ? PRODUCT_NAME " will tell you when it returns" : PRODUCT_NAME " will log it quietly");
}

static void postHunt() {
  Mac m;
  around::Item it;
  if (!Mac::parse(server.arg("mac").c_str(), m) || !around::find(m, it))
    return reply(false, PRODUCT_NAME " can't hear that one now. It is out of range, switched off, or has changed its address since.");
  if (it.source == Source::Lan && !radio::online()) return reply(false, PRODUCT_NAME " has to be on your WiFi to follow this one.");
  reply(true, "Fox hunt is on " PRODUCT_NAME "'s screen now. This WiFi will close.");
  app.huntDevice(m);
}

// ---- the cat and the field guide ----

static void getCat() {
  const mc::Pet& c = yoru::pet;
  static const char* const feelings[] = {"I feel great!", "I'm happy you're here!", "I'm hungry.", "I need a wash.", "I'm bored. Play with me?", "I'm tired.", "Zzz...", "I feel poorly.", "I'm cross, so I'm not guarding. Feed me, wash me and play with me.", "Something broke and I'm sulking. Play with me?"};
  Json j;
  j.stream();
  j.obj().str("name", c.name()).str("stage", Pet::stageName(c.stage())).num("grown", c.stage()).num("xp", long(c.xp())).num("next", long(c.nextAt())).num("percent", c.growth())
   .str("says", feelings[std::min(9, int(c.feeling()))]).num("nameAt", c.nameIndex()).num("coat", c.coat()).num("fit", c.fit() != Pet::kAuto && !fitsStage(c.fit(), c.stage()) ? 1 : c.fit()).num("theme", c.theme())
   .yes("always", c.always()).str("owner", app.settings.v25.owner).num("age", app.settings.v27.age).num("diary", app.settings.v27.diary).yes("hidden", app.settings.v18.hidden).yes("card", player::ready())
   .num("wifi", c.level(false)).num("bluetooth", c.level(true)).num("days", long(c.daysTogether())).num("friends", c.friends()).num("learned", app.team.learnedCount()).num("lessons", int(Topic::Count)).list("needs");
  for (int i = 0; i < int(Need::Count); i++) { j.comma(); j.raw(String(c.need(Need(i))).c_str()); }
  j.close(']').list("names");
  for (int i = 0; i < kNameCount; i++) { j.comma(); j.quoted(petName(i, CAT_DOG(false, true))); }
  j.close(']').list("coats");
  for (int i = 0; i < cast::kCoats; i++) { j.comma(); j.quoted(cast::kCoat[i].name); }
  j.close(']').list("fits");
  for (int i = 1; i < CAT_DOG(cast::kFits, cast::kCollarAt + cast::kCollars); i++) { j.comma(); char t[24] = ""; if (isCollar(i)) snprintf(t, sizeof(t), "%s collar", cast::kCollar[unsigned(i - cast::kCollarAt) % cast::kCollars].name); j.quoted(t[0] ? t : fitsStage(i, c.stage()) ? cast::kFit[i] : ""); }  // an empty name: not for a cat of this size
  j.close(']').list("themes");
  for (int i = 0; i < cast::kThemes; i++) { j.comma(); j.quoted(cast::kTheme[i].name); }
  j.close(']').close('}');
  sendJson(j);
}

static void postCat() {
  mc::Pet& c = yoru::pet;
  int v = server.arg("value").toInt();
  String what = server.arg("what");
  const char* text = "Saved";
  if (what == "name" && v >= 0 && v < kNameCount) { c.rename(v); text = "What a lovely name!"; }
  else if (what == "coat" && v >= 0 && v < cast::kCoats) { c.dress(v, c.fit()); text = CAT_DOG("New fur!", "Hello, you!"); }
  else if (what == "fit" && ((v > 0 && fitsStage(v, c.stage())) || v == Pet::kAuto)) { c.dress(c.coat(), v); text = "Looking good!"; }
  else if (what == "theme" && ((v >= 0 && v < cast::kThemes) || v == Pet::kAuto)) { c.decorate(v); yoru::paint(); text = "Nice place!"; }
  else if (what == "always") { c.setAlways(v); text = v ? "It guards whatever happens" : "It stops guarding when it is badly neglected"; }
  else if (what == "owner") { setOwner(server.arg("value")); store::saveSettings(app.settings); text = "I'll remember that!"; }
  else if (what == "age") { setAge(v); store::saveSettings(app.settings); text = "Saved"; }
  else if (what == "diary") { setDiary(v); store::saveSettings(app.settings); text = !v ? "The diary is off" : app.settings.v27.diary ? "The diary is on" : "The " PET " will explain it and ask"; }
  else if (what == "forget") { if (!card::eraseDiary()) return reply(false, "The memory card can't be read right now"); text = "The diary is deleted"; }
  else if (what == "hidden") { app.settings.v18.hidden = v; store::saveSettings(app.settings); text = v ? "Other Sentries can't see it" : "Other Sentries can see it"; }
  else return reply(false, "Unknown choice");
  yoru::save();
  reply(true, text);
}

// The cat's still picture as a BMP, drawn on the spot.
static void getPicture() {
  art::Look l = app.look();
  l.mood = Mood::Happy;
  int size = server.hasArg("small") ? 128 : 200;
  uint8_t h[70] = {'B', 'M'};
  auto put = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) h[at + i] = uint8_t(v >> (8 * i)); };
  uint32_t bytes = uint32_t(size) * uint32_t(size) * 2;
  put(2, bytes + sizeof(h) - 4); put(10, 66); put(14, 40); put(18, uint32_t(size)); put(22, uint32_t(-size));  // top row first
  h[26] = 1; h[28] = 16; put(30, 3); put(34, bytes); put(54, 0xF800); put(58, 0x07E0); put(62, 0x001F);
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(66 + bytes);
  server.send(200, "image/bmp", "");
  server.sendContent(reinterpret_cast<const char*>(h), 66);
  // Sixteen rows at a time, because many small packets are slow.
  struct Block { uint16_t px[200 * 16]; int held; };
  std::unique_ptr<Block> block(new (std::nothrow) Block);
  if (block) block->held = 0;
  bool ok = block && art::rows(size, l, 0x212C52u, [](const uint16_t* px, int w, int, void* v) {
    Block& b = *static_cast<Block*>(v);
    memcpy(b.px + b.held, px, size_t(w) * 2);
    b.held += w;
    if (b.held + w > 200 * 16) { server.sendContent(reinterpret_cast<const char*>(b.px), size_t(b.held) * 2); b.held = 0; }
  }, block.get());
  if (ok && block->held) server.sendContent(reinterpret_cast<const char*>(block->px), size_t(block->held) * 2);
  if (!ok) server.client().stop();
}

static void getGuide() {
  Json j;
  j.stream();
  j.obj().list("items");
  library::Use card;
  std::unique_ptr<LessonText> held(new LessonText);
  LessonText& l = *held;
  for (int i = 0; i < int(Topic::Count); i++) {
    l.load(Topic(i));
    j.obj().num("id", i).str("title", lesson(Topic(i)).title).yes("attack", lesson(Topic(i)).attack).yes("met", app.team.met(Topic(i))).yes("learned", app.team.learned(Topic(i))).list("parts");
    for (auto* p : l.part) { j.comma(); j.quoted(p); }
    j.close(']').str("question", l.question).list("answers");
    for (auto* a : l.answer) { j.comma(); j.quoted(a); }
    j.close(']').close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void postQuiz() {
  int i = server.arg("topic").toInt();
  if (i < 0 || i >= int(Topic::Count) || !server.hasArg("answer")) return reply(false, "Unknown question");
  std::unique_ptr<LessonText> held(new LessonText);
  LessonText& l = *held;
  if (!l.load(Topic(i))) return reply(false, "The questions are on the memory card, in the file words.pak");
  if (server.arg("answer").toInt() != l.right) return reply(false, "Not quite. Read it again and have another go.");
  char text[200];
  int won = app.team.learn(Topic(i));
  if (won) { store::saveTeam(app.team); snprintf(text, sizeof(text), "That's right! %s %s learned something new!", l.because, yoru::pet.name()); yoru::did(Mission::Learn); }
  else snprintf(text, sizeof(text), "That's right! %s", l.because);
  reply(true, text);
}

static void getSettings() {
  const Settings& s = app.settings;
  static const long spare = long(ESP.getFreeSketchSpace()) - long(ESP.getSketchSize());  // slow, so asked once
  Json j;
  j.obj().num("version", firmwareVersion()).num("minutes", long(esp_timer_get_time() / 60000000)).num("heap", long(ESP.getFreeHeap())).str("heapWhen", lowestDuring()).num("heapLow", long(ESP.getMinFreeHeap())).num("flashFree", spare).num("sensitivity", s.sensitivity).num("trackerMinutes", s.trackerMinutes).yes("alertNew", s.alertNew)
   .num("brightness", s.brightness).yes("shield", s.shield).str("ssid", s.ssid).yes("noJoin", s.v4.noJoin || !s.ssid[0])
   .yes("speaker", sound::possible()).num("sound", s.v4.sound).yes("loud", s.v4.loud).yes("huntTicks", s.v4.huntTicks)
   .yes("quiet", s.v4.quiet).num("quietFrom", s.v4.quietFrom).num("quietTo", s.v4.quietTo).yes("pinned", !s.pinned.isZero()).str("chip", screenChip()).str("board", kBoards[app.board].label)
   .yes("resistive", app.screen.hasTouch() && (kBoards[app.board].touch == TouchType::ResistiveOwnBus || kBoards[app.board].touch == TouchType::ResistiveShared))
   .list("threats");
  for (int i = 0; i < int(Threat::Count); i++) {
    const ThreatInfo& t = threatInfo(Threat(i));
    j.obj().num("id", i).str("title", t.title).yes("on", !(s.muted >> i & 1)).close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void postSettings() {
  Settings& s = app.settings;
  s.sensitivity = uint8_t(constrain(server.arg("sensitivity").toInt(), 0, 2));
  s.trackerMinutes = uint8_t(constrain(server.arg("trackerMinutes").toInt(), 2, 60));
  s.brightness = uint8_t(constrain(server.arg("brightness").toInt(), 10, 255));
  s.alertNew = flag("alertNew");
  s.shield = flag("shield");
  s.v4.sound = uint8_t(constrain(server.arg("sound").toInt(), 0, 2));
  s.v4.loud = flag("loud");
  s.v4.huntTicks = flag("huntTicks");
  s.v4.quiet = flag("quiet");
  s.v4.quietFrom = uint8_t(constrain(server.arg("quietFrom").toInt(), 0, 23));
  s.v4.quietTo = uint8_t(constrain(server.arg("quietTo").toInt(), 0, 23));
  if (!flag("pinned")) s.pinned = Mac();
  s.muted = uint32_t(strtoul(server.arg("muted").c_str(), nullptr, 10));
  store::saveSettings(s);
  app.applySentrySettings();
  reply(true, "Saved");
}

static void postWifi() {
  String ssid = server.arg("ssid"), pass = server.arg("pass");
  bool noJoin = flag("noJoin");
  if ((!ssid.length() && !noJoin) || ssid.length() > 32 || (pass.length() && (pass.length() < 8 || pass.length() > 64)))
    return reply(false, "Check the WiFi name and password");
  snprintf(app.settings.ssid, sizeof(app.settings.ssid), "%s", ssid.c_str());
  snprintf(app.settings.pass, sizeof(app.settings.pass), "%s", pass.c_str());
  app.settings.v4.noJoin = noJoin;
  if (noJoin) app.settings.pass[0] = 0;
  reply(true, noJoin ? "No-WiFi mode is on. " PRODUCT_NAME " listens on every channel once this portal closes."
                     : "Joining. Your phone may drop off " PRODUCT_NAME "'s WiFi for a moment.");
  app.useNewWifi();
}

static void postRelearn() {
  reply(true, "Learning your network again for 10 minutes");
  app.useNewWifi();
}

static void getHealth() {
  Json j;
  const ApRecord* a = app.wifi.findAp(radio::connectedBssid());
  j.obj().yes("known", a != nullptr);
  if (a) { j.str("ssid", a->ssid); securityJson(j, a->sec); }
  j.close('}');
  sendJson(j);
}

static void getJournal() {
  Json j;
  j.stream();
  j.obj().num("keeps", Journal::kMax).list("items");
  for (int i = 0; i < app.journal.size(); i++) {
    const JournalEntry& e = app.journal.at(i);
    j.obj().str("title", e.threat < Threat::Count ? threatInfo(e.threat).title : "").yes("critical", e.threat < Threat::Count && threatInfo(e.threat).critical)
     .str("name", e.name).num("rssi", e.rssi).num("at", long(e.when())).num("times", e.times()).yes("hunt", e.huntable());
    if (!e.mac.isZero()) j.mac("mac", e.mac);
    j.close('}');
  }
  j.close(']').close('}');
  sendJson(j);
}

static void postOff() { reply(true, "Powering off. Wait for " PRODUCT_NAME "'s screen to say it is safe to unplug."); app.powerOffSoon(800); }
static void postTurn() { app.turnScreen(); reply(true, "Turned"); }

// The phone knows the time even when MochiGuard has no internet.
static void postTime() {
  uint32_t t = strtoul(server.arg("t").c_str(), nullptr, 10);
  if (t > 1700000000 && time(nullptr) < 1700000000) { timeval v = {time_t(t), 0}; settimeofday(&v, nullptr); }
  int tz = constrain(server.arg("tz").toInt(), -720, 840);
  if (server.hasArg("tz") && tz != app.settings.v4.tzMinutes) { app.settings.v4.tzMinutes = int16_t(tz); store::saveSettings(app.settings); }
  reply(true, "Thanks");
}

static void postDone() { reply(true, "Closing the portal. " PRODUCT_NAME " stays on guard."); app.closePortalSoon(1500); }
static void postBeep() { app.testSound(); reply(true, "Listen for the alarm"); }

static void getCard() {
  const card::State& c = card::check();
  Json j;
  j.obj().yes("possible", c.possible).yes("present", c.present).yes("full", c.full).num("bytes", long(c.bytes)).num("freeMb", long(c.freeMb)).num("found", long(c.found)).close('}');
  sendJson(j);
}

static void getCardLog() {
  card::flush();
  uint32_t left = 0;
  bool found = server.hasArg("found");
  if (!card::open(left, found)) return reply(false, "There is no log on the card yet", 404);
  server.sendHeader("Content-Disposition", found ? "attachment; filename=" PRODUCT_FILE "-found.csv" : "attachment; filename=" PRODUCT_FILE "-log.csv");
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(left);
  server.send(200, "text/csv", "");
  static uint8_t buf[1024];
  while (left && server.client().connected()) {
    int n = card::read(buf, int(std::min<uint32_t>(left, sizeof(buf))));
    if (n <= 0) break;
    server.sendContent(reinterpret_cast<const char*>(buf), size_t(n));
    left -= uint32_t(n);
  }
  card::close();
}

// The new program arrives in pieces, before any normal handler runs, so this checks who is sending.
static bool updateAllowed = false;
static void receiveUpdate() {
  if (!server.hasRaw()) return;  // sent as a form, which is not how the page does it
  HTTPRaw& raw = server.raw();
  if (raw.status == RAW_START) {
    updateAllowed = viaHotspot() && server.header("X-Sentry") == "1" && signedIn();
    if (viaHome()) {
      String c = server.header("X-Code");
      updateAllowed = c.length() == 8 && sameSecret(c.c_str(), updCode, 8);
      if (!updateAllowed) updWrong++;
    }
    if (updateAllowed) update::start();
    return;
  }
  if (!updateAllowed) return;
  lastUse = millis();
  if (raw.status == RAW_ABORTED) {
    bool begun = update::started();
    update::cancel();
    updateAllowed = false;
    if (begun) app.restartSoon(500);  // Bluetooth was switched off to make room
  } else if (raw.status == RAW_WRITE) {
    bool before = update::started();
    update::write(raw.buf, raw.currentSize);
    if (!before && update::started()) ui::message(app.screen.gfx(), "Updating", "Keep me plugged in. This takes about a minute, then I restart.", 0xE8A33Du);
  }
}
// A card file, a piece at a time, so that the sentry keeps listening in between.
static const char* packWrong = nullptr;
static bool packOpen = false;
static void receivePack() {
  if (!server.hasRaw()) return;
  HTTPRaw& raw = server.raw();
  if (raw.status == RAW_START) {
    packOpen = false;
    packWrong = "Sign in again";
    if (!viaHotspot() || server.header("X-Sentry") != "1" || !signedIn()) return;
    lastUse = millis();
    player::release();
    packWrong = card::takeIn(server.header("X-Number").toInt(), uint32_t(strtoul(server.header("X-At").c_str(), nullptr, 10)), uint32_t(strtoul(server.header("X-Total").c_str(), nullptr, 10)));
    packOpen = !packWrong;
  } else if (!packOpen) return;
  else if (raw.status == RAW_WRITE) packin::feed(raw.buf, raw.currentSize);
  else if (raw.status == RAW_ABORTED) { card::stopTaking(); packOpen = false; }
}
static void postPack() {
  bool done = false;
  if (packOpen) packWrong = card::tookIn(done);
  else if (!packWrong) packWrong = "No file arrived";
  packOpen = false;
  if (done) { player::test(); library::find(); }
  Json j;
  j.obj().yes("ok", !packWrong).yes("done", done).num("have", long(packin::have())).str("message", packWrong ? packWrong : done ? "The card file is in" : "").close('}');
  packWrong = nullptr;
  sendJson(j);
}
static void postUpdate() {
  if (!updateAllowed) return reply(false, "No file arrived");
  updateAllowed = false;
  bool begun = update::started();
  const char* problem = update::finish();
  if (problem) { reply(false, problem); if (begun) app.restartSoon(3000); return; }
  char text[80];
  snprintf(text, sizeof(text), "Version %d is in. " PRODUCT_NAME " is restarting with your settings.", update::newVersion());
  reply(true, text);
  app.restartSoon(1500);
}

// Home WiFi, "/": only this. Everything else MochiGuard has stays on its own hotspot.
static void sendUpdatePage() {
  static const char page[] PROGMEM = R"PAGE(<!DOCTYPE html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Update )PAGE" PRODUCT_NAME R"PAGE(</title>
<style>body{background:#101820;color:#f6f1e8;font:18px/1.5 system-ui,sans-serif;max-width:480px;margin:0 auto;padding:16px}input,button{font:inherit;width:100%;box-sizing:border-box;padding:12px;margin:4px 0 16px;border-radius:14px;border:1px solid #43566a;background:#0b1219;color:inherit}button{background:linear-gradient(#ffc566,#eda038);border:0;color:#141a21;font-weight:700}progress{width:100%}</style>
<h1>Update )PAGE" PRODUCT_NAME R"PAGE(</h1><p>Your settings and lists are kept. Keep )PAGE" PRODUCT_NAME R"PAGE( plugged in.</p>
<label for="c">Code on )PAGE" PRODUCT_NAME R"PAGE('s screen</label><input id="c" inputmode="numeric" maxlength="8" autocomplete="off">
<label for="f">)PAGE" PRODUCT_NAME R"PAGE( file ()PAGE" PRODUCT_FILE R"PAGE(-cyd.bin)</label><input id="f" type="file">
<button id="b">Update</button><progress id="p" max="100" value="0" hidden></progress><p id="m" role="status"></p>
<script>const $=i=>document.getElementById(i);if(/^#\d{8}$/.test(location.hash))$('c').value=location.hash.slice(1);$('b').onclick=()=>{const f=$('f').files[0],c=$('c').value.trim();if(!/^\d{8}$/.test(c)){$('m').textContent='Type the 8 numbers from the screen';return}if(!f){$('m').textContent='Choose the )PAGE" PRODUCT_NAME R"PAGE( file first';return}
const x=new XMLHttpRequest();x.open('POST','/api/update');x.setRequestHeader('X-Sentry','1');x.setRequestHeader('X-Code',c);x.setRequestHeader('Content-Type','application/octet-stream');$('b').disabled=true;$('p').hidden=false;$('m').textContent='Sending. This takes about a minute.';
x.upload.onprogress=e=>$('p').value=e.loaded/e.total*100;x.onload=()=>{let m=')PAGE" PRODUCT_NAME R"PAGE( did not answer';try{m=JSON.parse(x.responseText).message}catch(e){}$('m').textContent=m;$('b').disabled=x.status===200;$('p').hidden=true};x.onerror=()=>{$('m').textContent='The connection dropped. Check the code and the page address on the screen, then try again.';$('b').disabled=false;$('p').hidden=true};x.send(f)}</script></html>)PAGE";
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Frame-Options", "DENY");
  server.sendHeader("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; base-uri 'none'; form-action 'none'");
  server.send_P(200, "text/html", page);
}

static void postCalibrate() { reply(true, "Look at " PRODUCT_NAME "'s screen and touch each arrow"); app.calibrateSoon(); }

static void postReset() {
  String w = server.arg("what");
  if (w == "restart") { reply(true, "Restarting"); app.restartSoon(500); return; }
  if (w == "lists") { app.lists.clear(); app.log.clear(); app.listsChanged(); store::saveLog(app.log); return reply(true, "Your lists are empty now"); }
  if (w == "found") { app.clearLog(); around::clear(); return reply(true, "Log and found devices cleared"); }
  if (w == "log") { app.clearLog(); return reply(true, "Log cleared"); }
  if (w == "card") return card::erase() ? reply(true, "The card's log is deleted") : reply(false, PRODUCT_NAME " cannot read a card");
  if (w == "alerts") { app.alerts.clear(); return reply(true, "Alert history cleared"); }
  if (w == "factory") {
    if (!store::checkPassword(app.settings, server.arg("password").c_str())) return reply(false, "Wrong password");
    store::wipe();
    app.wiped = true;
    reply(true, "Everything is erased. " PRODUCT_NAME " is starting fresh.");
    app.restartSoon(500);
    return;
  }
  reply(false, "Unknown reset");
}

static void sendPage() {
  if (viaHome()) return sendUpdatePage();
  if (!viaHotspot()) { server.send(403, "text/plain", "Use " PRODUCT_NAME "'s own WiFi"); return; }
  lastUse = millis();
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("X-Frame-Options", "DENY");
  server.sendHeader("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; img-src 'self'; font-src data:; base-uri 'none'; form-action 'none'");
  server.send_P(200, "text/html", reinterpret_cast<const char*>(kWebPage), kWebPageSize);
}

static void route() {
  static const char* wanted[] = {"Cookie", "X-Sentry", "X-Code", "X-At", "X-Total", "X-Number"};
  server.collectHeaders(wanted, 6);
  server.on("/", HTTP_GET, sendPage);
  on("/api/status", HTTP_GET, Anyone, getStatus);
  on("/api/login", HTTP_POST, Anyone, postLogin);
  on("/api/boards", HTTP_GET, SetupOrSignedIn, getBoards);
  on("/api/display", HTTP_POST, SetupOrSignedIn, postDisplay);
  on("/api/networks", HTTP_GET, SetupOrSignedIn, getNetworks);
  on("/api/scan", HTTP_POST, SetupOrSignedIn, postScan);
  on("/api/calibrate", HTTP_POST, SetupOrSignedIn, postCalibrate);
  on("/api/turn", HTTP_POST, SetupOrSignedIn, postTurn);
  on("/api/time", HTTP_POST, SetupOrSignedIn, postTime);
  on("/api/setup", HTTP_POST, SetupOrSignedIn, postSetup);
  on("/api/logout", HTTP_POST, SignedIn, postLogout);
  on("/api/password", HTTP_POST, SignedIn, postPassword);
  on("/api/bluetooth", HTTP_GET, SignedIn, getBluetooth);
  on("/api/devices", HTTP_GET, SignedIn, getDevices);
  on("/api/sweep", HTTP_GET, SignedIn, getSweep);
  on("/api/sweep", HTTP_POST, SignedIn, postSweep);
  on("/api/alerts", HTTP_GET, SignedIn, getAlerts);
  on("/api/act", HTTP_POST, SignedIn, postAct);
  on("/api/lists", HTTP_GET, SignedIn, getLists);
  on("/api/lists", HTTP_POST, SignedIn, postLists);
  on("/api/warn", HTTP_POST, SignedIn, postWarn);
  on("/api/hunt", HTTP_POST, SignedIn, postHunt);
  on("/api/cat", HTTP_GET, SignedIn, getCat);
  on("/api/cat", HTTP_POST, SignedIn, postCat);
  on("/api/cat.bmp", HTTP_GET, SignedIn, getPicture);
  on("/api/guide", HTTP_GET, SignedIn, getGuide);
  on("/api/quiz", HTTP_POST, SignedIn, postQuiz);
  on("/api/settings", HTTP_GET, SignedIn, getSettings);
  on("/api/settings", HTTP_POST, SignedIn, postSettings);
  on("/api/wifi", HTTP_POST, SignedIn, postWifi);
  on("/api/relearn", HTTP_POST, SignedIn, postRelearn);
  on("/api/journal", HTTP_GET, SignedIn, getJournal);
  on("/api/done", HTTP_POST, SignedIn, postDone);
  on("/api/beep", HTTP_POST, SignedIn, postBeep);
  on("/api/card", HTTP_GET, SignedIn, getCard);
  on("/api/log.csv", HTTP_GET, SignedIn, getCardLog);
  server.on("/api/update", HTTP_POST, []() {
    if (!viaHome()) { if (allowed(SignedIn)) postUpdate(); return; }
    if (updateAllowed) return postUpdate();
    reply(false, "That is not the code on " PRODUCT_NAME "'s screen", 403);
  }, receiveUpdate);
  server.on("/api/pack", HTTP_POST, []() { if (allowed(SignedIn)) postPack(); }, receivePack);
  on("/api/off", HTTP_POST, SignedIn, postOff);
  on("/api/health", HTTP_GET, SignedIn, getHealth);
  on("/api/reset", HTTP_POST, SignedIn, postReset);
  // Phones test for internet access with odd addresses. Sending them here opens the page.
  server.onNotFound([]() {
    if (!viaHotspot()) { server.send(403, "text/plain", ""); return; }
    server.sendHeader("Location", kHome);
    server.send(302, "text/plain", "");
  });
}

void open() {
  closeUpdates();
  if (opened) return;
  if (!app.settings.setupDone) {
    snprintf(app.apKey, sizeof(app.apKey), PRODUCT_SETUP_PASSWORD);  // fixed, so setup works even if the screen does not
  } else {
    static const char kAlphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";  // no look-alikes
    for (int i = 0; i < 10; i++) app.apKey[i] = kAlphabet[esp_random() % (sizeof(kAlphabet) - 1)];
    app.apKey[10] = 0;
  }
  token[0] = 0;
  visited = false;
  radio::openHotspot(app.apName, app.apKey);
  if (!routed) { route(); routed = true; }
  server.begin();
  dns.start(53, "*", IPAddress(4, 3, 2, 1));
  lastUse = millis();
  opened = true;
}

void close() {
  if (!opened) return;
  dns.stop();
  server.stop();
  token[0] = 0;
  radio::closeHotspot();
  opened = false;
}

bool isOpen() { return opened; }

bool openUpdates() {
  if (opened || !WiFi.isConnected()) return false;
  if (updates) return true;
  snprintf(updCode, sizeof(updCode), "%08u", unsigned(esp_random() % 100000000u));
  snprintf(updUrl, sizeof(updUrl), "http://%s", WiFi.localIP().toString().c_str());
  token[0] = 0;
  updWrong = 0;
  updSince = millis();
  if (!routed) { route(); routed = true; }
  server.begin();
  updates = true;
  return true;
}
void closeUpdates() {
  if (!updates) return;
  updates = false;
  updCode[0] = 0;
  if (!opened) server.stop();
}
bool updatesOpen() { return updates; }
const char* updateAddress() { return updUrl; }
const char* updateCode() { return updCode; }
bool finished(uint32_t idleMs) {
  uint32_t now = millis();
  if (!opened) return false;
  if (radio::hotspotClients()) { visited = true; aloneSince = now; }
  return now - lastUse > idleMs || (visited && now - aloneSince > 30000);
}
void tick() {
  if (updates) {
    server.handleClient();
    if (updates && !updateAllowed && (updWrong >= 5 || millis() - updSince > kUpdatesMs || !WiFi.isConnected())) closeUpdates();
    return;
  }
  if (!opened) return;
  dns.processNextRequest();
  server.handleClient();
}

}  // namespace portal
