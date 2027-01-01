// MochiGuard: a WiFi and Bluetooth sentry for ESP32 CYD boards.
#include "core/name.h"
#include "core/warmth.h"
#include <Arduino.h>
#include <WiFi.h>
#include <driver/rtc_io.h>
#include <esp_mac.h>
#include <esp_sleep.h>

#include "app.h"
#include "around.h"
#include "bootguard.h"
#include "bt.h"
#include "card.h"
#include "core/firmware_file.h"
#include "core/clock.h"
#include "lan.h"
#include "portal.h"
#include "radio.h"
#include "player.h"
#include "sound.h"
#include "sweep.h"
#include "ui.h"
#include "update.h"
#include "yoru.h"
#include "friends.h"
#include "core/art.h"
#include "core/names.h"
#include "core/quiz.h"
#include "core/words.h"
#include "library.h"
#include <memory>

using namespace mc;

SET_LOOP_TASK_STACK_SIZE(12 * 1024);

App app;

enum class View { Home, Alert, Portal, Hunt, Message, Menu };
enum class Page { Main, You, Forget, Play, Games, Hunting, Mission, MyCat, Sounds, Board, Devices, Log, PowerOff, Launch, Around, Group, Detail, Remove, ClearLog, Guide, Lesson, Quiz, Tools, Channels, Mix, Radar, Settings, Always, Sweep, Results, Update, Game, Badges, Invite, CardFull, Net, Device, Door };
static Page page = Page::Main;
static int pageStart = 0;
static char inviteText[96];
// What the rows on screen stand for, and the one that was tapped.
struct Pick { Mac mac; char name[33] = {0}; char note[96] = {0}; bool hunt = false; Topic topic = Topic::Count; Event ev; int index = 0; uint32_t kin = 0; };
static Pick rowPick[8], picked;
static int rowCount = 0;
static Page backPage = Page::Main;
static int backStart = 0;
static around::Group group = around::Trackers;
static bool fromHome = false;  // the group page was opened from a counter
static uint32_t kin = 0;      // set while the devices behind one look-alikes row are listed
static int kinStart = 0;      // and the page that row was on
static bool tapHero = false;                // or whether it landed on the cat
static int tapTile = -1;                    // the counter on the home screen that the first tap landed on
static bool backToMenu = false;
static Page groupBack = Page::Around;
static NetCheck net;                       // the network check
static uint32_t netDone = 0;               // when a whole one was last finished
static Page deviceBack = Page::Net;        // where the report of a device was opened from. Launch: an alert
static int deviceStart = 0, door = 0;
static bool sweepHere = false;             // the running sweep was started on the board, so its results belong on screen
static Topic topic = Topic::Networks;      // the lesson on screen
static int lessonPart = 0, guideStart = 0;
static uint32_t learningAlert = 0;         // this alert waits while its lesson is read
static Page lessonBack = Page::Main;
static uint32_t drawnHash = 0;
static uint32_t menuUntil = 0, firstTapAt = 0, offAt = 0;
static constexpr uint32_t kDoubleTapMs = 400, kMenuMs = 60000, kLaunchMs = 10000;
static View view = View::Home;
static bool redraw = true;
static uint32_t messageUntil = 0, restartAt = 0, closeAt = 0, learnUntil = 0, focusUntil = 0;
static bool calibrate = false, wasOnline = false, sweepRunning = false;
static uint32_t btAt = 0;
static uint32_t shownAlert = 0, shownRepeats = 0;

static HuntTarget target;
static Warmth warmth;
static uint32_t onItUntil = 0;  // the sign that it is within reach
static bool onItTold = false;
static bool huntMoved = false;  // it changed its address on the way
enum class Guide : uint8_t { Live, Asked, Listen, On };  // Asked: it went quiet, shall I lead you back?
static Guide guide = Guide::Live;
static float area = -1, areaSlow = 0;  // how much this place is like where it was heard, in percent. -1: no telling
static uint32_t thereUntil = 0;         // the sign that this is about the place
static bool thereTold = false, ledBefore = false;
static int netsAround(Net* out, uint32_t now, uint32_t age);
static uint32_t huntFrom = 0, huntBefore = 0;  // when the hunt began, and how long before that it was heard

static constexpr uint32_t kLearnMs = 600000;       // first 10 minutes on a network
static constexpr uint32_t kBluetoothDelayMs = 4000;  // let WiFi settle first
static constexpr uint32_t kPortalIdleMs = 300000;  // hotspot closes itself after 5 quiet minutes

static void show(View v) { view = v; redraw = true; }

// ---- App ----

void App::applySentrySettings() {
  Sensitivity s = Sensitivity(settings.sensitivity);
  wifi.setSensitivity(s);
  lan.setSensitivity(s);
  ble.setSensitivity(s);
  ble.setTrackerMinutes(settings.trackerMinutes);
  lan.setAlertNew(settings.alertNew);
  alerts.setMuted(settings.muted);
  wifi.setHome(settings.ssid, settings.pass[0] != 0);
  wifi.setRoaming(settings.v4.noJoin || !settings.ssid[0]);
}

void App::listsChanged() {
  store::saveLists(lists);
  lan::setBlocked(lists);
}

static uint32_t clockNow() {
  time_t t = time(nullptr);
  return t > 1700000000 ? uint32_t(t) : 0;  // 0 until something has set the clock
}

bool App::keep(const Event& e, ListKind kind, const char* name, uint8_t flags) {
  // Make sure both have room first, so a device is never half saved.
  bool logged = kind != ListKind::Allow;
  if (logged && !log.find(e.mac) && log.size() == LogBook::kMax) return false;
  if (!lists.set(e.mac, kind, name, flags)) return false;
  if (logged) log.add(e, millis(), clockNow()); else log.remove(e.mac);
  listsChanged();
  store::saveLog(log);
  alerts.closeAllFor(e.mac, flags & ByName ? e.name : nullptr);
  return true;
}

void App::forget(const Mac& m) {
  lists.remove(m);
  log.remove(m);
  listsChanged();
  store::saveLog(log);
}

void App::clearLog() {
  card::flush();  // the memory card keeps everything
  journal.clear();
  alerts.clearClosed();
  store::saveJournal(journal);
  places.clear();
  places.changed();
  store::savePlaces(places);
}

void App::useNewWifi() {
  settings.learned = false;
  settings.gateway = Mac();
  settings.pinned = Mac();
  store::saveSettings(settings);
  wifi.trusted().clear();
  lan.known().clear();
  lan.reset();
  lan.setGatewayMac(Mac());
  store::saveTrusted(wifi.trusted());
  store::saveKnown(lan.known());
  learnUntil = 0;
  applySentrySettings();
  radio::join(settings);
}

const char* App::act(uint32_t id, Action action) {
  const Alert* found = alerts.byId(id);
  if (!found) return "That alert is gone";
  Event e = found->ev;  // copy: closing alerts changes the original
  static const char kFull[] = "Your lists are full. Remove something first.";
  const char* name = e.name[0] ? e.name : threatInfo(e.threat).title;
  // Flippers can change address, so remember their name as well.
  uint8_t flags = e.threat == Threat::Flipper && e.name[0] ? ByName : 0;
  switch (action) {
    case ActAllow:
      if (!keep(e, ListKind::Allow, name, flags)) return kFull;
      if (e.threat == Threat::ArpSpoof) {
        // The person says this is the router, for example after replacing it.
        settings.gateway = e.mac;
        lan.setGatewayMac(e.mac);
        store::saveSettings(settings);
        lan::setGateway(lan::gatewayIp(), e.mac);
      }
      if (e.threat == Threat::EvilTwin) { wifi.trusted().add(e.mac); store::saveTrusted(wifi.trusted()); }
      return flags ? "Saved as yours. " PRODUCT_NAME " stays quiet about this address and this name, even after a restart."
                   : "Allowed. " PRODUCT_NAME " will not warn you about this one again, even after a restart.";
    case ActAllowAll:
      settings.muted |= 1u << unsigned(e.threat);
      store::saveSettings(settings);
      applySentrySettings();
      alerts.closeAllOf(e.threat);
      return "No more alerts just because a Flipper Zero is near, including a stranger's. Attacks still raise alerts. "
             "Turn this back on in Settings.";
    case ActSnooze:
      alerts.snooze(e.threat, 3600000);
      return "Quiet about this for one hour. " PRODUCT_NAME " keeps watching.";
    case ActLearn: case ActDetails: return "";  // the screen and the web page show the lesson themselves
    case ActHunt: {
      HuntTarget t;
      t.source = e.source;
      t.mac = e.mac;
      t.channel = e.channel;
      if (e.source == Source::Lan) {
        if (!radio::online()) return "I have to be on your WiFi to follow this one.";
        if (const LanHost* h = lan.find(e.mac)) t.ip = h->ip;
      }
      t.forged = e.threat == Threat::Deauth || e.threat == Threat::DeauthNearby;
      t.tag = e.threat == Threat::Tracker || e.threat == Threat::TrackerFound;
      snprintf(t.name, sizeof(t.name), "%s", threatInfo(e.threat).title);
      if (const BleRecord* r = t.tag ? ble.find(e.mac) : nullptr) bleTitle(*r, t.name, sizeof(t.name));
      alerts.close(id);
      startHunt(t);
      return "Fox hunt is on " PRODUCT_NAME "'s screen now.";
    }
    case ActBlock:
      alerts.close(id);
      if (e.source == Source::Lan) {
        if (!keep(e, ListKind::Block, name, 0)) return kFull;
        return "Blocked. " PRODUCT_NAME " now ignores everything it sends. To take it off your WiFi, block it in your router too.";
      }
      // An attack over the air cannot be switched off, so make MochiGuard's own link harder to break.
      if (e.threat == Threat::EvilTwin || e.threat == Threat::WifiTheft) {
        keep(e, ListKind::Block, name, 0);
      }
      if (radio::online()) settings.pinned = radio::connectedBssid();
      settings.shield = true;
      store::saveSettings(settings);
      if (e.threat == Threat::Deauth || e.threat == Threat::WifiTheft) radio::join(settings);
      if (settings.v4.noJoin || !settings.ssid[0])
        return PRODUCT_NAME " is not on a WiFi network, so it cannot be knocked off. Turn WiFi off on your phone until this stops.";
      return "Shield up. " PRODUCT_NAME " now sticks to your real router and uses protected frames when the router offers them. "
             "Other devices need WPA3 or Protected Management Frames switched on in the router.";
  }
  return "";
}

void App::startHunt(const HuntTarget& t) {
  sweep::cancel();
  net.stop(lan::wire());
  target = t;
  // Routers and phones send much louder than a Flipper Zero, and most other gadgets somewhat.
  { const BleRecord* r = ble.find(t.mac); warmth.start(t.source == Source::Wifi || t.source == Source::Lan ? 20 : loudness(r ? r->kind : t.kind != BleKind::Other ? t.kind : t.tag ? BleKind::DultAway : BleKind::Other)); if (r) target.last = r->rssi; }
  onItUntil = 0; onItTold = false;
  huntFrom = millis();
  huntBefore = 0;
  around::Item it;
  if (around::find(t.mac, it)) huntBefore = it.ago / 1000;
  huntMoved = false;
  guide = Guide::Live; ledBefore = false; area = -1; thereUntil = 0; thereTold = false;
  if (const BleRecord* r = ble.find(t.mac); r && t.source == Source::Ble && isTracker(r->kind)) { target.tag = true; target.kind = r->kind; }
  yoru::did(Mission::Hunt);
  closeAt = millis() + (portal::isOpen() ? 1200 : 0);  // let the web page get its answer first
  if (!closeAt) closeAt = 1;
  radio::allowBackgroundScan(false);
  if (t.source == Source::Lan) radio::follow(t.mac);
  else if (t.source != Source::Wifi) { bt::focus(true); focusUntil = 0; bt::trail(t.source == Source::Ble); }
  show(View::Hunt);
  // Something heard a moment ago that isn't a tag, a phone for one, has no place noted yet. This is still about it.
  if (int8_t level = it.rssi ? it.rssi : target.last; t.source != Source::Lan && level && huntBefore < 60 && it.name[0] && !places.knows(t.mac)) {
    Net nets[WifiDetector::kMaxAps];
    places.hear(t.mac, level, huntFrom, nets, netsAround(nets, huntFrom, 75000));
  }
}

bool App::huntDevice(const Mac& m) {
  around::Item it;
  if (!around::find(m, it) || (it.source == Source::Lan && !radio::online())) return false;
  HuntTarget t;
  t.ip = it.ip;
  t.source = it.source;
  t.mac = m;
  // The router answers on its own network under a different address than the one it sends radio with.
  if (it.source == Source::Lan && m == lan.gatewayMac()) { t.source = Source::Wifi; t.mac = radio::connectedBssid(); it.channel = radio::channel(); }
  t.channel = it.channel;
  snprintf(t.name, sizeof(t.name), "%s", it.name);
  startHunt(t);
  return true;
}

// The still picture, for when there is no card and for the pages that show the cat in a corner.
art::Look App::look() const {
  art::Look l;
  l.stage = 3; l.hero = Hero::Knight;
  return l;
}

static void stopHunt() {
  radio::follow(Mac());
  radio::allowBackgroundScan(true);
  bt::trail(false);
  bt::focus(false);
  show(View::Home);
}

void App::startLanScan() { lan::startSweep(); sweepRunning = true; camerasChecked = false; }
bool App::lanScanning() const { return sweepRunning; }
void App::startBluetoothScan() { bt::focus(true); focusUntil = millis() + 20000; }
void App::closePortalSoon(uint32_t ms) { closeAt = millis() + ms; }
void App::powerOffSoon(uint32_t ms) { offAt = millis() + ms; }
void App::restartSoon(uint32_t ms) { restartAt = millis() + ms; }
void App::calibrateSoon() { calibrate = true; }
void App::turnScreen() {
  settings.rotation = (settings.rotation + 1) & 3;
  store::saveSettings(settings);
  screen.rotate(settings.rotation);
  if (view == View::Message) show(View::Portal);
  yoru::away();
  redraw = true;
}

// ---- fox hunt ----

// Tags change address so that strangers can't follow them, which used to leave a hunt listening for something that no longer
// existed. When the hunted one is quiet and just one other of its kind turned up since, that is most likely the same tag.
static void huntSample(int8_t rssi);
static void keepTrail(uint32_t now) {
  static uint32_t next = 0;
  if (view != View::Hunt || target.source != Source::Ble || int32_t(now - next) < 0) return;
  next = now + 1000;
  uint32_t quietSince = warmth.heard() ? warmth.heard() : huntFrom - huntBefore * 1000;
  if (int32_t(now - quietSince) < 7000) return;
  Mac to;
  if (!app.ble.successor(target.mac, target.kind, quietSince, now, to, warmth.heard() ? warmth.rssi() : target.last)) return;
  app.places.moved(target.mac, to);
  app.ble.hide(target.mac);  // or the counter shows two
  target.mac = to;
  huntMoved = true;
  if (const BleRecord* r = app.ble.find(to)) { target.kind = r->kind; huntSample(r->rssi); }
}

// How long a signal still counts as current. Tags speak every 2 to 5 seconds, everything else more often.
static uint32_t patience() { return target.tag ? 7000 : 3000; }

static void huntSample(int8_t rssi) {
  if (!rssi) return;
  uint32_t now = millis();
  warmth.hear(rssi, now);
  if (warmth.step() <= Warmth::Hot) onItTold = false;
  if (warmth.step() < Warmth::OnIt || onItTold) return;
  onItTold = true; yoru::caught(target.mac);
  onItUntil = (now + 4000) | 1;
  if (app.settings.v4.sound && app.settings.v18.cat) sound::play(sound::Tune::Happy, app.settings.v4.loud);
}

// ---- sentry ----

// ---- where a tag was heard ----

// The networks around now. When it stays on one channel only a scan hears the others.
static int netsAround(Net* out, uint32_t now, uint32_t age) {
  int n = 0;
  for (int i = 0; i < WifiDetector::kMaxAps; i++) {
    const ApRecord& a = app.wifi.aps()[i];
    if (a.used && !a.fake && a.rssi && now - a.lastSeen < age && !(view == View::Hunt && a.bssid == target.mac)) out[n++] = {netId(a.bssid), a.rssi};
  }
  return n;
}
static void notePlace(const Mac& m, int8_t rssi, uint32_t now) {
  if (!rssi) return;
  const bool hunted = view == View::Hunt && m == target.mac;
  if (!hunted) { const BleRecord* r = app.ble.find(m); if (!r || !(r->notable() || r->typed)) return; }
  if (!app.places.wants(m, rssi, now)) return;
  Net nets[WifiDetector::kMaxAps];
  app.places.hear(m, rssi, now, nets, netsAround(nets, now, radio::roaming() ? 15000 : 75000));
}

