#include "netcheck.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>

#include "camera_match.h"
#include "gadget.h"

namespace mc {

// Saved nowhere, but the bits in LanHost follow this order.
static const Port kList[kPorts] = {
  {23, Risk::Risky, "Telnet", "Not protected", "Telnet is an old way to control a device from afar. It sends passwords unprotected, and malware looks for it all the time. Turn it off in the device's settings. If you can't, update the device or replace it."},
  {2323, Risk::Risky, "Telnet", "Not protected", "Telnet is an old way to control a device from afar, here on its second usual number. It sends passwords unprotected, and malware looks for it. Turn it off in the settings, or update or replace the device."},
  {5555, Risk::Risky, "Debugging", "Lets others in", "This is most likely Android's debugging door, often left open on TV boxes. Someone on your WiFi could install apps through it. Turn off USB or network debugging in its developer settings."},
  {21, Risk::Risky, "FTP", "Not protected", "FTP shares files without protecting them or the password. Turn it off if you don't use it. If you do, choose SFTP instead."},
  {445, Risk::Look, "File sharing", "PC or storage", "This device shares files or printers with your WiFi. That is normal for a computer or a storage box you share from. Otherwise turn file sharing off, and always keep a password on it."},
  {3389, Risk::Look, "Remote desktop", "Used from afar", "Someone who knows the password can use this computer from another one. Turn Remote Desktop off if you never use it. Never open it to the internet in your router."},
  {5900, Risk::Look, "Screen sharing", "Used from afar", "This shares the device's screen, and often its mouse and keyboard. Turn it off if you don't use it, or give it a strong password."},
  {554, Risk::Look, "Video stream", "Likely a camera", "This device can stream video, so it is most likely a camera or a recorder. If it is yours, change its standard password and update it. If you don't know it, find out where it is: Hunt can lead you there."},
  {22, Risk::Look, "SSH", "Remote control", "SSH controls a device from afar, and it is protected. It is normal on a Raspberry Pi, a server or a storage box. Use a strong password, and turn it off where you don't need it."},
  {80, Risk::Fine, "Web page", "Very common", "This device has a web page, usually for its settings. That is normal for routers, printers and smart gadgets. Make sure that it doesn't use the standard password any more."},
  {8080, Risk::Fine, "Web page", "Quite common", "This device has a web page on the second usual number, often for settings or a camera. Make sure that it doesn't use a standard password."},
  {9100, Risk::Fine, "Printing", "Printer: normal", "Printers take their work through this door. Nothing to do if it is your printer. Keep it updated."},
  {8009, Risk::Fine, "Casting", "TV: normal", "Phones use this to send videos and music to a TV or a speaker with Google Cast. Nothing to do if it is yours."},
  {62078, Risk::Fine, "iPhone sync", "iPhone: normal", "iPhones and iPads keep this open to sync with a computer. It only works with computers they trust. Nothing to do."},
};
enum { Telnet, Telnet2, Adb, Ftp, Smb, Rdp, Vnc, Rtsp, Ssh, Http, Http2, Print, Cast, Iphone };

const Port& port(int i) { return kList[i >= 0 && i < kPorts ? i : 0]; }

int worstPort(const LanHost& h) {
  for (int i = 0; i < kPorts; i++) if (h.open & 1u << i) return i;  // the list starts with the worst
  return -1;
}

static bool has(const char* name, const char* part) {
  for (; *name; name++) {
    int i = 0;
    while (part[i] && tolower(uint8_t(name[i])) == part[i]) i++;
    if (!part[i]) return true;
  }
  return false;
}

const char* lanType(const LanHost& h, bool router, bool& sure) {
  sure = true;
  if (router) return "Router";
  if (cameraMaker(h.mac)) return "Camera";
  const auto open = [&](int i) { return bool(h.open & 1u << i); };
  if (open(Iphone)) return "iPhone or iPad";
  if (open(Print)) return "Printer";
  sure = false;
  static const struct { const char *part, *type; } names[] = {
    {"iphone", "iPhone"}, {"ipad", "iPad"}, {"macbook", "Mac"}, {"imac", "Mac"}, {"mac-mini", "Mac"}, {"watch", "Smart watch"}, {"galaxy", "Android phone or tablet"},
    {"pixel", "Android phone or tablet"}, {"android", "Android phone or tablet"}, {"redmi", "Android phone or tablet"}, {"oneplus", "Android phone or tablet"},
    {"desktop-", "Windows computer"}, {"laptop", "Laptop"}, {"raspberry", "Raspberry Pi"}, {"chromecast", "TV or streaming stick"}, {"firetv", "TV or streaming stick"},
    {"fire-tv", "TV or streaming stick"}, {"roku", "TV or streaming stick"}, {"bravia", "TV or streaming stick"}, {"appletv", "TV or streaming stick"}, {"apple-tv", "TV or streaming stick"},
    {"smart-tv", "TV or streaming stick"}, {"webos", "TV or streaming stick"}, {"printer", "Printer"}, {"playstation", "Games console"}, {"xbox", "Games console"}, {"nintendo", "Games console"},
    {"echo", "Smart speaker"}, {"homepod", "Smart speaker"}, {"google-home", "Smart speaker"}, {"sonos", "Smart speaker"}, {"doorbell", "Doorbell"}, {"camera", "Camera"}, {"ipcam", "Camera"},
    {"shelly", "Smart home gadget"}, {"tasmota", "Smart home gadget"}, {"sonoff", "Smart home gadget"}, {"esp-", "Smart home gadget"}, {"esp_", "Smart home gadget"}, {"esp32", "Smart home gadget"}, {"plug", "Smart home gadget"}, {"bulb", "Smart home gadget"}};
  if (h.name[0]) for (auto& n : names) if (has(h.name, n.part)) return n.type;
  if (open(Cast)) return "TV or speaker";
  if (open(Rtsp) || h.rtsp) return "Camera or recorder";
  if (open(Rdp)) return "Windows computer";
  static const struct { const char *brand, *type; } brands[] = {
    {"Raspberry", "Raspberry Pi"}, {"ESP32", "Smart or hobby gadget"}, {"Espressif", "Smart or hobby gadget"}, {"Tuya", "Smart home gadget"}, {"Shelly", "Smart home gadget"}, {"Philips Hue", "Smart lights"}, {"SwitchBot", "Smart home gadget"},
    {"Tado", "Heating control"}, {"Ecobee", "Heating control"}, {"Netatmo", "Smart home gadget"}, {"Sonos", "Smart speaker"}, {"Bose", "Speaker"}, {"Roku", "TV or streaming stick"}, {"Vizio", "TV"}, {"Hisense", "TV"}, {"Skyworth", "TV"},
    {"Nintendo", "Games console"}, {"Valve", "Games console"}, {"Ring", "Doorbell or camera"}, {"Blink", "Camera"}, {"Epson", "Printer"}, {"Brother", "Printer"}, {"Canon", "Printer or camera"}, {"Synology", "Storage box"}, {"QNAP", "Storage box"},
    {"iRobot", "Robot vacuum"}, {"Roborock", "Robot vacuum"}, {"Tesla", "Car or charger"}, {"PC (", "Computer"}, {"Intel PC", "Computer"}, {"Gigabyte", "Computer"}, {"MSI", "Computer"}};
  if (const char* b = brandOf(h.mac)) for (auto& k : brands) if (!strncmp(b, k.brand, strlen(k.brand))) return k.type;
  if (madeUp(h.mac)) return "Phone or laptop";
  return "Unknown";
}

static size_t add(char* out, size_t cap, size_t n, const char* f, ...) {
  if (n + 1 >= cap) return n;
  va_list a;
  va_start(a, f);
  int k = vsnprintf(out + n, cap - n, f, a);
  va_end(a);
  return k < 0 ? n : std::min(cap - 1, n + size_t(k));
}

static int countChecked(const LanHost& h) { int n = 0; for (int i = 0; i < kPorts; i++) n += h.checked >> i & 1; return n; }

void portsText(const LanHost& h, char* out, size_t cap) {
  if (!cap) return;
  out[0] = 0;
  size_t n = 0;
  for (int i = 0; i < kPorts; i++) if (h.open & 1u << i) n = add(out, cap, n, "%s%u %s", n ? ", " : "", kList[i].number, kList[i].name);
  if (n) return;
  const int c = countChecked(h);
  if (!c) snprintf(out, cap, "not checked yet");
  else if (!h.answered) snprintf(out, cap, "no answer to %d tries", c);
  else snprintf(out, cap, "none of %d open", c);
}

void reportText(const LanHost& h, bool router, uint32_t now, char* out, size_t cap) {
  char ip[16], ports[150];
  bool sure;
  const char* type = lanType(h, router, sure);
  const char* brand = brandOf(h.mac);
  ipStr(h.ip, ip);
  portsText(h, ports, sizeof(ports));
  size_t n = add(out, cap, 0, "%sType: %s%s. Maker: %s. IP %s. ", h.fresh ? "New device. " : "", type, sure || !strcmp(type, "Unknown") ? "" : " (likely)", brand ? brand : madeUp(h.mac) ? "hidden" : "unknown", ip);
  n = add(out, cap, n, "%s address. First seen %u min ago. Open ports: %s", madeUp(h.mac) ? "Private" : "Fixed", unsigned((now - h.born) / 60000), ports);
}

void NetCheck::start(LanHost* hosts, uint32_t from, uint32_t to, uint32_t now) {
  if (on_) return;
  only_ = Mac();
  begin(hosts, from, to, now);
}

void NetCheck::begin(LanHost* hosts, uint32_t from, uint32_t to, uint32_t now) {
  if (on_) return;
  for (int i = 0; i < LanDetector::kMaxHosts; i++) if (LanHost& h = hosts[i]; only_.isZero() || h.mac == only_) { h.knocked = h.checked = h.open = 0; h.answered = false; }
  memset(slowAt_, 0, sizeof(slowAt_));
  first_ = next_ = from; end_ = to;
  began_ = quietAt_ = now; stepAt_ = addressAt_ = now - 60000;
  cur_ = -1; percent_ = 0; on_ = true; ended_ = false;
}

void NetCheck::one(LanHost* hosts, const Mac& m, uint32_t now) {
  if (on_) return;
  only_ = m;
  begin(hosts, 1, 0, now);  // no addresses to look through
}

void NetCheck::stop(Wire& w) {
  for (Try& t : try_) if (t.handle >= 0) { w.hangUp(t.handle); t.handle = -1; }
  on_ = false;
}

void NetCheck::knock(Wire& w, LanHost& h, int i, uint32_t now) {
  int p = 0;
  while (p < kPorts && h.knocked & 1u << p) p++;
  if (p >= kPorts) return;
  for (Try& t : try_) if (t.handle < 0) {
    stepAt_ = now;
    t.handle = w.knock(h.ip, kList[p].number);
    if (t.handle < 0) return;  // later again
    t.port = uint8_t(p); t.at = now; t.mac = h.mac;
    h.knocked |= uint16_t(1u << p);
    slowAt_[i] = uint16_t((now - began_) / 100 + 1);
    return;
  }
}

void NetCheck::tick(Wire& w, LanHost* hosts, uint32_t myIp, uint32_t now) {
  if (!on_) return;
  if (!myIp || now - began_ > kMostMs) { stop(w); return; }
  bool busy = false;
  for (Try& t : try_) {
    if (t.handle < 0) continue;
    Answer a = w.answer(t.handle);
    if (a == Waiting && now - t.at < kWaitMs) { busy = true; continue; }
    w.hangUp(t.handle);
    t.handle = -1;
    for (int i = 0; i < LanDetector::kMaxHosts; i++) {
      LanHost& h = hosts[i];
      if (!h.used || h.mac != t.mac) continue;
      h.checked |= uint16_t(1u << t.port);
      if (a == Open) h.open |= uint16_t(1u << t.port);
      if (a == Open || a == Shut) h.answered = true;
      if (a == Open && kList[t.port].number == 554) h.rtsp = true;
      if (h.checked == (1u << kPorts) - 1) h.tell = true;  // its report goes on the card again
    }
  }
  constexpr uint16_t kAll = (1u << kPorts) - 1;
  // How far it is: every address counts for one, every door too.
  uint32_t all = end_ >= first_ ? end_ - first_ + 1 : 0, done = next_ - first_;
  int todo = -1, slow = -1;
  bool left = false;
  for (int i = 0; i < LanDetector::kMaxHosts; i++) {
    const LanHost& h = hosts[i];
    if (!wanted(h) || h.ip == myIp) continue;
    all += kPorts;
    for (int p = 0; p < kPorts; p++) done += h.knocked >> p & 1;
    if (h.knocked == kAll) continue;
    left = true;
    const char* b = brandOf(h.mac);
    const bool sentry = b && (!strncmp(b, "ESP32", 5) || !strncmp(b, "Espressif", 9));
    if (!sentry) { if (todo < 0) todo = i; }
    else if (slow < 0 && (!slowAt_[i] || (now - began_) / 100 + 1 - slowAt_[i] >= kSlowMs / 100)) slow = i;
  }
  percent_ = std::max(percent_, std::min(99, all ? int(done * 100 / all) : 0));
  if (left || busy || next_ <= end_) quietAt_ = now;
  else if (now - quietAt_ > (single() ? 0 : kGraceMs)) { on_ = false; ended_ = true; percent_ = 100; return; }
  if (!w.roomy() || now - stepAt_ < kStepMs) return;
  bool space = false;
  for (Try& t : try_) space |= t.handle < 0;
  // Doors of the device it is at. Its address is known by now, so nobody else notices these.
  if (cur_ >= 0 && (!wanted(hosts[cur_]) || hosts[cur_].knocked == kAll)) cur_ = -1;
  if (cur_ >= 0) { if (space) knock(w, hosts[cur_], cur_, now); return; }
  if (now - addressAt_ < kAddressMs) return;
  if (space && slow >= 0) { addressAt_ = now; knock(w, hosts[slow], slow, now); }
  else if (space && todo >= 0) { addressAt_ = now; cur_ = todo; knock(w, hosts[todo], todo, now); }
  else if (next_ <= end_) {
    addressAt_ = now;
    // Those it knows already don't have to be asked.
    for (bool known = true; known && next_ <= end_;) {
      known = next_ == myIp;
      for (int i = 0; i < LanDetector::kMaxHosts; i++) known |= hosts[i].used && hosts[i].ip == next_;
      if (!known) w.ask(next_);
      next_++;
    }
  }
}

}  // namespace mc
