#include "around.h"

#include <Arduino.h>

#include <algorithm>
#include <memory>
#include <new>

#include "app.h"
#include "core/camera_match.h"
#include "core/crowd.h"

namespace around {

using namespace mc;

static constexpr uint32_t kFreshMs = 300000;  // what can still be hunted

const char* title(Group g) {
  static const char* const names[] = {"Trackers", "Cameras", "Flipper Zeros", "Skimmer parts", "Suspicious gadgets", "Other Bluetooth", "WiFi networks", "On your WiFi"};
  if (g == AllBluetooth) return "Bluetooth";
  if (g == Hackers) return "Hackers";
  return g < GroupCount ? names[g] : "";
}

static Topic topicFor(Group g, bool flock, bool glasses) {
  static const Topic of[] = {Topic::Trackers, Topic::Cameras, Topic::Flipper, Topic::Skimmer, Topic::Tools, Topic::Gadgets, Topic::Networks, Topic::NewDevice};
  return flock ? Topic::PlateCameras : glasses ? Topic::Glasses : of[g];
}

static bool bleRepeat[BleDetector::kMax], apRepeat[WifiDetector::kMaxAps];
static uint8_t apPoints[WifiDetector::kMaxAps];
static uint32_t sortedAt = 0;
static bool sorted = false;
static void sortOut(uint32_t now) {
  if (sorted && now - sortedAt < 1000) return;
  sorted = true;
  sortedAt = now;
  bleRepeats(app.ble.records(), BleDetector::kMax, now, bleRepeat);
  apRepeats(app.wifi.aps(), WifiDetector::kMaxAps, now, apRepeat, apPoints);
}
bool repeated(int i) { sortOut(millis()); return bleRepeat[i] && !app.ble.records()[i].notable() && !app.ble.records()[i].typed; }

// Near: in range, each thing once. Repeats: every address in range. All: also what went quiet a few minutes ago or was cleared.
enum class Walk { Near, Repeats, All, Unnoted };
static bool full;  // for Unnoted: no more room
static void walk(void (*fn)(const Item&, void*), void* ctx, Walk how) {
  uint32_t now = millis();
  bool all = how == Walk::All;
  if (how == Walk::Near) sortOut(now);
  const BleRecord* r = app.ble.records();
  for (int i = 0; i < BleDetector::kMax; i++) {
    // A moment later its name is usually known too.
    if (how == Walk::Unnoted ? full || !r[i].used || r[i].noted || now - r[i].firstSeen < 4000 || (r[i].hits < 3 && !r[i].notable() && r[i].source != Source::Classic)
        : all ? !r[i].used || now - r[i].lastSeen > kFreshMs : !r[i].near(now)) continue;
    if (how == Walk::Near && repeated(i)) continue;
    if (how == Walk::Near && (r[i].typed || r[i].kind == BleKind::Flipper)) {  // it was just heard under its other address
      bool other = false;
      for (int k = 0; k < BleDetector::kMax && !other; k++) other = k != i && (r[k].typed || r[k].kind == BleKind::Flipper) && r[k].near(now) && int32_t(r[k].lastSeen - r[i].lastSeen) > 0 && sameFlipper(r[k].mac, r[i].mac);
      if (other) continue;
    }
    Item it;
    it.mac = r[i].mac; it.source = r[i].source; it.rssi = r[i].strength.value(); it.far = r[i].strength.far();
    it.minutes = r[i].minutes();
    it.ownerNear = ownerNear(r[i].kind);
    const char* what = bleKindName(r[i].kind);
    it.group = isTracker(r[i].kind) ? Trackers : isCamera(r[i].kind) ? Cameras : r[i].kind == BleKind::Flipper ? Flippers
               : r[i].kind == BleKind::SkimmerModule ? Skimmers : OtherBluetooth;
    it.topic = topicFor(it.group, r[i].kind == BleKind::FlockGear, r[i].kind == BleKind::CameraGlasses || r[i].kind == BleKind::MetaGear);
    it.pairing = r[i].pairing(now);
    if (r[i].typed) {
      const ListEntry* l = app.lists.match(it.mac, nullptr);
      if (!l || l->kind != ListKind::Allow) { it.group = Tools; it.topic = Topic::Keyboard; what = "acts as a keyboard"; }
    }
    char title[40];
    bleTitle(r[i], title, sizeof(title));
    it.named = title[0] != 0;
    snprintf(it.name, sizeof(it.name), "%.32s", it.named ? title : "Unnamed device");
    if (r[i].name[0]) {
      if (what[0] && r[i].kind != BleKind::PopUp) snprintf(it.what, sizeof(it.what), "%s", what);
      else { char says[40]; describe(r[i].clues, r[i].mac, r[i].privateAddress, says, sizeof(says)); snprintf(it.what, sizeof(it.what), "%.27s", says); }
    }
    // Nameless ones with the same description can't be told apart, unless the person saved one.
    if (it.group == OtherBluetooth && !it.pairing && !r[i].name[0] && app.lists.find(it.mac) == ListKind::None) it.kin = fnv1a(it.name, strlen(it.name)) << 1 | it.far | 2;
    it.ago = now - r[i].lastSeen;
    fn(it, ctx);
    if (how == Walk::Unnoted && !full) r[i].noted = true;
  }
  const ApRecord* a = app.wifi.aps();
  for (int i = 0; i < WifiDetector::kMaxAps; i++) {
    if (how == Walk::Unnoted ? full || !a[i].used || a[i].noted || now - a[i].firstSeen < 3000 : all ? !a[i].used || now - a[i].lastSeen > kFreshMs : !a[i].near(now)) continue;
    Item it;
    it.mac = a[i].bssid; it.source = Source::Wifi; it.rssi = a[i].strength.value(); it.far = a[i].strength.far(); it.channel = a[i].channel;
    const char* maker = cameraMaker(a[i].bssid);
    const char* tool = attackTool(a[i].bssid, a[i].ssid, !a[i].sec.locked());
    if (!tool && a[i].told) tool = "Porkchop";
    bool flock = flockWifi(a[i].bssid, a[i].ssid);
    it.group = tool || a[i].fake ? Tools : maker || flock || cameraSsid(a[i].ssid) ? Cameras : Networks;
    if (how == Walk::Near && it.group == Networks) { if (apRepeat[i]) continue; it.points = apPoints[i]; }
    it.topic = topicFor(it.group, flock && !tool, false);
    snprintf(it.name, sizeof(it.name), "%s", tool ? tool : flock ? "Flock Safety camera" : a[i].ssid[0] ? a[i].ssid : maker ? maker : "Hidden network");
    if (a[i].fake) { snprintf(it.what, sizeof(it.what), "possible fake"); it.topic = Topic::EvilTwin; }
    else if (const char* b = brandOf(a[i].bssid)) snprintf(it.what, sizeof(it.what), "%s", b);
    it.ago = now - a[i].lastSeen;
    fn(it, ctx);
    if (how == Walk::Unnoted && !full) a[i].noted = true;
  }
  LanHost* h = app.lan.hosts();
  for (int i = 0; i < LanDetector::kMaxHosts; i++) {
    if (how == Walk::Unnoted ? full || !h[i].used || h[i].noted : !h[i].used || (h[i].hidden && !all)) continue;
    bool camera = cameraMaker(h[i].mac) || h[i].rtsp;
    Item it;
    char title[40];
    lanTitle(h[i], h[i].mac == app.lan.gatewayMac(), title, sizeof(title));
    snprintf(it.name, sizeof(it.name), "%.32s", title);
    if (const char* b = h[i].name[0] ? brandOf(h[i].mac) : nullptr) snprintf(it.what, sizeof(it.what), "%s", b);
    it.mac = h[i].mac; it.source = Source::Lan; it.ip = h[i].ip; it.ago = now - h[i].lastSeen;
    it.group = Cameras; it.topic = Topic::Cameras;
    if (how == Walk::Unnoted) { if (!camera) it.group = OnWifi; fn(it, ctx); if (!full) h[i].noted = true; continue; }
    if (camera) fn(it, ctx);  // cameras are in both lists
    it.group = OnWifi;
    if (!camera) it.topic = Topic::NewDevice;
    fn(it, ctx);
  }
}

void each(void (*fn)(const Item&, void*), void* ctx, bool repeats) { walk(fn, ctx, repeats ? Walk::Repeats : Walk::Near); }

void unnoted(bool (*fn)(const Item&)) { full = false; walk([](const Item& i, void* f) { if (!full) full = !reinterpret_cast<bool (*)(const Item&)>(f)(i); }, reinterpret_cast<void*>(fn), Walk::Unnoted); }

static bool hacking(const Item& i) {
  if (i.group != Flippers && i.group != Skimmers && i.group != Tools) return false;
  const ListEntry* l = app.lists.match(i.mac, i.group == Flippers ? i.name : nullptr);
  return !l || l->kind != ListKind::Allow;
}
static void eachHacker(void (*fn)(const Item&, void*), void* ctx) {
  static Mac there[24];
  static int n;
  n = 0;
  struct Pass { void (*fn)(const Item&, void*); void* ctx; } p = {fn, ctx};
  each([](const Item& i, void* c) { if (!hacking(i)) return; if (n < 24) there[n++] = i.mac; Pass& q = *static_cast<Pass*>(c); q.fn(i, q.ctx); }, &p);
  const Alert* who[12];
  int m = app.alerts.attackers(who, 12);
  for (int i = 0; i < m; i++) {
    const Event& e = who[i]->ev;
    bool known = false;
    for (int k = 0; k < n; k++) known |= there[k] == e.mac;
    if (known) continue;
    Item it;
    it.mac = e.mac; it.source = e.source; it.rssi = e.rssi; it.channel = e.channel; it.group = Hackers; it.topic = topicOf(e.threat); it.attack = e.threat;
    it.ago = millis() - who[i]->at;
    snprintf(it.name, sizeof(it.name), "%.32s", threatInfo(e.threat).title);
    fn(it, ctx);
  }
}
int hackers() { int n = 0; eachHacker([](const Item&, void* c) { ++*static_cast<int*>(c); }, &n); return n; }

// Something notable matters however far away it is.
static bool counts(const Item& i) { return !i.far || (i.group != OtherBluetooth && i.group != Networks); }

int bluetooth() {
  int n = 0;
  each([](const Item& i, void* c) { *static_cast<int*>(c) += counts(i) && (i.source == Source::Ble || i.source == Source::Classic); }, &n);
  return n;
}

static Steady steadyBluetooth, steadyNetworks;
void steady(int& bt, int& networks) {
  static uint32_t at = 0;
  static bool any = false;
  uint32_t now = millis();
  if (!any || now - at >= 3000) {
    int n[GroupCount];
    count(n);
    steadyBluetooth.add(bluetooth());
    steadyNetworks.add(n[Networks]);
    any = true;
    at = now;
  }
  bt = steadyBluetooth.value();
  networks = steadyNetworks.value();
}

void clear() {
  app.ble.hideAll(); app.wifi.hideAll(); app.lan.hideAll();
  steadyBluetooth.clear(); steadyNetworks.clear();
  sorted = false;
}

void count(int out[GroupCount], int* far) {
  struct Tally { int* out; int* far; } t = {out, far};
  for (int i = 0; i < GroupCount; i++) { out[i] = 0; if (far) far[i] = 0; }
  each([](const Item& i, void* c) { Tally& q = *static_cast<Tally*>(c); if (counts(i)) q.out[i.group]++; else if (q.far) q.far[i.group]++; }, &t);
}

int unusual(int out[OtherBluetooth]) {
  struct Tally { int* out; int total; } t = {out, 0};
  for (int i = 0; i < OtherBluetooth; i++) out[i] = 0;
  each([](const Item& i, void* c) {
    Tally& q = *static_cast<Tally*>(c);
    if (i.group >= OtherBluetooth || i.ownerNear) return;
    const ListEntry* l = app.lists.match(i.mac, i.group == Flippers ? i.name : nullptr);
    if (l && l->kind == ListKind::Allow) return;
    q.out[i.group]++; q.total++;
  }, &t);
  return t.total;
}

// Close by comes first, then devices that say what they are, then the strongest. Addresses break ties, so the order is always the same.
struct Key { Mac mac; Threat attack; bool far, named; int8_t rssi; uint8_t alike; uint32_t ip, kin; };
static bool before(const Key& a, const Key& b) {
  if (a.attack != b.attack) return a.attack < b.attack;  // attacks before devices
  if (a.ip != b.ip) return a.ip < b.ip;
  if (a.far != b.far) return b.far;
  if (a.named != b.named) return a.named;
  return a.rssi != b.rssi ? a.rssi > b.rssi : memcmp(a.mac.b, b.mac.b, 6) < 0;
}
static constexpr int kMost = std::max(BleDetector::kMax, std::max(WifiDetector::kMaxAps, LanDetector::kMaxHosts) * 2);
static std::unique_ptr<Key[]> keys;  // only while a list is made
struct Hold { bool mine = !keys; Hold() { if (mine) keys.reset(new (std::nothrow) Key[kMost]); } ~Hold() { if (mine) keys.reset(); } };
static bool fits(Group g, const Item& i) { return g == AllBluetooth ? i.source == Source::Ble || i.source == Source::Classic : g == Hackers || i.group == g; }
static void through(Group g, void (*fn)(const Item&, void*), void* ctx) { if (g == Hackers) eachHacker(fn, ctx); else each(fn, ctx); }

int rows(Group g, uint32_t kin) {
  Hold hold;
  if (!keys) return 0;
  struct Work { Group g; uint32_t kin; int n; } w = {g, kin, 0};
  through(g, [](const Item& i, void* c) {
    Work& q = *static_cast<Work*>(c);
    if (!fits(q.g, i) || (q.kin && i.kin != q.kin)) return;
    Key k = {i.mac, i.attack, i.far, i.named, i.rssi ? i.rssi : int8_t(-100), 1, i.source == Source::Lan ? i.ip : 0, i.kin};
    if (!q.kin && i.kin) for (int o = 0; o < q.n; o++) if (keys[o].kin == i.kin) {
      k.alike = uint8_t(keys[o].alike + 1);
      if (before(k, keys[o])) keys[o] = k; else keys[o].alike = k.alike;
      return;
    }
    if (q.n < kMost) keys[q.n++] = k;
  }, &w);
  return w.n;
}

int page(Group g, int start, Item* out, int want, uint32_t kin) {
  Hold hold;
  int n = rows(g, kin);
  if (start >= n) return 0;
  struct Work { Group g; int start, end; Item* out; } w = {g, start, std::min(n, start + want), out};
  std::partial_sort(keys.get(), keys.get() + w.end, keys.get() + n, before);
  through(g, [](const Item& i, void* c) {
    Work& q = *static_cast<Work*>(c);
    if (!fits(q.g, i)) return;
    for (int k = q.start; k < q.end; k++) if (keys[k].mac == i.mac && keys[k].attack == i.attack && (keys[k].ip != 0) == (i.source == Source::Lan && i.ip)) { q.out[k - q.start] = i; q.out[k - q.start].alike = keys[k].alike; }
  }, &w);
  return w.end - start;
}

bool find(const Mac& m, Item& out) {
  struct Want { Mac m; Item* out; bool found; } w = {m, &out, false};
  walk([](const Item& it, void* c) { Want& q = *static_cast<Want*>(c); if (!q.found && it.mac == q.m) { *q.out = it; q.found = true; } }, &w, Walk::All);
  return w.found;
}

}  // namespace around