// A hunt whose target went quiet offers to lead back to where it was last heard. It never stops listening meanwhile.
static void lead(uint32_t now) {
  static uint32_t next = 0, nextScan = 0;
  if (view != View::Hunt || int32_t(now - next) < 0) return;
  next = now + 1000;
  const bool gone = warmth.heard() ? now - warmth.heard() > (target.tag ? 25000 : 20000) : now - huntFrom > (target.source == Source::Classic ? 25000 : 12000);
  if (!gone) { if (guide != Guide::Live) { guide = Guide::Live; thereUntil = 0; thereTold = false; redraw = true; } return; }
  if (target.source == Source::Lan) return;
  if (guide == Guide::Live) { guide = ledBefore ? Guide::On : Guide::Asked; area = -1; redraw = true; }  // each new blip moves the place, and leads on from there
  if (guide != Guide::On) return;
  if (!radio::roaming() && int32_t(now - nextScan) >= 0) { nextScan = now + 10000; radio::scan(); }
  Net nets[WifiDetector::kMaxAps];
  const int m = app.places.match(target.mac, nets, netsAround(nets, now, radio::roaming() ? 12000 : 20000));
  if (m < 0) { area = -1; return; }
  if (area < 0) area = areaSlow = float(m);
  area += (float(m) - area) * 0.3f;
  areaSlow += (area - areaSlow) * 0.12f;
  if (area < 50) thereTold = false;
  if (area < 70 || thereTold) return;
  thereTold = true; thereUntil = (now + 7000) | 1; redraw = true;
}

static void readRadio(uint32_t now) {
  MgmtFrame f;
  for (int i = 0; i < 40 && radio::next(f); i++) {
    app.wifi.onFrame(f, now);
    bool forged = f.subtype == SubDeauth || f.subtype == SubDisassoc;
    if (forged && !f.sealed && !radio::online()) radio::linger();
    if (!forged) app.alerts.sighting(f.sa, Source::Wifi, f.rssi, f.rxChannel);
    if (view == View::Hunt && target.source == Source::Wifi && f.bssid == target.mac && forged == target.forged) huntSample(f.rssi);
  }
  LanRecord r;
  for (int i = 0; i < 40 && lan::next(r); i++) {
    app.lan.onRecord(r, now);
    app.alerts.sighting(r.src, Source::Lan, 0, 0);
  }
  bt::Seen s;
  for (int i = 0; i < 40 && bt::next(s); i++) {
    if (friends::heard(s, now)) continue;
    if (s.classic) app.ble.onClassic(s.mac, reinterpret_cast<const char*>(s.data), s.rssi, now, s.deviceClass);
    else app.ble.onAdv(s.mac, s.data, s.len, s.rssi, now, s.privateAddress);
    Mac from, to;
    if (app.ble.moved(from, to)) {  // keep on its trail
      app.journal.moved(from, to);
      app.places.moved(from, to);
      if (view == View::Hunt && target.mac == from) { target.mac = to; huntMoved = true; }
    }
    app.alerts.sighting(s.mac, s.classic ? Source::Classic : Source::Ble, s.rssi, 0);
    notePlace(s.mac, s.rssi, now);
    if (view == View::Hunt && target.source != Source::Wifi && s.mac == target.mac) huntSample(s.rssi);
  }
  keepTrail(now);
  lead(now);
  if (view == View::Hunt && target.source == Source::Lan) {
    huntSample(radio::followed());
    // A quiet device is asked if it is there, so that it sends something to follow.
    static uint32_t nextAsk = 0;
    if (int32_t(now - nextAsk) >= 0) { nextAsk = now + 400; lan::ask(target.ip); }
  }
}

// No-WiFi mode can still watch over a network by name. It learns that network's access points for
// 10 minutes, purely by listening.
static void watchFromOutside(uint32_t now) {
  if (!app.settings.v4.noJoin || !app.settings.ssid[0]) { radio::favourite(0); return; }
  if (!app.settings.learned) {
    if (!learnUntil) { learnUntil = (now + kLearnMs) | 1; app.wifi.setLearning(true); }
    else if (int32_t(now - learnUntil) >= 0) {
      learnUntil = 0;
      app.wifi.setLearning(false);
      // Nothing heard yet means the network is not around, so keep learning until it is.
      if (app.wifi.trusted().size()) { app.settings.learned = true; store::saveSettings(app.settings); store::saveTrusted(app.wifi.trusted()); }
    }
  }
  static uint32_t next = 0;
  if (int32_t(now - next) < 0) return;
  next = now + 5000;
  const ApRecord* best = nullptr;
  for (int i = 0; i < WifiDetector::kMaxAps; i++) {
    const ApRecord& a = app.wifi.aps()[i];
    if (a.used && now - a.lastSeen < 120000 && app.wifi.trusted().has(a.bssid) && (!best || a.rssi > best->rssi)) best = &a;
  }
  radio::favourite(best ? best->channel : 0);
}

static void followNetwork(uint32_t now) {
  bool on = radio::online();
  lan::tick(on);
  if (on && !wasOnline) {
    configTime(0, 0, "pool.ntp.org");  // so the log can say when
    Mac me, bssid = radio::connectedBssid();
    esp_read_mac(me.b, ESP_MAC_WIFI_STA);
    app.lan.setNetwork(lan::myIp(), lan::gatewayIp(), me);
    app.lan.setGatewayMac(app.settings.gateway);
    lan::setGateway(lan::gatewayIp(), app.settings.gateway);
    app.wifi.setConnection(bssid, radio::channel());
    if (!app.settings.learned) {
      if (app.wifi.trusted().add(bssid)) store::saveTrusted(app.wifi.trusted());
      learnUntil = now + kLearnMs;
      app.wifi.setLearning(true);
      app.lan.setLearning(true);
      app.startLanScan();
    }
    else if (!bssid.isZero() && !app.wifi.trusted().has(bssid)) {
      // MochiGuard itself was drawn to an access point it never met while learning.
      Event e;
      e.threat = Threat::EvilTwin;
      e.source = Source::Wifi;
      e.mac = bssid;
      e.rssi = int8_t(WiFi.RSSI());
      e.channel = radio::channel();
      snprintf(e.detail, sizeof(e.detail), PRODUCT_NAME " was connected to an unknown access point");
      app.alerts.report(e);
    }
    if (view == View::Home) redraw = true;
  }
  if (on) {
    static uint32_t nextCheck = 0;
    if (due(now, nextCheck)) {
      app.wifi.setConnection(radio::connectedBssid(), radio::channel());
      nextCheck = now + 2000;
      if (app.settings.gateway.isZero() && !app.lan.gatewayMac().isZero()) {
        app.settings.gateway = app.lan.gatewayMac();
        store::saveSettings(app.settings);
        lan::setGateway(lan::gatewayIp(), app.settings.gateway);
      }
    }
    if (!app.settings.learned && learnUntil && int32_t(now - learnUntil) >= 0) {
      app.settings.learned = true;
      learnUntil = 0;
      app.wifi.setLearning(false);
      app.lan.setLearning(false);
      store::saveSettings(app.settings);
    }
  }
  if (!on && wasOnline && view == View::Home) redraw = true;
  wasOnline = on;
  watchFromOutside(now);

  static uint32_t nextSave = 60000;
  if (int32_t(now - nextSave) >= 0) {  // at most once a minute, to spare the flash
    nextSave = now + 60000;
    if (app.lan.knownChanged()) store::saveKnown(app.lan.known());
    if (app.wifi.trustedChanged()) store::saveTrusted(app.wifi.trusted());
    static uint8_t minutes = 0;
    if (++minutes >= 15) { minutes = 0; if (app.log.changed()) store::saveLog(app.log); }
    if (minutes % 5 == 0 && app.team.changed()) store::saveTeam(app.team);
  }

  // Events are kept safe quickly, as someone may pull the plug. An attack goes first, the rest within five minutes.
  static uint32_t savedAt = 0, savedSigns = 0;
  uint32_t signs = app.alerts.attackSigns();
  if (now - savedAt > (signs != savedSigns ? 20000u : 300000u)) {
    savedAt = now; savedSigns = signs;
    if (app.journal.changed()) store::saveJournal(app.journal);
  }
  static uint32_t placesAt = 0;
  if (now - placesAt > 120000) { placesAt = now; if (app.places.changed()) store::savePlaces(app.places); }

  static uint32_t nextBait = 60000;
  if (on && due(now, nextBait)) {
    nextBait = now + 180000;
    app.lan.baitSent(now);
    lan::sendBait();
  }

  // After asking everyone to answer, check each device for a video port, one per pass.
  if (sweepRunning && !lan::sweeping()) {
    static int at = 0;
    if (!on || app.camerasChecked) { sweepRunning = false; at = 0; return; }
    LanHost* h = app.lan.hosts();
    while (at < LanDetector::kMaxHosts && (!h[at].used || h[at].mac == app.lan.gatewayMac())) at++;
    if (at >= LanDetector::kMaxHosts) { at = 0; app.camerasChecked = true; sweepRunning = false; }
    else lan::checkCamera(h[at++]);
  }

  net.tick(lan::wire(), app.lan.hosts(), lan::myIp(), now);

  // Ask devices for their name, one at a time and no more than three times each.
  static uint32_t nextName = 0;
  if (on && due(now, nextName)) {
    nextName = now + (net.running() ? 3000 : 1500);
    LanHost* h = app.lan.hosts();
    LanHost* pick = nullptr;
    for (int i = 0; i < LanDetector::kMaxHosts; i++)
      if (h[i].used && !h[i].name[0] && h[i].asked < 3 && h[i].mac != app.lan.gatewayMac() && (!pick || h[i].asked < pick->asked)) pick = &h[i];
    if (pick) { pick->asked++; lan::askName(pick->ip); }
  }
}

// ---- the heroes ----

static uint32_t deviceId(const Mac& m) { return fnv1a(m.b, 6); }

// Heroes grow on whatever detection already found. Nothing here affects alerts.
static Threat threatOf(around::Group g, Topic t = Topic::Count) {
  return t == Topic::Keyboard ? Threat::FakeKeyboard : g == around::Trackers ? Threat::Tracker : g == around::Cameras ? Threat::Camera : g == around::Flippers ? Threat::Flipper
         : g == around::Skimmers ? Threat::Skimmer : g == around::Tools ? Threat::HackGadget : Threat::Count;
}

static void feedTeam(uint32_t now) {
  static uint32_t next = 0, lastAlert = 0;
  if (int32_t(now - next) < 0) return;
  next = now + 1000;
  app.team.tick(now);
  around::each([](const around::Item& i, void*) {
    static const Find kinds[] = {Find::Tracker, Find::Camera, Find::Flipper, Find::Skimmer, Find::Tool, Find::Count, Find::Network};
    if (i.group >= around::OnWifi) return;
    Find f = kinds[i.group];
    if (i.topic == Topic::Keyboard) f = Find::Count;  // it may be anyone's own keyboard
    if (f != Find::Count) app.team.find(f, deviceId(i.mac), millis());
    app.team.meet(i.topic);
  }, nullptr, true);
  // A device in the log keeps its line, with when it was last heard.
  static uint32_t nextHeard = 0;
  if (int32_t(now - nextHeard) >= 0) {
    nextHeard = now + 20000;
    around::each([](const around::Item& i, void*) {
      if ((threatOf(i.group) == Threat::Count && !i.pairing) || i.ago >= 20000) return;
      uint32_t at = clockNow() ? clockNow() : millis() / 1000 + 1;
      if (i.pairing) app.journal.heard(Threat::PairingMode, i.mac, i.name, at);
      if (threatOf(i.group) == Threat::Count) return;
      app.journal.heard(threatOf(i.group, i.topic), i.mac, i.name, at);
      if (i.group == around::Tools) for (Threat t : {Threat::FakeHotspot, Threat::Pwnagotchi}) app.journal.heard(t, i.mac, i.name, at);
    }, nullptr, true);
  }
  // Things in the saved log were met too.
  static bool recalled = false;
  if (!recalled) { recalled = true; for (int i = 0; i < app.journal.size(); i++) app.team.meet(topicOf(app.journal.at(i).threat)); }
  for (int i = app.alerts.count() - 1; i >= 0; i--) {
    const Alert& a = app.alerts.at(i);
    if (a.id <= lastAlert) continue;
    lastAlert = a.id;
    app.team.meet(topicOf(a.ev.threat));
    if (!onlyPresence(a.ev.threat)) yoru::attackSeen(), app.team.find(Find::Attack, deviceId(a.ev.mac) ^ uint32_t(a.ev.threat), now);
  }
  app.team.grew();  // the cat grows from the same points, see yoru::tick
  // Something new of its kind gets a moment of its own.
  static int had[5];
  static bool counted = false;
  for (int i = 0; i < 5; i++) {
    int n = app.team.found(Find(i + 1));
    if (counted && n > had[i] && app.settings.setupDone) yoru::found(i, n);
    had[i] = n;
  }
  counted = true;
}

static bool quietNow() {
  const auto& s = app.settings.v4;
  return s.quiet && inHours(localHour(clockNow(), s.tzMinutes), s.quietFrom, s.quietTo);
}

static art::Look moodLook() { art::Look l = app.look(); l.mood = yoru::pet.asleep() ? Mood::Sleepy : app.team.mood(app.alerts.level(), quietNow(), millis()); return l; }

// ---- screen ----

static void drawHome(bool full) {
  int near[around::GroupCount];
  around::count(near);
  int devices = near[around::OnWifi], bluetooth, networks;
  around::steady(bluetooth, networks);
  bool on = radio::online();
  bool roaming = app.settings.v4.noJoin || !app.settings.ssid[0];
  ui::home(app.screen.gfx(), {app.settings.ssid, "", on || roaming, app.alerts.level(), roaming ? -1 : devices, bluetooth, networks, near[around::Trackers], near[around::Cameras], around::hackers(),
                              moodLook(), yoru::pet.guarding(), yoru::pet.name()}, full);
}

// ---- how the board is doing ----

static uint32_t longestGap = 0;  // between two rounds of the main loop, since the last look at the results
static size_t freeNow() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }
static size_t freeLow() { return heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }

static size_t lowest = SIZE_MAX;
static const char* lowestWas = "start";
const char* lowestDuring() { return lowestWas; }
static void watchMemory(const char* doing) { if (size_t l = freeLow(); l < lowest) { lowest = l; lowestWas = doing; } }

static void drawNoCard() {
  player::State s = player::state();
  const char* what = s == player::State::NoFile ? "No sentry.pak" : s == player::State::Damaged ? "Card trouble" : s == player::State::Pieces ? "Card too full" : s == player::State::Old ? "Old card files" : "No memory card";
  const char* todo = s == player::State::NoFile ? "Copy the sentry files to the card, not in a folder. Then tap here." : s == player::State::Damaged ? "sentry.pak arrived damaged. Copy it again, then tap here."
                     : s == player::State::Pieces ? "sentry.pak is in too many pieces. Empty the card, copy it again, then tap here." : s == player::State::Old ? CAT_DOG("Copy the newest files of the cat version to the card, then tap here.", "Copy the newest files of the dog version to the card, then tap here.") : "Put the card in, then tap here. I'm guarding without it.";
  ui::homeNoCard(app.screen.gfx(), moodLook(), what, todo);
}

static void row(ui::MenuRow& r, type::Icon icon, const char* left) { r = ui::MenuRow(); r.icon = icon; snprintf(r.left, sizeof(r.left), "%s", left); }
static int boardRows(ui::MenuRow* r) {  // seven of them
  const player::Stats& s = player::stats();
  int n = 0;
  row(r[n], type::Icon::Game, "Pictures a second");
  snprintf(r[n].right, 24, "%.1f", double(s.average)); snprintf(r[n].under, 48, "Slowest 5 seconds: %.1f", double(s.slowest)); n++;
  row(r[n], type::Icon::Saved, "Card, KB a second");
  if (s.best >= 0) snprintf(r[n].right, 24, "%u", unsigned(s.speed[s.best])); else snprintf(r[n].right, 24, "None");
  snprintf(r[n].under, 48, "%u, %u, %u, %u  (failed %u)", unsigned(s.speed[0]), unsigned(s.speed[1]), unsigned(s.speed[2]), unsigned(s.speed[3]), unsigned(s.failures)); n++;
  row(r[n], type::Icon::Chip, "Memory free");
  snprintf(r[n].right, 24, "%u KB", unsigned(freeNow() / 1024));
  snprintf(r[n].under, 48, "Lowest %u (%s), piece %u", unsigned(freeLow() / 1024), lowestWas, unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024)); n++;
  row(r[n], type::Icon::Radar, "Longest pause");
  snprintf(r[n].right, 24, "%u ms", unsigned(longestGap)); snprintf(r[n].under, 48, "WiFi messages missed: %u", unsigned(radio::dropped())); n++;
  row(r[n], type::Icon::Download, "Program space free");
  static uint32_t room = 0;
  if (!room) room = ESP.getFreeSketchSpace() - ESP.getSketchSize();
  snprintf(r[n].right, 24, "%u KB", unsigned(room / 1024)); snprintf(r[n].under, 48, "%d card files", player::stats().files); n++;
  row(r[n], type::Icon::Bluetooth, "Bluetooth");
  snprintf(r[n].right, 24, app.btOk ? "On" : app.btTried ? "Failed" : "Waiting"); snprintf(r[n].under, 48, "Board %s", kBoards[app.board].id); n++;
  row(r[n], type::Icon::Info, "Running for");
  snprintf(r[n].right, 24, "%u min", unsigned(millis() / 60000)); snprintf(r[n].under, 48, bootguard::crashed() ? "Restarted by itself before this" : "No crash before this start"); n++;
  return n;
}

static const char* labelFor(const Event& e) {
  for (int i = 0; i < app.lists.size(); i++) if (app.lists.at(i).mac == e.mac) return app.lists.at(i).name;
  const ApRecord* a = e.source == Source::Wifi ? app.wifi.findAp(e.mac) : nullptr;
  return a ? a->ssid : "";
}

static void say(const char* title, const char* text, uint32_t colour, uint32_t ms) {
  show(View::Message);
  redraw = false;
  messageUntil = millis() + ms;
  ui::message(app.screen.gfx(), title, text, colour);
}

static void saveEverything() {
  store::saveSettings(app.settings);
  store::saveLists(app.lists);
  store::saveLog(app.log);
  store::saveJournal(app.journal);
  store::savePlaces(app.places);
  store::saveTeam(app.team);
  yoru::save();
  store::saveKnown(app.lan.known());
  store::saveTrusted(app.wifi.trusted());
}

// The board cannot cut its own power, so this saves, silences the radios and
// sleeps as deeply as the chip can.
static void powerOff() {
  bool button = kBoards[app.board].backlight != 0;
  auto& g = app.screen.gfx();
  sound::stop();
  ui::message(g, "Powering off", "Saving everything. Please wait...", 0xE8A33Du);
  portal::close();
  bt::end();
  radio::end();
  store::saveFailed();
  card::flush();
  saveEverything();
  update::trust();
  bool saved = !store::saveFailed();
  // The radios are off and nothing more will be written, so cutting the power is now harmless.
  ui::message(g, "Safe to unplug",
              !saved ? "Some of the log could not be saved, but it is safe to unplug me or switch off the power."
              : button ? "Everything is saved. You can unplug me or switch off the power now. If you leave me plugged in, I go to sleep. Press BOOT or RST to wake me."
                       : "Everything is saved. You can unplug me or switch off the power now. If you leave me plugged in, I go to sleep. Press RST to wake me.",
              0x2FBF71u);
  delay(12000);  // long enough to read
  while (app.screen.buttonDown()) delay(20);  // or the press that got here would wake it again
  app.screen.off();
  if (button) {
    rtc_gpio_pullup_en(GPIO_NUM_0);
    rtc_gpio_pulldown_dis(GPIO_NUM_0);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);  // keeps the pull-up working
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);
  }
  Serial.println("[boot] sleeping");
  Serial.flush();
  esp_deep_sleep_start();
}

static uint32_t menuMs(Page p) {
  // The live pages are worth leaving open for a while.
  return p == Page::Launch ? kLaunchMs : p == Page::Around || p == Page::Group || p == Page::Radar || p == Page::Channels || p == Page::Mix || p == Page::Hunting || p == Page::Sweep || p == Page::Results || p == Page::Lesson || p == Page::Quiz || p == Page::Game || p == Page::Net || p == Page::Device || p == Page::Door ? 300000 : kMenuMs;
}

static bool playFromCat = false;  // the Play menu was opened beside the cat, so Close goes back there
static void openMenu(Page p) {
  page = p;
  pageStart = 0;
  menuUntil = millis() + menuMs(p);
  show(View::Menu);
}

static void since(uint32_t then, char* out, size_t cap) {
  uint32_t now = clockNow();
  if (!then || !now || then > now) { snprintf(out, cap, "time unknown"); return; }
  uint32_t s = now - then;
  if (s < 60) snprintf(out, cap, "just now");
  else if (s < 3600) snprintf(out, cap, "%u min ago", unsigned(s / 60));
  else if (s < 86400) snprintf(out, cap, "%u h ago", unsigned(s / 3600));
  else snprintf(out, cap, "%u days ago", unsigned(s / 86400));
}

static const char* const kMenu[] = {"Hunt", "Trackers", "Nearby", "Radar", "Full sweep", "Log", "Tools", "Play", "Settings"};
static const char* const kPlay[] = {"Talk", "Games", "Toys", "Friends", "Style", "Training", "Missions", "Foes", "Learn", "My " PET, "Guard", "Settings"};
static const char* const kGames[] = {"Bug hunt", "Battle", "Copy me", "Pounce", "Lucky box", "Friends", "Back"};
static const char* const kSettings[] = {"Portal", "Saved", "Sound", "Rotate", "Update", "Guarding", "Light", "Board", "About you", "Power off", "Back"};
static const char* const kForget[] = {"Delete diary", "Keep it"};
static const char* const kSounds[] = {"All sounds", "Alerts only", "Silent", "Back"};
static const char* const kTools[] = {"WiFi check", "Channel map", "Bluetooth mix", "Badges", "Saved", "Back"};
static const char* const kUpdate[] = {"Back"};
static const char* const kAlways[] = {"Always guard", CAT_DOG("Cat decides", "Dog decides"), "Back"};
static const char* const kInvite[] = {"Yes", "No"}, * const kCardFull[] = {"Yes", "No"};
static const char* const kLaunch[] = {"Launch portal", "Close"};
static const char* const kPower[] = {"Yes, power off", "No, stay on guard"};

// The bug hunt.
static Game game;
static int flashBox = -1;
static uint32_t flashUntil = 0;
static bool flashGood = false, gameShown = false, gameShared = false;

// What the radar shows. Only there while it is open.
struct Dots { ui::Blip blip[96]; Mac mac[96]; int count = 0; };
static std::unique_ptr<Dots> dots;

// What gives off a signal at this moment, strongest first. Only there while the hunt list is open.
struct Heard { Mac mac; int8_t rssi; uint8_t group; };
struct Hearing { Heard h[64]; int count = 0; uint32_t next = 0, scan = 0; };
static std::unique_ptr<Hearing> hearing;
static uint32_t freshAt = 0;  // when the lists were last emptied for a new scan
static bool scanningNow() { return freshAt && int32_t(millis() - freshAt) < 20000; }
static int filter = 0;
static const char* const kFilters[] = {"All", "Bluetooth", "WiFi", "Trackers", "Cameras", "Hackers"};
static bool wanted(int g) {
  switch (filter) {
    case 1: return g == around::OtherBluetooth || g == around::Trackers || g == around::Flippers || g == around::Skimmers;
    case 2: return g == around::Networks;
    case 3: return g == around::Trackers;
    case 4: return g == around::Cameras;
    case 5: return g == around::Flippers || g == around::Skimmers || g == around::Tools;
    default: return true;
  }
}
static void listen(uint32_t now) {
  if (!hearing) hearing.reset(new (std::nothrow) Hearing);
  if (!hearing || int32_t(now - hearing->next) < 0) return;
  hearing->next = now + 1500;
  if (!hearing->scan) hearing->scan = now + 12000;  // the first one began when the list was opened
  if (int32_t(now - hearing->scan) >= 0 && !radio::scanning()) { hearing->scan = now + 12000; radio::scan(); }
  hearing->count = 0;
  around::each([](const around::Item& i, void*) {
    Hearing& q = *hearing;
    if (!i.rssi || i.source == Source::Lan || i.ago > (i.source == Source::Wifi ? 30000u : 15000u) || !wanted(i.group)) return;
    int at = q.count;
    if (at == 64) { if (i.rssi <= q.h[63].rssi) return; at = 63; } else q.count++;
    // In steps, so that rows don't change places all the time.
    while (at && q.h[at - 1].rssi / 5 < i.rssi / 5) { q.h[at] = q.h[at - 1]; at--; }
    q.h[at] = {i.mac, i.rssi, uint8_t(i.group)};
  }, nullptr, true);
}

// ---- the network check, and the report of one device ----

static int pageTotal();
static void pickItem(const around::Item& it);
static const LanHost* openDevice() { return app.lan.find(picked.mac); }
static int doors(const LanHost& h) { int n = 0; for (int i = 0; i < kPorts; i++) n += h.open >> i & 1; return n; }
static int deviceRows() { const LanHost* h = openDevice(); return h ? 7 + std::max(1, doors(*h)) : 1; }

static ui::Tone riskTone(Risk r) { return r == Risk::Risky ? ui::Tone::Bad : r == Risk::Look ? ui::Tone::Look : ui::Tone::Good; }
static void agoText(uint32_t ms, char* out, size_t cap) {
  if (ms < 60000) snprintf(out, cap, "Just now");
  else if (ms < 3600000) snprintf(out, cap, "%u min ago", unsigned(ms / 60000));
  else snprintf(out, cap, "%u h ago", unsigned(ms / 3600000));
}

// The nth device, the most worrying first.
static const LanHost* netHost(int n) {
  const LanHost* h = app.lan.hosts();
  for (int want = 0; want < 5; want++) for (int i = 0; i < LanDetector::kMaxHosts; i++) {
    if (!h[i].used) continue;
    int w = worstPort(h[i]), rank = w >= 0 ? 2 - int(port(w).risk) : h[i].checked ? 3 : 4;
    if (rank == want && !n--) return &h[i];
  }
  return nullptr;
}

static void netRow(int i, ui::MenuRow& r, Pick& p) {
  if (!i) {
    int risky = 0, look = 0, n = pageTotal() - 1;
    for (int k = 0; k < LanDetector::kMaxHosts; k++) if (const LanHost& h = app.lan.hosts()[k]; h.used && worstPort(h) >= 0) { Risk w = port(worstPort(h)).risk; risky += w == Risk::Risky; look += w == Risk::Look; }
    r.icon = type::Icon::Router;
    if (!radio::online()) { snprintf(r.left, sizeof(r.left), "Not on a WiFi"); snprintf(r.under, sizeof(r.under), "I can only check a WiFi I have joined"); r.tone = ui::Tone::Look; return; }
    if (net.running() && !net.single()) { snprintf(r.left, sizeof(r.left), "Checking %d device%s", n, n == 1 ? "" : "s"); snprintf(r.right, sizeof(r.right), "%d%%", net.percent()); snprintf(r.under, sizeof(r.under), "About 5 minutes"); r.bar = int8_t(net.percent()); return; }
    if (!netDone) { snprintf(r.left, sizeof(r.left), "Check for open ports"); snprintf(r.under, sizeof(r.under), "Only for your own WiFi"); return; }
    if (risky) snprintf(r.left, sizeof(r.left), "%d risky device%s", risky, risky == 1 ? "" : "s"); else snprintf(r.left, sizeof(r.left), look ? "Nothing risky" : "All good");
    char ago[24];
    agoText(millis() - netDone, ago, sizeof(ago));
    snprintf(r.under, sizeof(r.under), "%d worth a look. %s", look, ago);
    r.tone = risky ? ui::Tone::Bad : look ? ui::Tone::Look : ui::Tone::Good;
    return;
  }
  const LanHost* h = netHost(i - 1);
  if (!h) return;
  around::Item it;
  const bool router = h->mac == app.lan.gatewayMac();
  if (around::find(h->mac, it)) { pickItem(it); p = picked; } else p.mac = p.ev.mac = h->mac;
  p.ev.source = Source::Lan;
  p.index = i;
  char title[40], ip[16], ports[150];
  bool sure;
  lanTitle(*h, router, title, sizeof(title));
  snprintf(p.name, sizeof(p.name), "%.32s", title);
  if (!h->name[0] && !router) if (const char* t = lanType(*h, router, sure); strcmp(t, "Unknown")) snprintf(title, sizeof(title), "%s", t);
  snprintf(r.left, sizeof(r.left), "%s", title);
  ipStr(h->ip, ip);
  portsText(*h, ports, sizeof(ports));
  const int w = worstPort(*h);
  r.icon = router ? type::Icon::Router : type::Icon::Chip;
  if (w >= 0) { snprintf(r.right, sizeof(r.right), "%s", port(w).risk == Risk::Risky ? "Risky" : port(w).risk == Risk::Look ? "Look" : "Fine"); r.tone = riskTone(port(w).risk); }
  else if (h->answered && h->checked == (1u << kPorts) - 1) { snprintf(r.right, sizeof(r.right), "Fine"); r.tone = ui::Tone::Good; }
  if (h->checked) { snprintf(r.under, sizeof(r.under), "%.40s", ports); if (w < 0) r.under[0] = char(r.under[0] - 32); }
  else snprintf(r.under, sizeof(r.under), "%s", ip);
}

static void deviceRow(int i, ui::MenuRow& r, Pick& p) {
  const LanHost* h = openDevice();
  p.index = -1;
  if (!h) { snprintf(r.left, sizeof(r.left), "It is gone"); snprintf(r.under, sizeof(r.under), "I haven't heard it for a long time"); return; }
  const bool router = h->mac == app.lan.gatewayMac(), hidden = madeUp(h->mac);
  const int n = std::max(1, doors(*h));
  auto put = [&](type::Icon ic, const char* left, const char* under) { r.icon = ic; snprintf(r.left, sizeof(r.left), "%s", left); snprintf(r.under, sizeof(r.under), "%s", under); };
  char t[40];
  if (i == 0) { bool sure; const char* k = lanType(*h, router, sure); const bool known = strcmp(k, "Unknown"); put(type::Icon::Info, known ? k : "Unknown kind", !known ? "I can't tell" : sure ? "What it is" : "What it most likely is"); if (h->fresh) { snprintf(r.right, sizeof(r.right), "New"); r.tone = ui::Tone::Look; } }
  else if (i == 1) put(type::Icon::Name, h->name[0] ? h->name : "Gives no name", h->name[0] ? "The name it gives itself" : h->asked < 3 && radio::online() ? "Still asking" : "I asked, but it didn't say");
  else if (i == 2) { const char* b = brandOf(h->mac); put(type::Icon::Wrench, b ? b : hidden ? "Maker hidden" : "Unknown maker", b ? "Who made it, or its WiFi part" : hidden ? "Normal for phones and laptops" : "Not in my list of makers"); }
  else if (i < 3 + n) {
    int k = 0, seen = 3;
    for (; k < kPorts; k++) if (h->open >> k & 1 && seen++ == i) break;
    if (k < kPorts) { const Port& d = port(k); snprintf(t, sizeof(t), "%s", d.name); put(d.risk == Risk::Risky ? type::Icon::ShieldAlert : d.risk == Risk::Look ? type::Icon::Eye : type::Icon::Check, t, d.under); snprintf(r.right, sizeof(r.right), "Port %u", d.number); r.tone = riskTone(d.risk); p.index = k; }
    else if (net.on(h->mac) && h->checked != (1u << kPorts) - 1) { put(type::Icon::Eye, "Checking its ports", "One at a time"); int c = 0; for (int q = 0; q < kPorts; q++) c += h->checked >> q & 1; r.bar = int8_t(c * 100 / kPorts); }
    else if (!h->checked) put(type::Icon::Eye, "Ports not checked", "Options, then Check ports");
    else if (!h->answered) put(type::Icon::Eye, "No answer", "Asleep, gone or well shielded");
    else { put(type::Icon::Check, "No open ports", "None of the 14 I look at"); r.tone = ui::Tone::Good; }
  }
  else switch (i - n - 3) {
    case 0: ipStr(h->ip, t); put(type::Icon::Router, t, "IP address on your WiFi"); break;
    case 1: h->mac.str(t); put(type::Icon::Key, t, hidden ? "Private MAC, can change" : "MAC address, never changes"); break;
    case 2: agoText(millis() - h->born, t, sizeof(t)); put(type::Icon::Timer, t, h->fresh ? "First seen, new here" : "First seen since I started"); break;
    default: agoText(millis() - h->lastSeen, t, sizeof(t)); put(type::Icon::Timer, t, "Last heard"); { ListKind k = app.lists.find(h->mac); snprintf(r.right, sizeof(r.right), "%s", k == ListKind::Allow ? "Safe" : k == ListKind::Save ? "Saved" : k == ListKind::Block ? "Blocked" : ""); } break;
  }
}

static void showDevice(Page back, int start) { deviceBack = back; deviceStart = start; openMenu(Page::Device); }
static void leaveDevice() { if (deviceBack == Page::Launch) { learningAlert = 0; show(View::Home); } else { openMenu(deviceBack); pageStart = deviceStart; } }

static const char* const kRemove[] = {"Yes, remove", "No, keep it"}, * const kClear[] = {"Log and devices", "Log only", "Keep all"};

static const char kClearText[] = "Found devices count again from zero. Saved devices and points stay.";

static int pageTotal() {
  if (page == Page::Hunting) return hearing ? hearing->count : 0;
  if (page == Page::Net) { int n = 1; for (int i = 0; i < LanDetector::kMaxHosts; i++) n += app.lan.hosts()[i].used; return n; }
  if (page == Page::Device) return deviceRows();
  if (page == Page::Mission) return Pet::kMissions + 1;
  if (page == Page::MyCat) return 12;
  if (page == Page::Around) return around::GroupCount;
  if (page == Page::Group) return around::rows(group, kin);
  if (page == Page::Guide) return int(Topic::Count) + 1;  // the quiz comes first
  if (page == Page::Badges) return Team::kBadges;
  if (page == Page::Results) return around::OtherBluetooth + 2;
  return page == Page::Devices ? app.lists.size() : app.journal.size();
}

static const char* signalWord(const around::Item& i) { return !i.rssi ? "In range" : i.rssi > -55 ? "Very close" : !i.far ? "Close" : i.rssi > -90 ? "Far" : "Very far"; }

static const type::Icon kGroupIcon[] = {type::Icon::Pin, type::Icon::Camera, type::Icon::Chip, type::Icon::CreditCard, type::Icon::Wrench, type::Icon::Bluetooth, type::Icon::Wifi, type::Icon::Router};
static const uint32_t kGroupHue[] = {0xFF5A6Eu, 0xFFC93Cu, 0xFF8A1Eu, 0xFF6FCFu, 0xD77BFFu, 0x4FC3FFu, 0x5BE3A0u, 0x9FB4D8u, 0x4FC3FFu, 0xFF5A6Eu};
// How long a tracker has been around, next to how long it takes to raise an alert.
static void trackerRow(const around::Item& it, ui::MenuRow& r) {
  int limit = std::max<int>(1, app.settings.trackerMinutes);
  r.hue = it.ownerNear ? 0x3DD68Cu : it.minutes >= limit ? 0xFF5A6Eu : 0xFFC93Cu;
  r.bar = int8_t(it.ownerNear ? 0 : std::min(100, it.minutes * 100 / limit));
  if (it.ownerNear) snprintf(r.under, sizeof(r.under), "With its owner, no worry");
  else if (it.minutes >= limit) snprintf(r.under, sizeof(r.under), "With you for %u min!", it.minutes);
  else snprintf(r.under, sizeof(r.under), "Near %u min, alert at %d", it.minutes, limit);
  if (it.ago > 20000) { r.bar = -1; snprintf(r.under, sizeof(r.under), "Last heard %u %s ago", unsigned(it.ago < 60000 ? it.ago / 1000 : it.ago / 60000), it.ago < 60000 ? "s" : "min"); }
  if (it.rssi && it.ago <= 20000) snprintf(r.right, sizeof(r.right), "%d", it.rssi);
}
static void aroundRow(int i, ui::MenuRow& r, int total, int far) {
  auto g = around::Group(i);
  snprintf(r.left, sizeof(r.left), "%s", around::title(g));
  r.icon = kGroupIcon[i];
  if (total && g < around::OtherBluetooth) r.tone = ui::Tone::Look;
  snprintf(r.right, sizeof(r.right), "%d", total);
  around::Item it;
  if (!total) { snprintf(r.under, sizeof(r.under), far ? "None close, %d far" : scanningNow() ? "Scanning now..." : "None heard", far); return; }
  if (far) { snprintf(r.under, sizeof(r.under), "Close by, plus %d far", far); return; }
  if (g != around::Trackers) { if (around::page(g, 0, &it, 1)) snprintf(r.under, sizeof(r.under), g == around::OnWifi ? "Tap to see who is on it" : "Nearest: %.36s", it.name); return; }
  int longest = -1;
  std::unique_ptr<around::Item[]> near(new around::Item[8]);
  for (int n = std::min(8, around::page(g, 0, near.get(), 8)) - 1; n >= 0; n--) if (!near[n].ownerNear && near[n].minutes > longest) longest = near[n].minutes;
  if (longest < 0) { snprintf(r.under, sizeof(r.under), "With their owners"); r.tone = ui::Tone::Good; }
  else if (longest < app.settings.trackerMinutes) snprintf(r.under, sizeof(r.under), "Near %d min, alert at %d", longest, app.settings.trackerMinutes);
  else snprintf(r.under, sizeof(r.under), "Near you for %d min", longest);
}

// What a sweep found, worst first. Rows 0 to 4 are types of device, then attacks, then the router.
static int resultAt(int i) {
  const sweep::Result& s = sweep::result();
  int order[around::OtherBluetooth + 2], n = 0;
  auto bad = [&](int k) { return k < around::OtherBluetooth ? s.found[k] > 0 : k == around::OtherBluetooth ? s.attacks > 0 : s.wifiTip[0] != 0; };
  for (int want = 1; want >= 0; want--) for (int k = 0; k < around::OtherBluetooth + 2; k++) if (int(bad(k)) == want) order[n++] = k;
  return order[i];
}
static void resultRow(int k, ui::MenuRow& r) {
  const sweep::Result& s = sweep::result();
  if (k < around::OtherBluetooth) {
    snprintf(r.left, sizeof(r.left), "%s", around::title(around::Group(k)));
    snprintf(r.right, sizeof(r.right), s.found[k] ? "%d found" : "OK", s.found[k]);
    snprintf(r.under, sizeof(r.under), "%s", s.found[k] ? "Tap to hunt" : "Nothing unusual");
    // Trackers with their owner show on the radar and the home screen, so say why they are fine.
    int near[around::GroupCount];
    if (!s.found[k]) { around::count(near); if (near[k]) snprintf(r.under, sizeof(r.under), k == around::Trackers ? "%d near, nothing odd" : "%d near, allowed", near[k]); }
    r.icon = kGroupIcon[k];
    r.tone = s.found[k] ? ui::Tone::Look : ui::Tone::Good;
  } else if (k == around::OtherBluetooth) {
    snprintf(r.left, sizeof(r.left), "Attacks");
    snprintf(r.right, sizeof(r.right), "%s", s.attacks ? "Yes" : "OK");
    snprintf(r.under, sizeof(r.under), "%s", s.attacks ? "Tap to open the log" : "None during the sweep");
    r.icon = type::Icon::ShieldAlert;
    r.tone = s.attacks ? ui::Tone::Bad : ui::Tone::Good;
  } else {
    snprintf(r.left, sizeof(r.left), "Your WiFi's locks");
    r.icon = type::Icon::Router;
    r.tone = s.wifiTip[0] ? ui::Tone::Look : ui::Tone::Good;
    snprintf(r.right, sizeof(r.right), "%s", !s.home ? "" : s.wifiTip[0] ? "Tip" : "OK");
    snprintf(r.under, sizeof(r.under), "%s", !s.home ? "Not joined to a WiFi" : s.wifiTip[0] ? "One thing to fix, tap" : "Good settings");
  }
}


static void pickItem(const around::Item& it);

// The rows of a list page, and what each stands for.
static void fillRows(ui::MenuRow* rows, int fit) {
  rowCount = 0;
  int total = pageTotal(), counts[around::GroupCount], far[around::GroupCount];
  if (page == Page::Around) around::count(counts, far);
  std::unique_ptr<around::Item[]> found;
  if (page == Page::Group) { found.reset(new around::Item[8]); total = std::min(total, pageStart + around::page(group, pageStart, found.get(), std::min(fit, 8), kin)); }
  for (int i = pageStart; i < total && rowCount < fit; i++) {
    ui::MenuRow& r = rows[rowCount];
    Pick& p = rowPick[rowCount];
    r = ui::MenuRow();
    p = Pick();
    p.index = i;
    char mac[18], when[24];
    if (page == Page::Guide) {
      if (!i) {
        const Pet& c = yoru::pet;
        const int l = c.quizLevel();
        snprintf(r.left, sizeof(r.left), "Quiz levels");
        if (l >= kQuizLevels) { snprintf(r.right, sizeof(r.right), "Master"); snprintf(r.under, sizeof(r.under), "All done. Play any question again"); }
        else { snprintf(r.right, sizeof(r.right), "Level %d", l + 1); snprintf(r.under, sizeof(r.under), "%s, %d of %d right", quizLevelName(l), c.quizRight(l), kQuizPass); r.bar = int8_t(c.quizRight(l) * 100 / kQuizPass); }
        r.icon = type::Icon::Trophy; r.hue = 0xF2AE45u;
        rowCount++;
        continue;
      }
      Topic tp = Topic(i - 1);
      p.topic = tp;
      snprintf(r.left, sizeof(r.left), "%s", lesson(tp).title);
      snprintf(r.right, sizeof(r.right), "%s", app.team.learned(tp) ? "Learned" : app.team.met(tp) ? "Met" : "");
      snprintf(r.under, sizeof(r.under), "%s", app.team.learned(tp) ? "Answer again to practise" : app.team.met(tp) ? "Spotted! Answer its question" : "Not spotted yet");
      r.icon = app.team.learned(tp) ? type::Icon::Star : type::Icon::Learn;
      r.tone = app.team.learned(tp) ? ui::Tone::Good : app.team.met(tp) ? ui::Tone::Look : ui::Tone::Plain;
    } else if (page == Page::Net) netRow(i, r, p);
    else if (page == Page::Device) deviceRow(i, r, p);
    else if (page == Page::Hunting) {
      static const char* const kinds[] = {"Tracker", "Camera", "Flipper Zero", "Skimmer part", "Suspicious", "Bluetooth", "WiFi", "On your WiFi"};
      const Heard& q = hearing->h[i];
      around::Item it;
      if (!around::find(q.mac, it)) { it.mac = q.mac; it.group = around::Group(q.group); snprintf(it.name, sizeof(it.name), "Gone quiet"); }
      pickItem(it);
      p = picked;
      p.index = i;
      snprintf(r.left, sizeof(r.left), "%s", it.name);
      r.icon = kGroupIcon[it.group]; r.hue = kGroupHue[it.group];
      snprintf(r.right, sizeof(r.right), "%d", q.rssi);
      char ago[16];
      if (it.ago < 3000) snprintf(ago, sizeof(ago), "now"); else snprintf(ago, sizeof(ago), "%u s ago", unsigned(it.ago / 3000 * 3) % 1000u);
      if (it.source == Source::Wifi) snprintf(r.under, sizeof(r.under), "%s, ch %u, %s", kinds[it.group], it.channel, ago);
      else snprintf(r.under, sizeof(r.under), "%s%s%s, %s", it.what[0] ? "" : kinds[it.group], it.what[0] ? it.what : "", it.pairing ? ", pairing" : "", ago);
      r.bar = int8_t(std::max(3, std::min(100, (q.rssi + 95) * 100 / 60)) / 4 * 4);
    } else if (page == Page::Mission) {
      const Pet& c = yoru::pet;
      if (i < Pet::kMissions) {
        snprintf(r.left, sizeof(r.left), "%s", Pet::missionText(c.mission(i)));
        snprintf(r.right, sizeof(r.right), "%d of %d", std::min(c.done(i), c.wanted(i)), c.wanted(i));
        snprintf(r.under, sizeof(r.under), "%s", c.finished(i) ? "Done! It helped the " PET " grow" : "Today's mission");
        r.icon = c.finished(i) ? type::Icon::Check : type::Icon::Missions; r.tone = c.finished(i) ? ui::Tone::Good : ui::Tone::Look; r.bar = int8_t(c.done(i) * 100 / std::max(1, c.wanted(i)));
      } else {
        snprintf(r.left, sizeof(r.left), "Days in a row"); snprintf(r.right, sizeof(r.right), "%d", c.streak());
        snprintf(r.under, sizeof(r.under), "All three every day keeps it going"); r.icon = type::Icon::Star; r.hue = 0xF2AE45u;
      }
    } else if (page == Page::MyCat) {
      const Pet& c = yoru::pet;
      switch (i) {
        case 0: snprintf(r.left, 40, "%s, %s", c.name(), Pet::stageName(c.stage())); snprintf(r.right, 24, "%u", unsigned(c.xp())); if (c.nextAt()) snprintf(r.under, 48, "Grows up at %u points", unsigned(c.nextAt())); else snprintf(r.under, 48, "Fully grown"); r.icon = CAT_DOG(type::Icon::Cat, type::Icon::Paw); r.bar = int8_t(c.growth()); r.hue = 0xA86BFFu; break;
        case 1: case 2: snprintf(r.left, 40, i == 1 ? "WiFi scan" : "Bluetooth scan"); snprintf(r.right, 24, "Level %d", c.level(i == 2)); snprintf(r.under, 48, "Takes %u seconds", unsigned(c.scanMs(i == 2) / 1000)); r.icon = i == 1 ? type::Icon::Wifi : type::Icon::Bluetooth; r.bar = int8_t(c.levelPercent(i == 2)); break;
        case 3: snprintf(r.left, 40, "Together"); snprintf(r.right, 24, "%u days", unsigned(c.daysTogether())); snprintf(r.under, 48, "Counted while it is switched on"); r.icon = type::Icon::Heart; r.hue = 0xFF7BB0u; break;
        case 4: { int n = 0; for (int k = 0; k < cast::kFoes; k++) n += c.spotted(k); snprintf(r.left, 40, "Foes met"); snprintf(r.right, 24, "%d of %d", n, cast::kFoes); snprintf(r.under, 48, "Fights won: %d", c.fights()); r.icon = type::Icon::Bug; r.hue = 0xFF6B5Eu; r.bar = int8_t(n * 100 / cast::kFoes); break; }
        case 5: snprintf(r.left, 40, "Games won"); snprintf(r.right, 24, "%d of %d", c.won(), c.played()); if (c.bestMs()) snprintf(r.under, 48, "Best pounce %d.%02d s, best copy %d", c.bestMs() / 1000, c.bestMs() % 1000 / 10, c.bestCopy()); else snprintf(r.under, 48, "Best copy: %d moves", c.bestCopy()); r.icon = type::Icon::Game; break;
        case 6: snprintf(r.left, 40, "Friends met"); snprintf(r.right, 24, "%d", c.friends()); snprintf(r.under, 48, "Other Sentries"); r.icon = type::Icon::Friends; break;
        case 8: snprintf(r.left, 40, "Character"); snprintf(r.right, 24, "%s", Pet::traitName(c.trait())); snprintf(r.under, 48, "Every " PET " is born with its own"); r.icon = type::Icon::Sparkles; r.hue = 0xA86BFFu; break;
        case 9: snprintf(r.left, 40, "Favourite toy"); snprintf(r.under, 48, "%s", c.triedToy(c.favouriteToy()) ? cast::kToy[c.favouriteToy()] : "Not found yet. Try them all"); r.icon = type::Icon::Paw; r.hue = 0xFF7BB0u; break;
        case 10: snprintf(r.left, 40, "Can't stand"); snprintf(r.under, 48, "%s", c.tasted(c.cantStand()) ? cast::kFood[c.cantStand() % cast::kFoods] : "Not found yet. Mind its face"); r.icon = type::Icon::Food; r.hue = 0xFF6B5Eu; break;
        case 11: snprintf(r.left, 40, "Quiz"); snprintf(r.right, 24, "%d of %d", c.quizLevel(), kQuizLevels); snprintf(r.under, 48, "Levels done, under Learn"); r.icon = type::Icon::Trophy; break;
        default: snprintf(r.left, 40, "Favourite food"); snprintf(r.under, 48, "%s", c.tasted(c.favourite()) ? cast::kFood[c.favourite() % cast::kFoods] : "Not found yet. Try them all"); r.icon = type::Icon::Food; r.hue = 0xFFB454u; break;
      }
    } else if (page == Page::Badges) {
      Team::Badge b = app.team.badge(i, app.settings.v7.best);
      snprintf(r.left, sizeof(r.left), "%s", b.name);
      snprintf(r.under, sizeof(r.under), "%s", b.how);
      if (b.done()) snprintf(r.right, sizeof(r.right), "Earned"); else snprintf(r.right, sizeof(r.right), "%u of %u", unsigned(b.have) % 100000u, unsigned(b.need) % 1000u);
      r.icon = b.done() ? type::Icon::Trophy : type::Icon::Lock;
      r.tone = b.done() ? ui::Tone::Look : ui::Tone::Plain;
    } else if (page == Page::Results) {
      p.index = resultAt(i);
      resultRow(p.index, r);
    } else if (page == Page::Around) {
      aroundRow(i, r, counts[i], far[i]);
    } else if (page == Page::Group) {
      const around::Item& it = found[size_t(i - pageStart)];
      it.mac.str(mac);
      p.mac = p.ev.mac = it.mac; p.ev.source = it.source; p.ev.rssi = it.rssi; p.ev.channel = it.channel; p.hunt = true;
      p.ev.threat = threatOf(it.group, it.topic);
      if (it.attack != Threat::Count) { p.ev.threat = it.attack; JournalEntry e; e.mac = it.mac; e.threat = it.attack; p.hunt = e.huntable(); }
      snprintf(p.name, sizeof(p.name), "%s", it.name);
      snprintf(p.ev.name, sizeof(p.ev.name), "%.20s", it.name);
      p.topic = it.topic;
      ListKind k = app.lists.find(it.mac);
      snprintf(r.left, sizeof(r.left), "%s", it.name);
      snprintf(r.right, sizeof(r.right), "%s", k == ListKind::Allow ? "Safe" : k == ListKind::Save ? "Saved" : k == ListKind::Block ? "Blocked" : "");
      r.icon = it.attack != Threat::Count ? type::Icon::ShieldAlert : kGroupIcon[it.group];
      r.tone = k == ListKind::Allow ? ui::Tone::Good : k == ListKind::Block ? ui::Tone::Bad : ui::Tone::Plain;
      const char* sep = it.what[0] || it.points > 1 ? ", " : "";
      char points[24], heard[24];
      snprintf(points, sizeof(points), "%u access points", it.points);
      if (it.ago < 15000) snprintf(heard, sizeof(heard), it.minutes ? "here %u min" : "just arrived", it.minutes);
      else if (it.ago < 60000) snprintf(heard, sizeof(heard), "heard %u s ago", unsigned(it.ago / 15000 * 15));
      else snprintf(heard, sizeof(heard), "heard %u min ago", unsigned(it.ago / 60000));
      char ip[16];
      ipStr(it.ip, ip);
      if (it.attack != Threat::Count) {
        if (it.ago < 60000) snprintf(r.under, sizeof(r.under), "Attack, just now"); else snprintf(r.under, sizeof(r.under), "Attack, %u min ago", unsigned(it.ago / 60000));
        r.tone = ui::Tone::Bad;
      }
      else if (it.source == Source::Lan && it.ago > 600000) snprintf(r.under, sizeof(r.under), "%s, quiet for %u min", ip, unsigned(it.ago / 60000));
      else if (it.source == Source::Lan) snprintf(r.under, sizeof(r.under), "%s%s%s", ip, sep, it.what);
      else if (it.source == Source::Wifi) snprintf(r.under, sizeof(r.under), "%s, channel %u%s%s", signalWord(it), it.channel, sep, it.points > 1 ? points : it.what);
      else if (it.alike > 1) { p.kin = it.kin; snprintf(r.under, sizeof(r.under), "%s, tap to see all", signalWord(it)); snprintf(r.right, sizeof(r.right), "%u", it.alike); }
      else if (it.topic == Topic::Keyboard) snprintf(r.under, sizeof(r.under), "%s, acts as a keyboard", signalWord(it));
      else if (it.pairing) snprintf(r.under, sizeof(r.under), "%s, in pairing mode", signalWord(it));
      else if (it.group == around::Trackers && it.attack == Threat::Count) trackerRow(it, r);
      else if (it.ownerNear) snprintf(r.under, sizeof(r.under), "%s, with its owner", signalWord(it));
      else snprintf(r.under, sizeof(r.under), "%s, %s%s%s", signalWord(it), heard, sep, it.what);
      if (it.attack != Threat::Count && !p.hunt) snprintf(p.note, sizeof(p.note), "%.40s. The sender hides, so it can't be followed.", r.under);
      else snprintf(p.note, sizeof(p.note), "%s. %s", mac, r.under);
      if (it.attack != Threat::Count && !p.hunt) p.mac = p.ev.mac = Mac();  // nobody to allow either
    } else if (page == Page::Devices) {
      const ListEntry& e = app.lists.at(i);
      const LogEntry* l = app.log.find(e.mac);
      e.mac.str(mac);
      p.mac = e.mac;
      snprintf(p.name, sizeof(p.name), "%s", e.name[0] ? e.name : mac);
      snprintf(r.left, sizeof(r.left), "%s", p.name);
      const char* kind = e.kind == ListKind::Allow ? "Safe" : e.kind == ListKind::Save ? "Saved" : "Blocked";
      snprintf(r.right, sizeof(r.right), "%s", kind);
      r.icon = e.kind == ListKind::Allow ? type::Icon::Check : type::Icon::Saved;
      r.tone = e.kind == ListKind::Allow ? ui::Tone::Good : e.kind == ListKind::Block ? ui::Tone::Bad : ui::Tone::Plain;
      if (l) { since(l->seen, when, sizeof(when)); snprintf(r.under, sizeof(r.under), "%s, visits: %u", when, l->visits); }
      else snprintf(r.under, sizeof(r.under), "%s", mac);
      p.hunt = true;
      snprintf(p.note, sizeof(p.note), "%s. %s", kind, mac);
    } else {
      const JournalEntry& e = app.journal.at(i);
      e.mac.str(mac);
      since(e.when(), when, sizeof(when));
      const char* what = e.threat < Threat::Count ? threatInfo(e.threat).title : "";
      p.mac = p.ev.mac = e.mac; p.ev.source = e.source; p.ev.rssi = e.rssi; p.ev.threat = e.threat; p.hunt = e.huntable(); p.topic = topicOf(e.threat);
      snprintf(p.ev.name, sizeof(p.ev.name), "%s", e.name);
      snprintf(p.name, sizeof(p.name), "%s", e.name[0] ? e.name : what);
      snprintf(r.left, sizeof(r.left), "%s", what);
      bool red = e.threat < Threat::Count && threatInfo(e.threat).critical;
      r.icon = red ? type::Icon::ShieldAlert : type::Icon::Info;
      r.tone = red ? ui::Tone::Bad : ui::Tone::Look;
      snprintf(r.under, sizeof(r.under), "%s%s%s", when, e.name[0] || !e.mac.isZero() ? ", " : "", e.name[0] ? e.name : e.mac.isZero() ? "" : mac);
      if (e.times() > 1) snprintf(r.right, sizeof(r.right), "x%d", e.times());
      char seen[40] = "";
      if (e.times() > 1) snprintf(seen, sizeof(seen), "seen %d times, last ", e.times());
      char level[12] = "";
      if (e.rssi) snprintf(level, sizeof(level), ", %d dBm", e.rssi);
      snprintf(p.note, sizeof(p.note), "%s, %s%s%s. %s", what, seen, when, level, e.mac.isZero() ? "" : mac);
    }
    rowCount++;
  }
}

// What can be done with the tapped device. Returns how many buttons.
enum class Do : uint8_t { Hunt, Learn, Allow, Block, Ports, Remove, Back };
static int quizAt = -1;                    // a question of the levels, or -1 for the one of a lesson
static uint8_t quizOrder[3] = {0, 1, 2};
static void openQuiz() {
  quizAt = yoru::pet.quizNext(esp_random(), quizAt);
  for (int i = 2; i > 0; i--) std::swap(quizOrder[i], quizOrder[esp_random() % uint32_t(i + 1)]);
  guideStart = 0;
  library::again();
}
static void openLesson(Topic tp, int part, Page back) {
  quizAt = -1;
  if (tp == Topic::Count) return;
  topic = tp; lessonPart = part; lessonBack = back;
  library::again();
  openMenu(Page::Lesson);
}

static int choices(Do out[6], const char* labels[6]) {
  int n = 0;
  auto add = [&](Do d, const char* l) { out[n] = d; labels[n++] = l; };
  if (picked.hunt) add(Do::Hunt, "Hunt it");
  if (!picked.mac.isZero()) {
    if (app.lists.find(picked.mac) != ListKind::None) add(Do::Remove, "Remove");
    else if (backPage != Page::Devices) add(Do::Allow, "Allow");
    if (picked.ev.source == Source::Lan && app.lan.find(picked.mac)) {
      if (app.lists.find(picked.mac) == ListKind::None && picked.mac != app.lan.gatewayMac()) add(Do::Block, "Block");
      if (radio::online()) add(Do::Ports, "Check ports");
    }
  }
  if (picked.topic != Topic::Count) add(Do::Learn, "Learn");
  add(Do::Back, "Back");
  return n;
}

// How busy each WiFi channel is, and whether another one would suit the home router better.
static void drawChannels(bool force) {
  static const char* const names[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13"};
  ui::Bar b[13];
  uint32_t now = millis();
  int own = radio::online() ? radio::channel() : 0, total = 0;
  for (int i = 0; i < 13; i++) b[i] = {names[i], 0, i + 1 == own ? 0xFFC93Cu : i == 0 || i == 5 || i == 10 ? 0x4FD3C4u : 0x3E7C86u};
  for (int i = 0; i < WifiDetector::kMaxAps; i++) {
    const ApRecord& a = app.wifi.aps()[i];
    if (a.near(now) && a.channel >= 1 && a.channel <= 13) { b[a.channel - 1].value++; total++; }
  }
  // Neighbours up to two channels away get in the way as well.
  auto load = [&](int ch) { int n = 0; for (int c = std::max(1, ch - 2); c <= std::min(13, ch + 2); c++) n += b[c - 1].value; return n; };
  int best = 1;
  for (int c : {6, 11}) if (load(c) < load(best)) best = c;
  char note[120];
  if (!total) snprintf(note, sizeof(note), "No networks heard yet. Give me a minute.");
  else if (own && load(best) + 2 < load(own)) snprintf(note, sizeof(note), "You are on channel %d. Channel %d is quieter: you can change it in your router.", own, best);
  else if (own) snprintf(note, sizeof(note), "You are on channel %d, and it is a fine choice.", own);
  else snprintf(note, sizeof(note), "Networks on each channel. Channel %d is the quietest of 1, 6 and 11.", best);
  uint32_t h = fnv1a(note, strlen(note));
  for (auto& x : b) h = h * 31 + uint32_t(x.value);
  if (!force && h == drawnHash) return;
  drawnHash = h;
  ui::bars(app.screen.gfx(), "Channel map", type::Icon::Wifi, b, 13, true, note, force);
}

// Who is around on Bluetooth: how close, for how long, and who hides what they are.
static void drawMix(bool force) {
  ui::Bar b[5] = {{"Right beside you", 0, 0xFF6B5Eu}, {"In the room", 0, 0xFFC93Cu}, {"Further away", 0, 0x4FD3C4u}, {"Here over 30 minutes", 0, 0x7DB4FFu}, {"Won't say what it is", 0, 0xE06BFFu}};
  around::each([](const around::Item& i, void* v) {
    if (i.source == Source::Wifi || i.source == Source::Lan) return;
    ui::Bar* q = static_cast<ui::Bar*>(v);
    if (i.rssi) q[i.rssi > -55 ? 0 : !i.far ? 1 : 2].value++;
    if (i.minutes >= 30) q[3].value++;
    if (!i.named) q[4].value++;
  }, b);
  uint32_t h = 7;
  for (auto& x : b) h = h * 31 + uint32_t(x.value);
  if (!force && h == drawnHash) return;
  drawnHash = h;
  ui::bars(app.screen.gfx(), "Bluetooth mix", type::Icon::Bluetooth, b, 5, false, b[4].value ? "Most gadgets hide their name for privacy. Look for one that stays close for hours." : "Turn Bluetooth off on things you don't use. Then nobody can spot them.", force);
}

// force: draw even if nothing changed. The live pages only redraw when they differ, so they do not flicker.
static void drawMenu(bool force) {
  auto& g = app.screen.gfx();
  switch (page) {
    case Page::Main: ui::menu(g, "Guard", "", kMenu, 9); return;
    case Page::Play: ui::menu(g, "Play", "", kPlay, 12); return;
    case Page::Games: ui::menu(g, "Games", "", kGames, 7); return;
    case Page::Settings: ui::menu(g, "Settings", "", kSettings, 11); return;
    case Page::You: {
      static const char* const ages[] = {"I don't know your age yet.", "You're a child.", "You're a teenager.", "You're an adult."};
      const auto& v = app.settings.v27;
      const char* l[] = {"Child", "Teen", "Adult", v.diary == 1 ? "Diary: on" : "Diary: off", "Delete diary", "Back"};
      char text[90];
      snprintf(text, sizeof(text), "%s It picks the words I use in a talk.", ages[v.age & 3]);
      ui::menu(g, "About you", text, l, 6);
      return;
    }
    case Page::Forget: ui::menu(g, "Delete the diary?", "Everything in it goes, and it can't be brought back.", kForget, 2); return;
    case Page::Sounds: { const auto& v = app.settings; ui::menu(g, "Sound", !v.v4.sound ? "Now: silent. The screen still warns you." : v.v18.cat ? "Now: all sounds. Needs a speaker on the board." : "Now: only alerts make a sound.", kSounds, 4); return; }
    case Page::Update: {
      if (portal::updatesOpen()) ui::updating(g, portal::updateAddress(), portal::updateCode());
      else ui::menu(g, "Update me", radio::online() ? "The update page has closed. Go back and press Update to open it again." : "I'm not on your home WiFi now. You can also update in the portal, under Settings.", kUpdate, 1);
      return;
    }
    case Page::Always:
      ui::menu(g, "Guarding", yoru::pet.always() ? "On: the " PET " always guards, however long it is left alone." : "Now a " PET " left alone for over a week stops guarding until it is looked after.", kAlways, 3);
      return;
    case Page::Sweep: {
      static int drawn = -1;
      const char* names[sweep::StepCount];
      for (int i = 0; i < sweep::StepCount; i++) names[i] = sweep::stepName(i);
      bool full = force || drawn != sweep::step();
      drawn = sweep::step();
      ui::sweeping(g, names, sweep::StepCount, drawn, sweep::percent(), moodLook(), full);
      return;
    }
    case Page::PowerOff: ui::menu(g, "Power off?", PRODUCT_NAME " cannot protect you while it is off.", kPower, 2); return;
    case Page::CardFull: ui::menu(g, "Memory card", "My memory card is nearly full. Clear its log?", kCardFull, 2); return;
    case Page::Invite: ui::menu(g, "Play date?", inviteText, kInvite, 2); return;
    case Page::Launch: ui::menu(g, "Open the portal?", "Use it on your phone to change anything.", kLaunch, 2); return;
    case Page::ClearLog: ui::menu(g, "What to clear?", kClearText, kClear, 3); return;
    case Page::Remove: ui::menu(g, "Remove it?", picked.name, kRemove, 2); return;
    case Page::Detail: {
      Do d[6]; const char* labels[6];
      int n = choices(d, labels);
      ui::menu(g, picked.name, picked.note, labels, n);
      return;
    }
    case Page::Lesson: {
      std::unique_ptr<LessonText> l(new LessonText);
      l->load(topic);
      ui::lesson(g, lesson(topic).title, kPartNames[lessonPart], l->part[lessonPart], lessonPart + 1, 4, lessonPart < 3 ? "Next" : "Quiz");
      return;
    }
    case Page::Quiz: {
      if (quizAt < 0) { std::unique_ptr<LessonText> l(new LessonText); l->load(topic); ui::quiz(g, "Quiz time!", l->question, l->answer); return; }
      std::unique_ptr<Question> held(new Question);
      Question& q = *held;
      if (!q.load(quizAt)) q.ask = "The quiz is on the memory card, in the file words.pak. Put the card in, then try again.";
      const char* a[3];
      for (int i = 0; i < 3; i++) a[i] = q.answer[quizOrder[i]];
      char head[32];
      snprintf(head, sizeof(head), "Level %d, %s", quizAt / kQuizEach + 1, quizLevelName(quizAt / kQuizEach));
      ui::quiz(g, head, q.ask, a);
      return;
    }
    case Page::Tools: ui::menu(g, "Tools", "Extra ways to look around. Every alert works without them.", kTools, 6); return;
    case Page::Board: {
      std::unique_ptr<ui::MenuRow[]> r(new ui::MenuRow[7]);
      int n = boardRows(r.get()), fit = std::max(1, ui::listRows(g));
      if (pageStart >= n) pageStart = 0;
      ui::list(g, "Board", r.get() + pageStart, std::min(fit, n - pageStart), "", n > fit ? "More" : nullptr, pageStart / fit + 1, (n + fit - 1) / fit);
      return;
    }
    case Page::Door: { char part[24]; snprintf(part, sizeof(part), "Port %u is open", port(door).number); ui::lesson(g, port(door).name, part, port(door).text, 1, 1, nullptr); return; }
    case Page::Channels: drawChannels(force); return;
    case Page::Mix: drawMix(force); return;
    case Page::Radar: {
      if (!dots) dots.reset(new (std::nothrow) Dots);
      if (!dots) return;
      static uint32_t nextLook = 0;
      if (force || int32_t(millis() - nextLook) >= 0) {
        nextLook = millis() + 1000;
        dots->count = 0;
        // The important ones first, in case there are more than fit.
        for (int pass = 0; pass < 2; pass++) around::each([](const around::Item& i, void* v) {
          Dots& d = *dots;
          if (d.count >= int(sizeof(d.blip) / sizeof(d.blip[0])) || !i.rssi || (i.group < around::OtherBluetooth) != (*static_cast<int*>(v) == 0)) return;
          d.mac[d.count] = i.mac;
          // Steps of 4 dB, so the picture only moves when something really changed.
          d.blip[d.count++] = {float(fnv1a(i.mac.b, 6) % 628) / 100, int8_t(i.rssi / 4 * 4), uint8_t(i.group), uint8_t(i.group == around::Trackers && i.ownerNear), 0};
        }, &pass);
      }
      static const uint32_t* const colours = kGroupHue;
      static const char* const names[] = {"Trackers", "Cameras", "Flippers", "Skimmers", "Suspicious", "Bluetooth", "WiFi"};
      ui::radar(g, dots->blip, dots->count, names, colours, 7, float(millis() % 4000) * 0.0015708f, force);
      return;
    }
    case Page::Game: ui::game(g, game, millis(), flashBox, flashGood, force); return;
    default: break;
  }
  std::unique_ptr<ui::MenuRow[]> hold(new ui::MenuRow[8]);
  ui::MenuRow* rows = hold.get();
  if (page == Page::Hunting) listen(millis());
  fillRows(rows, ui::listRows(g));
  if (!rowCount && pageStart) { pageStart = 0; fillRows(rows, ui::listRows(g)); }  // the last page emptied
  bool more = pageStart + rowCount < pageTotal();
  uint32_t h = fnv1a(rows, sizeof(rows[0]) * size_t(rowCount)) ^ uint32_t(more) ^ uint32_t(rowCount) << 8 ^ uint32_t(pageTotal()) << 16 ^ (rowCount ? 0 : uint32_t(scanningNow()) << 30);
  if (!force && h == drawnHash) return;
  drawnHash = h;
  const char* head = page == Page::Hunting ? "Hunt" : page == Page::Net ? "WiFi check" : page == Page::Device ? "Device" : page == Page::Mission ? "Missions" : page == Page::MyCat ? "My " PET : page == Page::Devices ? "Saved devices" : page == Page::Around ? "Nearby" : page == Page::Results ? (sweep::result().clean() ? "All clear" : "Worth a look") : page == Page::Guide ? "Learn" : page == Page::Badges ? "Badges" : page == Page::Group ? kin ? "Look-alikes" : around::title(group) : "Log";
  const char* empty = page == Page::Hunting ? (filter ? "Nothing of this kind at this moment. Still listening." : "Listening to everything around us...") : page == Page::Group && group == around::Trackers ? scanningNow() ? "Scanning now. Tags only speak every few seconds, so give it a moment..." : "No tracker is giving off a signal right now. I tell you as soon as one does. Earlier ones are in the Log." : page == Page::Devices ? "None yet. Press Allow on an alert to add one." : page == Page::Group && group == around::OnWifi ? PRODUCT_NAME " is not on a WiFi now, or is still looking." : page == Page::Group && group == around::Hackers ? "No hacking gadgets near, and no attacks in the last half hour." : page == Page::Group ? "None near right now. Still listening." : "Nothing has happened yet.";
  int fit = std::max(1, ui::listRows(g));
  ui::list(g, head, rows, rowCount, empty, more ? "More" : pageStart ? "Top" : nullptr, pageStart / fit + 1, page == Page::Net ? 1 : (pageTotal() + fit - 1) / fit, page == Page::Log ? "Clear" : page == Page::Hunting ? kFilters[filter] : page == Page::Net && radio::online() ? net.running() ? "Stop" : "Start" : page == Page::Device && openDevice() ? "Options" : nullptr, force);
}

static void launchPortal() { portal::open(); show(View::Portal); }

static void openYoru(yoru::Scr s) { yoru::enter(s); show(View::Home); }
static void openPage(Page p, int start) { openMenu(p); pageStart = start; }

// Hunt, Trackers and Nearby start from nothing each time: what was found before leaves the lists until it is heard again. The
// detectors keep what they know, so a tracker that follows you keeps its time, and the log keeps everything.
static void freshScan() {
  around::clear();
  freshAt = millis() | 1;
  bt::focus(true);
  focusUntil = (millis() + 30000) | 1;
  if (!radio::scanning()) radio::scan();
  if (radio::online()) app.startLanScan();
}

static void onDetail(Do d) {
  auto tell = [](const char* title, const char* text, bool good) { say(title, text, good ? 0x2FBF71u : 0xE8A33Du, 5000); page = backPage; pageStart = backStart; backToMenu = true; };
  switch (d) {
    case Do::Learn: openLesson(picked.topic, 0, Page::Detail); break;
    case Do::Hunt:
      if (!app.huntDevice(picked.mac)) {
        // Not heard lately. The hunt starts all the same, and shows it as soon as it speaks up.
        if (app.lan.find(picked.mac) || picked.ev.source == Source::Lan) { tell("Can't follow it", "This one is only on the WiFi, so I have to be on it too.", false); break; }
        HuntTarget h;
        h.mac = picked.mac; h.source = picked.ev.source; h.channel = picked.ev.channel;
        if (const LogEntry* l = app.log.find(picked.mac)) h.source = l->source;
        h.tag = picked.ev.threat == Threat::Tracker || picked.ev.threat == Threat::TrackerFound;
        h.last = picked.ev.rssi;
        snprintf(h.name, sizeof(h.name), "%s", picked.name);
        app.startHunt(h);
      }
      break;
    case Do::Allow: {
      bool flipper = picked.ev.threat == Threat::Flipper && picked.ev.name[0];
      bool ok = app.keep(picked.ev, ListKind::Allow, picked.name, flipper ? ByName : 0);
      tell(ok ? "Allowed" : "List full", ok ? "Find it in the menu, under Settings, Saved." : "Remove something first, in the menu under Settings, Saved.", ok);
      break;
    }
    case Do::Block: {
      bool ok = app.keep(picked.ev, ListKind::Block, picked.name, 0);
      tell(ok ? "Blocked" : "List full", ok ? "I ignore everything it sends. To take it off your WiFi, block it in your router too." : "Remove something first, in the menu under Settings, Saved.", ok);
      break;
    }
    case Do::Ports:
      if (net.running()) { tell("One moment", "I'm already checking ports. Yours has its turn too, or try again later.", false); break; }
      net.one(app.lan.hosts(), picked.mac, millis());
      if (backPage == Page::Device) openPage(Page::Device, 0); else showDevice(backPage, backStart);
      break;
    case Do::Remove: menuUntil = millis() + kMenuMs; page = Page::Remove; redraw = true; break;
    case Do::Back: openPage(backPage, backStart); break;
  }
}

// The same for lists and the radar.
static void pickItem(const around::Item& it) {
  char mac[18];
  it.mac.str(mac);
  picked = Pick();
  picked.mac = picked.ev.mac = it.mac; picked.ev.source = it.source; picked.ev.rssi = it.rssi; picked.ev.channel = it.channel; picked.hunt = true;
  picked.ev.threat = threatOf(it.group, it.topic);
  snprintf(picked.name, sizeof(picked.name), "%s", it.name);
  snprintf(picked.ev.name, sizeof(picked.ev.name), "%.20s", it.name);
  picked.topic = it.topic;
  snprintf(picked.note, sizeof(picked.note), "%s. %s%s%s", mac, signalWord(it), it.what[0] ? ", " : "", it.what);
}

static void startGame(uint32_t seed = 0) {
  gameShared = seed != 0;
  game.start(millis(), seed ? seed : esp_random());
  flashBox = -1;
  gameShown = true;
  openMenu(Page::Game);
}
static void endGame() {
  gameShown = false;
  game.stop();
  int s = game.score();
  bool best = s > app.settings.v7.best;
  if (best) { app.settings.v7.best = uint16_t(s); store::saveSettings(app.settings); }
  yoru::pet.result(s >= 10);
  if (gameShared) { gameShared = false; friends::bugScore(s); openYoru(yoru::Scr::Friends); return; }
  char text[200];
  const GameItem* m = game.missed();
  if (m && game.shields() <= 0) snprintf(text, sizeof(text), m->threat ? "%s got past you. Score %d, best %d." : "%s was a friend. Score %d, best %d.", m->name, s, app.settings.v7.best);
  else snprintf(text, sizeof(text), "Score %d, best %d.", s, app.settings.v7.best);
  say(best && s ? "New best!" : s >= 20 ? "Well guarded!" : "Good try!", text, s >= 10 || best ? 0x2FBF71u : 0xE8A33Du, 9000);
  backToMenu = true;
  page = Page::Games;
}

static void startSweep() { sweepHere = true; sweep::start(); openMenu(Page::Sweep); }

static void onMenuTap(const Screen::Tap& t) {
  auto& g = app.screen.gfx();
  menuUntil = millis() + menuMs(page);
  // Boards without touch have only BOOT, so there it launches the portal.
  if (t.button) { if (page == Page::Launch) launchPortal(); else show(View::Home); return; }
  switch (page) {
    case Page::Main:
      switch (ui::menuHit(g, 9, t.x, t.y)) {
        case -2: show(View::Home); break;
        case 0: filter = 0; hearing.reset(); freshScan(); focusUntil = 0; openMenu(Page::Hunting); break;
        case 1: groupBack = Page::Main; kin = 0; group = around::Trackers; fromHome = false; freshScan(); openMenu(Page::Group); break;
        case 2: freshScan(); openMenu(Page::Around); break;
        case 3: openMenu(Page::Radar); break;
        case 4: startSweep(); break;
        case 5: openMenu(Page::Log); break;
        case 6: openMenu(Page::Tools); break;
        case 7: playFromCat = false; openMenu(Page::Play); break;
        case 8: openMenu(Page::Settings); break;
      }
      break;
    case Page::Play:
      switch (ui::menuHit(g, 12, t.x, t.y)) {
        case -2: if (playFromCat) openYoru(yoru::Scr::Care); else show(View::Home); break;  // back to where it was opened
        case 0: openYoru(yoru::Scr::Talk); break;
        case 1: openMenu(Page::Games); break;
        case 2: openYoru(yoru::Scr::Toys); break;
        case 3: openYoru(yoru::Scr::Friends); break;
        case 4: openYoru(yoru::Scr::Style); break;
        case 5: openYoru(yoru::Scr::Train); break;
        case 6: openMenu(Page::Mission); break;
        case 7: openYoru(yoru::Scr::Dex); break;
        case 8: openMenu(Page::Guide); break;
        case 9: openMenu(Page::MyCat); break;
        case 10: openMenu(Page::Main); break;
        case 11: openMenu(Page::Settings); break;
      }
      break;
    case Page::Games: {
      int hit = ui::menuHit(g, 7, t.x, t.y);
      if (hit == 0) startGame();
      else if (hit > 0 && hit < 6) { static constexpr yoru::Scr to[] = {yoru::Scr::Duel, yoru::Scr::Copy, yoru::Scr::Pounce, yoru::Scr::Boxes, yoru::Scr::Friends}; openYoru(to[hit - 1]); }
      else if (hit == 6) openMenu(Page::Play);
      break;
    }
    case Page::Sounds: {
      int hit = ui::menuHit(g, 4, t.x, t.y);
      if (hit == 3) { openMenu(Page::Settings); break; }
      if (hit < 0) break;
      if (hit == 2) app.settings.v4.sound = 0;
      else { if (!app.settings.v4.sound || !hit) app.settings.v4.sound = 2; app.settings.v18.cat = hit == 0; }
      store::saveSettings(app.settings);
      sound::stop();
      if (hit == 0) sound::play(sound::Tune::Meow, app.settings.v4.loud); else if (hit == 1) sound::play(sound::Tune::Chirp, app.settings.v4.loud);
      redraw = true;
      break;
    }
    case Page::Launch: {
      int hit = ui::menuHit(g, 2, t.x, t.y);
      if (hit == 0) launchPortal(); else if (hit == 1) show(View::Home);
      break;
    }
    case Page::PowerOff: {
      int hit = ui::menuHit(g, 2, t.x, t.y);
      if (hit == 0) powerOff(); else if (hit == 1) show(View::Home);
      break;
    }
    case Page::Tools:
      switch (ui::menuHit(g, 6, t.x, t.y)) {
        case 0: openMenu(Page::Net); break;
        case 1: openMenu(Page::Channels); break;
        case 2: openMenu(Page::Mix); break;
        case 3: openMenu(Page::Badges); break;
        case 4: openMenu(Page::Devices); break;
        case 5: openMenu(Page::Main); break;
      }
      break;
    case Page::Channels: case Page::Mix: openMenu(Page::Tools); break;
    case Page::Door: { int row = 0; ui::ListHit hit = ui::listHit(g, t.x, t.y, row); if (hit == ui::ListHit::Back || hit == ui::ListHit::More) openPage(Page::Device, 0); break; }
    case Page::Board: {
      int row = 0;
      ui::ListHit h = ui::listHit(g, t.x, t.y, row);
      if (h == ui::ListHit::Back) { longestGap = 0; openMenu(Page::Settings); }
      else if (h == ui::ListHit::More) { pageStart += ui::listRows(g); redraw = true; }
      break;
    }
    case Page::Radar: {
      int hit = dots ? ui::radarHit(g, dots->blip, dots->count, t.x, t.y) : -1, row = 0;
      around::Item it;
      if (hit >= 0 && around::find(dots->mac[hit], it)) { pickItem(it); backPage = Page::Radar; backStart = 0; openMenu(Page::Detail); }
      else if (ui::ListHit h = ui::listHit(g, t.x, t.y, row); h == ui::ListHit::Back || h == ui::ListHit::More) openMenu(Page::Main);
      break;
    }
    case Page::Game: {
      int hit = ui::gameHit(g, t.x, t.y);
      if (hit == -2) { endGame(); break; }
      Game::Hit h = game.tap(hit, millis());
      if (h == Game::Hit::None) break;
      flashBox = hit; flashGood = h == Game::Hit::Caught; flashUntil = millis() + 220;
      if (app.settings.v4.sound && !quietNow()) sound::play(flashGood ? sound::Tune::Tick : sound::Tune::Chirp, false);
      drawMenu(false);
      break;
    }
    case Page::Settings:
      switch (ui::menuHit(g, 11, t.x, t.y)) {
        case 0: launchPortal(); break;
        case 1: openMenu(Page::Devices); break;
        case 2: openMenu(Page::Sounds); break;
        case 3: app.turnScreen(); break;
        case 4: portal::openUpdates(); openMenu(Page::Update); break;
        case 5: openMenu(Page::Always); break;
        case 6: app.settings.brightness = app.settings.brightness > 170 ? 40 : app.settings.brightness > 90 ? 255 : app.settings.brightness > 30 ? 120 : 200; store::saveSettings(app.settings); break;
        case 7: openMenu(Page::Board); break;
        case 8: openMenu(Page::You); break;
        case 9: openMenu(Page::PowerOff); break;
        case 10: openMenu(Page::Main); break;
      }
      break;
    case Page::You: {
      auto& v = app.settings.v27;
      const int hit = ui::menuHit(g, 6, t.x, t.y);
      if (hit >= 0 && hit < 3) { v.age = uint8_t(hit + 1); store::saveSettings(app.settings); redraw = true; }
      else if (hit == 3 && v.diary == 1) { v.diary = 2; store::saveSettings(app.settings); redraw = true; }
      else if (hit == 3) {  // the cat explains it first
        library::again();
        if (!words::open()) { say("No diary yet", "The diary needs the memory card, with the file words.pak on it.", 0xE8A33Du, 6000); page = Page::You; backToMenu = true; break; }
        v.diary = 0; store::saveSettings(app.settings); yoru::about(); show(View::Home);
      }
      else if (hit == 4) openMenu(Page::Forget);
      else if (hit == 5) openMenu(Page::Settings);
      break;
    }
    case Page::Forget: {
      const int hit = ui::menuHit(g, 2, t.x, t.y);
      if (hit < 0) break;
      if (hit == 0) { const bool ok = card::eraseDiary(); say(ok ? "Diary deleted" : "Not deleted", ok ? "It is gone from the memory card." : "I can't read the memory card right now.", ok ? 0x2FBF71u : 0xE8A33Du, 3000); page = Page::You; backToMenu = true; }
      else openMenu(Page::You);
      break;
    }
    case Page::Update: {
      int row = 0;
      ui::ListHit hit = ui::listHit(g, t.x, t.y, row);
      if (portal::updatesOpen() ? hit == ui::ListHit::Back || hit == ui::ListHit::More : ui::menuHit(g, 1, t.x, t.y) == 0) { portal::closeUpdates(); openMenu(Page::Settings); }
      break;
    }
    case Page::Always: {
      int hit = ui::menuHit(g, 3, t.x, t.y);
      if (hit == 2) openMenu(Page::Settings);
      else if (hit >= 0) { yoru::pet.setAlways(hit == 0); yoru::save(); redraw = true; }
      break;
    }
    case Page::Sweep: {
      int row = 0;
      ui::ListHit hit = ui::listHit(g, t.x, t.y, row);
      if (hit == ui::ListHit::Back || hit == ui::ListHit::More) { sweep::cancel(); openMenu(Page::Main); }
      break;
    }
    case Page::Lesson: {
      int row = 0;
      ui::ListHit hit = ui::listHit(g, t.x, t.y, row);
      if (hit == ui::ListHit::Back) {
        if (lessonPart) { lessonPart--; redraw = true; }
        else if (learningAlert) { learningAlert = 0; show(View::Home); }  // the alert comes straight back
        else openPage(lessonBack, lessonBack == Page::Guide ? guideStart : 0);
      } else if (lessonPart < 3) { lessonPart++; redraw = true; }
      else openMenu(Page::Quiz);
      break;
    }
    case Page::Quiz: {
      int hit = ui::quizHit(g, t.x, t.y);
      if (hit == -2) { if (learningAlert) { learningAlert = 0; show(View::Home); } else openPage(quizAt >= 0 ? Page::Guide : lessonBack, quizAt < 0 && lessonBack == Page::Guide ? guideStart : 0); break; }
      if (hit < 0) break;
      if (quizAt >= 0) {
        std::unique_ptr<Question> held(new Question);
        Question& q = *held;
        if (!q.load(quizAt)) break;
        const bool good = !quizOrder[hit];
        const int level = quizAt / kQuizEach;
        char text[230];
        if (yoru::pet.quizAnswer(quizAt, good)) {
          if (level + 1 < kQuizLevels) snprintf(text, sizeof(text), "%s Level %d is done! Next: %s.", q.because, level + 1, quizLevelName(level + 1));
          else snprintf(text, sizeof(text), "%s That was the last level. You are a Master!", q.because);
          yoru::save();
        } else if (good) snprintf(text, sizeof(text), "%s", q.because);
        else snprintf(text, sizeof(text), "It was: %s. %s", q.answer[0], q.because);
        say(good ? "That's right!" : "Not quite", text, good ? 0x2FBF71u : 0xE8A33Du, 12000);
        openQuiz();
        backToMenu = true;
        break;
      }
      std::unique_ptr<LessonText> held(new LessonText);
      LessonText& l = *held;
      if (!l.load(topic)) break;
      bool right = hit == l.right;
      int won = right ? app.team.learn(topic) : 0;
      if (won) store::saveTeam(app.team);
      if (right) yoru::did(Mission::Learn);
      char text[200];
      if (won) snprintf(text, sizeof(text), "%s %s grew %d points!", l.because, yoru::pet.name(), won);
      else snprintf(text, sizeof(text), "%s", right ? l.because : "Have another look at the lesson, then try again. There is no hurry.");
      say(right ? "That's right!" : "Not quite", text, right ? 0x2FBF71u : 0xE8A33Du, 8000);
      if (learningAlert) { learningAlert = 0; break; }
      backToMenu = true;
      page = right ? lessonBack : Page::Lesson;
      lessonPart = 0;
      pageStart = page == Page::Guide ? guideStart : 0;
      break;
    }
    case Page::Detail: {
      Do d[6]; const char* labels[6];
      int n = choices(d, labels), hit = ui::menuHit(g, n, t.x, t.y);
      if (hit >= 0) onDetail(d[hit]);
      break;
    }
    case Page::Invite: {
      int hit = ui::menuHit(g, 2, t.x, t.y);
      if (hit == -1) break;
      friends::invited(hit == 0);
      if (hit == 0) openYoru(yoru::Scr::Friends); else show(View::Home);
      break;
    }
    case Page::CardFull: {
      int hit = ui::menuHit(g, 2, t.x, t.y);
      if (hit == 0) {
        const bool ok = card::erase();
        say(ok ? "Log cleared" : "Not cleared", ok ? "There is room on my card again." : "I can't change the memory card right now.", ok ? 0x2FBF71u : 0xE8A33Du, 3000);
        backToMenu = false;
      } else if (hit > 0) show(View::Home);
      break;
    }
    case Page::Remove: {
      int hit = ui::menuHit(g, 2, t.x, t.y);
      if (hit == 0) app.forget(picked.mac);
      if (hit >= 0) openPage(backPage, backStart);
      break;
    }
    case Page::ClearLog: {
      int hit = ui::menuHit(g, 3, t.x, t.y);
      if (hit == 0) { app.clearLog(); around::clear(); show(View::Home); }  // where the counters start again from zero
      else if (hit == 1) { app.clearLog(); say("Log cleared", "A fresh start. Everything new will show up here.", 0x2FBF71u, 3000); page = Page::Log; pageStart = 0; backToMenu = true; }
      else if (hit == 2) openMenu(Page::Log);
      break;
    }
    default: {
      int row = 0;
      ui::ListHit hit = ui::listHit(g, t.x, t.y, row, page == Page::Log || page == Page::Hunting || page == Page::Net || page == Page::Device ? "Clear" : nullptr);
      if (hit == ui::ListHit::Action && page == Page::Hunting) { filter = (filter + 1) % 6; pageStart = 0; if (hearing) hearing->next = 0; redraw = true; break; }
      if (hit == ui::ListHit::Action && page == Page::Net) {
        if (net.running()) net.stop(lan::wire());
        else if (radio::online()) { uint32_t from, to; lan::range(from, to); net.start(app.lan.hosts(), from, to, millis()); }
        pageStart = 0; redraw = true;
        break;
      }
      if (hit == ui::ListHit::Action && page == Page::Device) { if (openDevice()) { backPage = Page::Device; backStart = 0; openMenu(Page::Detail); } break; }
      if (hit == ui::ListHit::Action) { openMenu(Page::ClearLog); break; }
      if (hit == ui::ListHit::More && !pageStart && rowCount >= pageTotal()) hit = ui::ListHit::Back;  // one page: Back fills the row
      if (hit == ui::ListHit::Back && page == Page::Device) { leaveDevice(); break; }
      if (hit == ui::ListHit::Back && page == Page::Group && kin) { kin = 0; openPage(Page::Group, kinStart); break; }
      if (hit == ui::ListHit::Back) { if (page == Page::Group && groupBack == Page::Main && fromHome) show(View::Home); else openMenu(page == Page::Group ? groupBack : page == Page::Badges || page == Page::Net ? Page::Tools : page == Page::Devices ? Page::Settings : page == Page::Guide || page == Page::Mission || page == Page::MyCat ? Page::Play : Page::Main); }
      else if (hit == ui::ListHit::More && (pageStart || pageStart + rowCount < pageTotal())) { pageStart = pageStart + rowCount < pageTotal() ? pageStart + rowCount : 0; redraw = true; }
      else if (hit == ui::ListHit::Row && row < rowCount) {
        if (page == Page::Badges || page == Page::Mission || page == Page::MyCat) break;
        if (page == Page::Net) { if (rowPick[row].index) { picked = rowPick[row]; showDevice(page, pageStart); } break; }
        if (page == Page::Device) { if (rowPick[row].index >= 0) { door = rowPick[row].index; openMenu(Page::Door); } break; }
        if (page == Page::Hunting) { picked = rowPick[row]; backPage = page; backStart = pageStart; if (!app.huntDevice(picked.mac)) openMenu(Page::Detail); break; }
        if (page == Page::Around) { groupBack = Page::Around; kin = 0; group = around::Group(rowPick[row].index); openMenu(Page::Group); }
        else if (page == Page::Results) {
          int k = rowPick[row].index;
          if (k < around::OtherBluetooth) { groupBack = Page::Results; kin = 0; group = around::Group(k); openMenu(Page::Group); }
          else if (k == around::OtherBluetooth) openMenu(Page::Log);
          else openLesson(Topic::Networks, 3, Page::Results);
        }
        else if (page == Page::Guide && !rowPick[row].index) { quizAt = -1; openQuiz(); openMenu(Page::Quiz); }
        else if (page == Page::Guide) { guideStart = pageStart; openLesson(rowPick[row].topic, 0, Page::Guide); }
        else if (page == Page::Group && rowPick[row].kin) { kin = rowPick[row].kin; kinStart = pageStart; openMenu(Page::Group); }
        else {
          picked = rowPick[row]; backPage = page; backStart = pageStart;
          if (picked.ev.source == Source::Lan && openDevice()) showDevice(page, pageStart); else openMenu(Page::Detail);
        }
      }
    }
  }
}

static void onTap(const Screen::Tap& t) {
  switch (view) {
    case View::Home:
      // Boards without touch have only BOOT, and it opens the portal.
      if (t.button) { openMenu(Page::Launch); break; }
      if (yoru::tap(t.x, t.y)) {
        if (yoru::wantsPlay()) { playFromCat = true; openMenu(Page::Play); }
        break;
      }
      // Wait a moment to see whether a second tap follows.
      if (firstTapAt) { firstTapAt = 0; openMenu(Page::Main); }
      else { firstTapAt = millis() | 1; tapTile = ui::homeTile(app.screen.gfx(), !(app.settings.v4.noJoin || !app.settings.ssid[0]), t.x, t.y); tapHero = yoru::onCat(t.x, t.y); }
      break;
    case View::Menu:
      onMenuTap(t);
      break;
    case View::Portal:
      if (app.settings.setupDone) { portal::close(); show(View::Home); }
      else if (t.button) {
        // Nobody can choose a board on a screen they cannot read, so BOOT tries the next one.
        app.settings.board = uint8_t(nextBoard(app.board));
        app.settings.hasTouchCal = false;
        store::saveSettings(app.settings);
        ESP.restart();
      }
      break;
    case View::Hunt:
      if (onItUntil) { onItUntil = millis() | 1; break; }  // only the sign goes
      if (thereUntil) { thereUntil = millis() | 1; break; }
      if (!t.button) {
        auto& g = app.screen.gfx();
        const bool known = app.places.knows(target.mac);
        const int hit = ui::huntHit(g, t.x, t.y);
        if (guide == Guide::Asked) { if (known && hit < 0) break; guide = known && hit == 1 ? Guide::On : Guide::Listen; ledBefore = guide == Guide::On; area = -1; redraw = true; break; }
        if (guide == Guide::Listen && known) { if (hit < 0) break; if (hit == 1) { guide = Guide::On; ledBefore = true; area = -1; redraw = true; break; } }
      }
      stopHunt();
      break;
    case View::Message:
      messageUntil = millis();
      break;
    case View::Alert: {
      const Alert* a = app.alerts.byId(shownAlert);
      if (!a) { show(View::Home); break; }
      ui::Button b[4];
      auto& g = app.screen.gfx();
      int n = ui::alertButtons(g.width(), g.height(), a->ev, b);
      if (!t.button) {
        for (int i = 0; i < n; i++) {
          if (t.x < b[i].x || t.x >= b[i].x + b[i].w || t.y < b[i].y || t.y >= b[i].y + b[i].h) continue;
          Action act = b[i].action;
          ui::pressAlert(g, b[i]);
          if (act == ActLearn) { learningAlert = shownAlert; openLesson(topicOf(a->ev.threat), 0, Page::Main); return; }
          if (act == ActDetails) {
            learningAlert = shownAlert;
            picked = Pick();
            picked.mac = a->ev.mac; picked.ev = a->ev; picked.hunt = true; picked.topic = Topic::NewDevice;
            if (const LanHost* h = openDevice()) lanTitle(*h, false, picked.name, sizeof(picked.name));
            if (radio::online() && openDevice()) net.one(app.lan.hosts(), picked.mac, millis());
            showDevice(Page::Launch, 0);
            return;
          }
          const char* result = app.act(shownAlert, act);
          if (act != ActHunt || view != View::Hunt) say(act == ActHunt ? "Not yet" : act == ActAllow ? "Allowed" : act == ActSnooze ? "Snoozed" : "Done", result, 0x2FBF71u, 6000);
          return;
        }
        if (n && t.y >= b[0].y - 6) return;  // between buttons: do nothing
      }
      app.alerts.close(shownAlert);
      show(View::Home);
      break;
    }
  }
}

void App::testSound() { sound::play(sound::Tune::Siren, settings.v4.loud); }

// Sounds each alert once, then red ones every 30 seconds for 5 minutes or until someone answers.
static void updateSound(uint32_t now) {
  static uint32_t lastId = 0, nextAt = 0;
  static int left = 0;
  const auto& s = app.settings.v4;
  sound::tick(now);
  if (view == View::Hunt) {
    if (!s.sound || !s.huntTicks || !warmth.heard() || now - warmth.heard() > patience() || sound::playing() || (int32_t(now - nextAt) < 0 && nextAt - now < 2000)) return;
    sound::play(sound::Tune::Tick, s.loud);
    float near = float(warmth.percent()) / 100;
    nextAt = now + uint32_t(1200 - near * 1100);
    return;
  }
  const Alert* a = yoru::pet.guarding() ? app.alerts.current() : nullptr;
  if (!a || !app.settings.setupDone) {
    if (lastId) { sound::stop(); lastId = 0; }
    return;
  }
  bool red = threatInfo(a->ev.threat).critical;
  if (a->id != lastId) { lastId = a->id; left = red ? 10 : 1; nextAt = now; }
  if (!left || int32_t(now - nextAt) < 0) return;
  left--;
  nextAt = now + 30000;
  if (s.sound > (red ? 0 : 1) && !quietNow()) sound::play(red ? sound::Tune::Siren : sound::Tune::Chirp, s.loud);
}

static bool signShown = false;
static void updateScreen(uint32_t now) {
  auto& g = app.screen.gfx();
  // A cat that was left alone for well over a week refuses. What happens is still written in the log.
  const Alert* a = yoru::pet.guarding() ? app.alerts.current() : nullptr;
  // Once an attack has been dealt with, the cat gets its fight. The alert always comes first.
  static Threat dealt = Threat::Count;
  if (a && !onlyPresence(a->ev.threat)) dealt = a->ev.threat;
  else if (!a && dealt != Threat::Count && view == View::Home) { yoru::fought(dealt); dealt = Threat::Count; }
  if (view == View::Message && int32_t(now - messageUntil) >= 0) {
    show(portal::isOpen() ? View::Portal : backToMenu ? View::Menu : View::Home);
    menuUntil = now + menuMs(page);
    backToMenu = false;
  }
  static bool updateShown = false;
  if (page == Page::Update && updateShown != portal::updatesOpen()) { updateShown = portal::updatesOpen(); redraw = true; }
  if (view == View::Menu && page == Page::Update && portal::updatesOpen()) menuUntil = now + kMenuMs;  // stays up until it is used or times out
  if (view == View::Menu && int32_t(now - menuUntil) >= 0) { if (page == Page::Invite) friends::invited(false); show(View::Home); }
  if (view != View::Menu) learningAlert = 0;
  // Alerts take over the screen, except while someone is hunting or setting up. Only red ones interrupt the menu.
  bool urgent = view == View::Menu && a && a->id != learningAlert && (threatInfo(a->ev.threat).critical || page == Page::Game || page == Page::Invite || page == Page::CardFull);
  // A tracker that was just found shows at once, over the menus too, unless someone is in the middle of something.
  if (view == View::Menu && a && a->ev.threat == Threat::TrackerFound)
    urgent = page != Page::Hunting && page != Page::Group && page != Page::Detail && page != Page::Remove && page != Page::ClearLog && page != Page::Update && page != Page::PowerOff && page != Page::Sweep && page != Page::Game;
  // An alert puts the game on hold. It carries on once the alert has been dealt with.
  if (gameShown && (view != View::Menu || page != Page::Game || urgent)) game.hold(now);
  if (gameShown && view == View::Home && !a) { openMenu(Page::Game); game.resume(now); }
  if (gameShown && view == View::Menu && page == Page::Game && !urgent) { menuUntil = now + kMenuMs; game.tick(now); if (game.over()) endGame(); }
  static bool netNews = false;  // it is done, and nobody has seen what it found yet
  if (net.ended() && !net.single()) {
    netDone = now | 1;
    netNews = !(view == View::Menu && page == Page::Net);
  }
  if (netNews && view == View::Home && !a && yoru::at() == yoru::Scr::Home && !yoru::busy() && !quietNow()) { netNews = false; openMenu(Page::Net); }
  if (view == View::Menu && page == Page::Net && net.running()) menuUntil = now + 60000;
  // A sweep started here ends by showing what it found.
  if (sweep::finished() && sweepHere) {
    sweepHere = false;
    if (view == View::Menu && page == Page::Sweep) {
      char text[128];
      sweep::verdict(text, sizeof(text));
      bool clean = sweep::result().clean();
      say(clean ? "All clear" : "Sweep finished", text, clean ? 0x2FBF71u : 0xE8A33Du, 7000);
      yoru::did(Mission::Sweep);
      page = Page::Results; pageStart = 0; backToMenu = true;
    } else if (view == View::Home && yoru::at() == yoru::Scr::Home) openMenu(Page::Results);
  }
  if (uint32_t seed; view == View::Home && friends::bugHunt(seed)) startGame(seed);
  if (view == View::Home && !a && yoru::at() == yoru::Scr::Home && !yoru::busy() && !quietNow()) if (const char* q = friends::invite()) {
    snprintf(inviteText, sizeof(inviteText), "%s", q);
    openMenu(Page::Invite);
    if (app.settings.v4.sound && app.settings.v18.cat) sound::play(sound::Tune::Meow, app.settings.v4.loud);
  }
  static uint32_t cardAsked = 0;  // once a day at most
  static bool cardQuiet = false;
  if (cardQuiet && now - cardAsked >= 86400000u) cardQuiet = false;
  if (view == View::Home && !a && card::nearlyFull() && !cardQuiet && yoru::at() == yoru::Scr::Home && !yoru::busy() && !quietNow()) {
    cardAsked = now;
    cardQuiet = true;
    openMenu(Page::CardFull);
  }
  // Told once each time the home WiFi goes away, not again and again.
  static uint32_t lostAt = 0;
  static bool told = false;
  bool lost = app.settings.setupDone && !app.settings.v4.noJoin && app.settings.ssid[0] && !radio::online();
  if (!lost) { if (told) yoru::offline(false); told = false; lostAt = 0; }
  else if (!lostAt) lostAt = now | 1;
  else if (!told && now - lostAt > 45000 && view == View::Home && yoru::at() == yoru::Scr::Home && !yoru::busy() && !a) {
    told = true;
    say("Not connected to WiFi", "I can't reach your home WiFi. No worry: I keep guarding by listening. Tap for OK.", 0xE8A33Du, 60000);
    return;
  }
  if (a && app.settings.setupDone && (urgent || view == View::Home || view == View::Alert || view == View::Portal)) {
    if (view != View::Alert || shownAlert != a->id || (a->repeats != shownRepeats && now % 2000 < 50)) redraw = true;
    view = View::Alert;
    if (redraw) { shownAlert = a->id; shownRepeats = a->repeats; ui::alert(g, *a, labelFor(a->ev), app.look()); redraw = false; }
  } else if (view == View::Alert) {
    show(portal::isOpen() ? View::Portal : View::Home);
  }

  static uint32_t nextHome = 0, nextHunt = 0;
  static bool wasOwn = false;
  if (view == View::Home) {
    bool own = yoru::at() != yoru::Scr::Home, stale = yoru::stale(), fresh = redraw || (stale && !player::ready());
    static ui::Frame wasFrame = ui::Frame::None;
    if (fresh || (stale && !own) || own != wasOwn || wasFrame != yoru::around()) fresh = true;
    ui::frame(wasFrame = yoru::around());
    if (fresh || stale || (!own && int32_t(now - nextHome) >= 0)) {
      if (own) yoru::draw(fresh); else drawHome(fresh);
      redraw = false; wasOwn = own; nextHome = now + 5000;
    }
    if (fresh) {
      int x, y, crop, rows;
      bool small;
      ui::homePicture(g, x, y, crop, rows, small);
      player::place(x, y, crop, rows, small);
      if (!player::ready() && yoru::around() == ui::Frame::None) drawNoCard();
      yoru::away();
    }
    yoru::frame(now);
    if (fresh) player::start();
    static bool played = false;
    bool plays = player::tick(g, millis());
    if (played && !plays) redraw = true;  // the card went away
    played = plays;
  } else if (view == View::Menu) {
    static uint32_t nextLive = 0;
    if (page == Page::Game && flashBox >= 0 && int32_t(now - flashUntil) >= 0) flashBox = -1;
    if (!redraw && (page == Page::Around || page == Page::Group || page == Page::Hunting || page == Page::Net || page == Page::Device || page == Page::Radar || page == Page::Channels || page == Page::Mix || page == Page::Sweep || page == Page::Game) && int32_t(now - nextLive) >= 0) { if (scanningNow() && (page == Page::Around || page == Page::Group)) focusUntil = (now + 5000) | 1; drawMenu(false); uint32_t took = millis() - now; nextLive = now + (page == Page::Game ? 60 : page == Page::Sweep ? 500 : page == Page::Radar ? std::max<uint32_t>(10, took) : page == Page::Hunting ? 1500 : scanningNow() || net.running() ? 1000 : 3000); }
    if (redraw) { drawMenu(true); redraw = false; nextLive = now + (page == Page::Radar || page == Page::Game ? 60 : page == Page::Hunting ? 1000 : 3000); }
  } else if (view == View::Portal && redraw) {
    ui::connect(g, app.apName, app.apKey, !app.settings.setupDone, app.settings.setupDone ? "Tap to close" : "Picture wrong? Press BOOT");
    redraw = false;
  } else if (view == View::Hunt && (redraw || (onItUntil && int32_t(now - onItUntil) >= 0) || (thereUntil && int32_t(now - thereUntil) >= 0) || (int32_t(now - nextHunt) >= 0 && !signShown))) {
    if (onItUntil && int32_t(now - onItUntil) >= 0) { onItUntil = 0; redraw = true; }
    if (thereUntil && int32_t(now - thereUntil) >= 0) { thereUntil = 0; redraw = true; }
    const bool known = app.places.knows(target.mac), leading = guide == Guide::On;
    const ui::Sign sign = onItUntil ? ui::Sign::OnIt : thereUntil ? ui::Sign::There : guide != Guide::Asked ? ui::Sign::None : known ? ui::Sign::Quiet : ui::Sign::NoPlace;
    signShown = sign != ui::Sign::None;
    static int8_t trail[60];
    static uint32_t nextTrail = 0;
    static bool led = false;
    if ((redraw && int32_t(now - nextTrail) > 6000) || led != leading) memset(trail, 0, sizeof(trail));
    led = leading;
    if (redraw || int32_t(now - nextTrail) >= 0) { memmove(trail, trail + 1, sizeof(trail) - 1); trail[sizeof(trail) - 1] = leading ? int8_t(std::max(0.0f, area)) : warmth.heard() && now - warmth.heard() < patience() ? int8_t(warmth.percent()) : 0; nextTrail = now + 1000; }
    ui::hunt(g, {target.name, warmth.rssi(), int(warmth.step()), leading ? int(area) : warmth.percent(), sign, leading ? (area - areaSlow > 3 ? 1 : area - areaSlow < -3 ? -1 : 0) : warmth.trend(), warmth.heard() ? int((now - warmth.heard()) / 1000) : -1, int(huntBefore), trail, int(sizeof(trail)), target.source == Source::Lan, yoru::pet.stage() >= 2, huntMoved, int((now - huntFrom) / 1000), target.tag, leading, known && guide == Guide::Listen, warmth.spot()}, redraw);
    redraw = false;
    nextHunt = now + 250;
  }

  if (view != View::Menu || page != Page::Radar) { ui::radarDone(); if (view != View::Menu || page != Page::Detail) dots.reset(); }
  if (view != View::Menu || (page != Page::Hunting && page != Page::Detail)) { if (hearing && view != View::Hunt) focusUntil = now | 1; hearing.reset(); }

  bool quiet = quietNow();
  static int lit = -1;
  int want = quiet && !(a && threatInfo(a->ev.threat).critical) && (view == View::Home || view == View::Alert) ? 12 : app.settings.brightness;
  if (bootguard::weakPower() && want > 60) want = 60;
  if (want != lit) { lit = want; app.screen.brightness(uint8_t(want)); }

  bool red = view == View::Alert && a && threatInfo(a->ev.threat).critical, amber = view == View::Alert && !red && !quiet;
  bool on = now % 600 < 300;
  app.screen.led((red || amber) && on, amber && on, view == View::Hunt && warmth.heard() && now - warmth.heard() < 150);
}

void setup() {
  Serial.begin(115200);
  bootguard::begin();
  uint8_t id[6];
  esp_read_mac(id, ESP_MAC_WIFI_STA);
  snprintf(app.apName, sizeof(app.apName), PRODUCT_NAME "-%02X%02X", id[4], id[5]);

  store::load(app.settings, app.lists, app.lan.known(), app.wifi.trusted(), app.log, app.journal, app.team);
  store::loadPlaces(app.places);
#ifdef SENTRY_EMULATOR
  app.settings.setupDone = app.settings.v4.noJoin = true; app.settings.board = 0;
#endif
  bool guessed = app.settings.board >= kBoardCount;
  if (!guessed && !kBoards[app.settings.board].parallel) readScreenChip();
  app.board = guessed ? detectBoard() : app.settings.board;
  Serial.printf("[board] %s%s\n", kBoards[app.board].id, guessed ? " (guessed)" : "");
  bootguard::reached(bootguard::Screen);
  // Until setup is done the board may be wrong, so keep every backlight on.
  app.screen.begin(app.settings, kBoards[app.board], !app.settings.setupDone, bootguard::weakPower());
  if (bootguard::crashed()) {
    ui::message(app.screen.gfx(), "I restarted", bootguard::story(), 0xE8A33Du);
    delay(5000);  // long enough to read or photograph
  }
  { art::Look l = app.look(); l.mood = Mood::Happy; ui::splash(app.screen.gfx(), l, firmwareVersion()); }

  bool wired = !kBoards[app.board].parallel;  // the 2.2" boards use these pins for the screen
  sound::begin(wired);
  card::begin(wired);
  if (update::wentBack()) {
    ui::message(app.screen.gfx(), "Update undone", "The new version did not start properly, so I went back to the old one. Your settings are safe.", 0xE8A33Du);
    delay(6000);
  }
  player::test();
  library::find();
  yoru::begin();
  friends::begin();
  app.alerts.recall();
  app.applySentrySettings();
  lan::begin();
  lan::setBlocked(app.lists);
  bootguard::reached(bootguard::Wifi);
  radio::begin(app.apName, bootguard::weakPower());

  if (app.settings.setupDone) {
    radio::join(app.settings);
    show(View::Home);
    // A board with neither touch nor a usable button opens its controls at every start.
    if (!app.screen.hasTouch() && kBoards[app.board].backlight == 0) { portal::open(); show(View::Portal); }
  } else {
    bootguard::reached(bootguard::Hotspot);
    portal::open();
    radio::scan();
    show(View::Portal);
  }
  bootguard::reached(bootguard::Running);
  bootguard::watch();
}

// Bluetooth waits until setup is finished, so the setup page gets the whole radio.
static void startBluetooth(uint32_t now) {
#ifdef SENTRY_EMULATOR
  app.btTried = true;
#endif
  if (app.btTried || !app.settings.setupDone) { btAt = now + kBluetoothDelayMs; return; }
  if (int32_t(now - btAt) < 0) return;
  app.btTried = true;
  if (bootguard::skipBluetooth()) { Serial.println("[bt] left off, it crashed the last start"); return; }
  bootguard::reached(bootguard::Bluetooth);
  app.btOk = bt::begin();
  bootguard::reached(bootguard::Running);
}

void loop() {
  uint32_t now = millis();
  uint32_t clock = clockNow();
  static bool dated = false;
  if (clock && !dated) { dated = true; app.journal.clockSet(clock, now / 1000 + 1); }
  app.alerts.tick(now, clock);
  radio::tick();
  startBluetooth(now);
  bt::tick();
  bootguard::tick();
  // Better a restart than a sentry that has no memory left to listen with.
  static uint32_t roomAt = 0;
  if (!roomAt || heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) > 9000) roomAt = now | 1;
  else if (now - roomAt > 60000 && now - roomAt < 0x80000000u) { saveEverything(); bootguard::restart(true); }
  readRadio(now);
  followNetwork(now);
  watchMemory("listening");  // WiFi and Bluetooth take what they need at any time
  portal::tick();
  watchMemory("portal");
  now = millis();
  update::tick();
  card::tick(now);
  library::tick(now);
  watchMemory("card log");
  updateSound(now);
  feedTeam(now);
  sweep::tick(now);

  if (restartAt && int32_t(now - restartAt) >= 0) { if (!app.wiped) { card::flush(); saveEverything(); } update::trust(); ESP.restart(); }
  if (offAt && int32_t(now - offAt) >= 0) powerOff();
  if (firstTapAt && (view != View::Home || now - firstTapAt > kDoubleTapMs)) {
    bool open = view == View::Home;
    firstTapAt = 0;
    static const around::Group kTiles[] = {around::Hackers, around::Trackers, around::Cameras, around::OnWifi, around::AllBluetooth, around::Networks};
    if (open && tapTile < 0 && tapHero) {
      if (yoru::answer()) {}
      else if (player::ready()) { yoru::stroke(); openYoru(yoru::Scr::Care); }
      else { say("Looking for the card", "This takes a few seconds.", 0x2FBF71u, 1); player::test(); library::find(); show(View::Home); if (!player::ready()) openYoru(yoru::Scr::Care); }
    }
    if (open && tapTile >= 0) { groupBack = Page::Main; fromHome = true; kin = 0; group = kTiles[tapTile]; openMenu(Page::Group); }
  }
  if (closeAt && int32_t(now - closeAt) >= 0) {
    closeAt = 0;
    if (portal::isOpen()) portal::close();
    if (view == View::Portal) show(View::Home);
  }
  if (portal::isOpen() && app.settings.setupDone && portal::finished(kPortalIdleMs)) app.closePortalSoon(1);
  if (portal::isOpen() || portal::updatesOpen()) radio::allowBackgroundScan(false);
  else if (view != View::Hunt) radio::allowBackgroundScan(true);
  if (focusUntil && int32_t(now - focusUntil) >= 0) { focusUntil = 0; if (view != View::Hunt) bt::focus(false); }

  // A WiFi target on another channel is only heard by looking there.
  if (view == View::Hunt && target.source == Source::Wifi && target.channel && target.channel != radio::channel() && !radio::scanning())
    radio::scanChannel(target.channel, target.mac);

  Screen::Tap t = app.screen.poll();
  if (app.screen.buttonHeldMs() > 8000) {
    ui::message(app.screen.gfx(), "Erasing everything", PRODUCT_NAME " is going back to a fresh start.", 0xC4161Cu);
    store::wipe();
    delay(1500);
    ESP.restart();
  }
  yoru::tick(now);
  friends::tick(now);
  if (t.tapped) { yoru::here(); onTap(t); }
  else if (t.rub && view == View::Home) yoru::rub(t.x, t.y);
  if (calibrate) {
    calibrate = false;
    app.screen.calibrate(app.settings);
    store::saveSettings(app.settings);
    redraw = true;
  }
  if (view != View::Home) { player::stop(); yoru::away(); }
  if (portal::isOpen() || portal::updatesOpen()) player::release();  // the phone needs the memory more
  watchMemory("menus");
  updateScreen(millis());  // a tap may be newer than the start of this round
  watchMemory("pictures");
  static uint32_t lastRound = 0;
  uint32_t round = millis();
#ifdef SENTRY_EMULATOR
  static uint32_t told = 0;
  static int tour = 0;   // through all of the cat's screens and most pages, to see that nothing breaks and how much memory it takes
  if (round > 20000u + uint32_t(tour) * 7000u) {
    static constexpr Page kTour[] = {Page::Hunting, Page::Radar, Page::MyCat, Page::Board, Page::Around, Page::Guide, Page::Channels, Page::Mix, Page::Sweep};
    if (tour % 25 < 16) openYoru(yoru::Scr(tour % 25)); else openPage(kTour[tour % 25 - 16], 0);
    Serial.printf("[tour] %d\n", tour++);
  }
  if (round - told > 5000) { told = round; Serial.printf("[test] %s, %.1f a second, %u KB/s used, free %u, lowest %u, pause %u ms, view %d\n", player::ready() ? "plays" : "no card", double(player::stats().now), unsigned(player::stats().used), unsigned(freeNow()), unsigned(freeLow()), unsigned(longestGap), int(view)); }
#endif
  if (lastRound && view == View::Home) longestGap = std::max(longestGap, round - lastRound);
  lastRound = view == View::Home ? round : 0;
  delay(2);
}
