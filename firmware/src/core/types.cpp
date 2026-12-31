#include "name.h"
#include "types.h"

namespace mc {

static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool Mac::parse(const char* s, Mac& out) {
  if (!s || strlen(s) != 17) return false;
  Mac m;
  for (int i = 0; i < 6; i++) {
    int hi = hexVal(s[i * 3]), lo = hexVal(s[i * 3 + 1]);
    if (hi < 0 || lo < 0) return false;
    if (i < 5 && s[i * 3 + 2] != ':' && s[i * 3 + 2] != '-') return false;
    m.b[i] = uint8_t(hi << 4 | lo);
  }
  out = m;
  return true;
}

static constexpr uint8_t kDevice = ActAllow | ActHunt;
static constexpr uint8_t kLan = ActBlock | ActAllow | ActHunt;

static const ThreatInfo kInfo[] = {
  {"deauth", "WiFi knock-off attack", true, ActBlock | ActSnooze | ActHunt,
   "Someone is forging disconnect messages for your WiFi. The lasting fix is WPA3 or Protected Management Frames on the router."},
  {"deauth_nearby", "WiFi attack nearby", false, ActSnooze | ActHunt,
   "Someone nearby is forging disconnect messages for another network."},
  {"evil_twin", "Fake copy of your WiFi", true, ActBlock | kDevice,
   "An unknown access point is using your WiFi name. Do not type your WiFi password into any page that pops up."},
  {"cloned_ap", "Your router is being cloned", true, ActBlock | ActSnooze | ActHunt,
   "Your router's address is showing up on a second channel."},
  {"karma", "Trap WiFi hotspot", true, kDevice,
   "One access point is answering to many network names, hoping devices join it."},
  {"beacon_flood", "Fake WiFi flood", false, ActSnooze,
   "A burst of made-up networks. Annoying, but harmless to your WiFi."},
  {"auth_flood", "Router flood attack", true, ActSnooze,
   "A burst of fake devices is hitting your router to overload it."},
  {"pwnagotchi", "Password-capture gadget", true, kDevice,
   "A Pwnagotchi, or a tool posing as one, is nearby. It records WiFi handshakes to guess passwords. A long WiFi password defeats it."},
  {"port_scan", "Port scan", true, kLan,
   "A device on your WiFi is probing " PRODUCT_NAME " for open ports."},
  {"net_sweep", "Network sweep", true, kLan,
   "A device on your WiFi is mapping every other device."},
  {"arp_spoof", "Router impostor", true, kLan,
   "A device on your WiFi claims to be your router, which lets it read traffic. Remove it in your router's settings."},
  {"rogue_dhcp", "Rogue DHCP server", true, kLan,
   "A device that is not your router is handing out network settings."},
  {"new_device", "New device on your WiFi", false, kLan,
   PRODUCT_NAME " has not seen this device before. Allow it if it is yours."},
  {"camera", "Possible camera", false, kDevice | ActBlock,
   "This looks like a camera from its radio signal. " PRODUCT_NAME " cannot tell whether it is recording."},
  {"tracker", "Tracker staying near you", true, kDevice,
   "A tracking tag has stayed close and seems to be away from its owner. Use fox hunt to find it."},
  {"skimmer", "Possible card skimmer", true, kDevice,
   "A hobby Bluetooth module of the kind found in card skimmers. It could also be an innocent gadget."},
  {"ble_spam", "Bluetooth pop-up flood", false, ActSnooze,
   "A gadget is flooding phones with fake pairing pop-ups. Turn Bluetooth off on your phone until it stops."},
  {"flipper", "Flipper Zero nearby", false, kDevice | ActAllowAll,
   "A Flipper Zero hacking gadget has its Bluetooth on. That alone is not an attack."},
  {"returned", "Saved device is back", false, ActBlock | ActAllow | ActHunt,
   "You asked to be told when this one returned. Its details are in your lists."},
  {"hack_gadget", "Hacking gadget nearby", true, kDevice,
   "This WiFi hotspot belongs to a tool made for attacking WiFi. Do not join it."},
  {"dhcp_starve", "Network address flood", true, ActSnooze,
   "A burst of made-up devices is using up your router's addresses, so real ones cannot join. Restart the router if they are stuck."},
  {"name_poison", "Password trap on your WiFi", true, kLan,
   "A device answered for a computer that does not exist. Attackers do this to collect Windows passwords."},
  {"wifi_theft", "WiFi password theft attempt", true, ActBlock | ActSnooze | ActHunt,
   "Someone is knocking devices off your WiFi while showing a fake copy of it. Do not type your WiFi password anywhere until this stops."},
  {"fake_hotspot", "Possible fake hotspot", false, kDevice,
   "This open hotspot may be a trap that asks for passwords on a fake sign-in page. Do not join it, or type anything into it."},
  {"fake_keyboard", "Unknown Bluetooth keyboard", true, kDevice,
   "It could type commands into a computer. Refuse its pairing request. If it is yours, allow it."},
  {"pairing_mode", "Device in pairing mode", false, kDevice | ActSnooze,
   "A device nearby is open for pairing. Usually someone is just connecting a gadget. Say no to any pairing request you did not start."},
  {"tracker_found", "Tracker found", false, kDevice | ActSnooze,
   "A tracking tag is near. It may be somebody's keys. Hunt it now, before it changes its address, or press Allow if it is yours."},
};
static_assert(sizeof(kInfo) / sizeof(kInfo[0]) == size_t(Threat::Count), "one row per threat");

const ThreatInfo& threatInfo(Threat t) {
  size_t i = size_t(t);
  return kInfo[i < size_t(Threat::Count) ? i : 0];
}

bool onlyPresence(Threat t) {
  return t == Threat::Flipper || t == Threat::NewDevice || t == Threat::Camera || t == Threat::Tracker ||
         t == Threat::Skimmer || t == Threat::Pwnagotchi || t == Threat::HackGadget || t == Threat::Returned || t == Threat::FakeHotspot ||
         t == Threat::FakeKeyboard || t == Threat::PairingMode || t == Threat::TrackerFound;
}

uint8_t actionsFor(const Event& e) {
  uint8_t a = threatInfo(e.threat).actions;
  if ((e.threat == Threat::Camera || e.threat == Threat::Returned) && e.source != Source::Lan) a &= uint8_t(~ActBlock);
  if (e.threat != Threat::Returned) a |= ActLearn;
  if (e.source == Source::Lan && e.mac.isZero()) a &= uint8_t(~ActHunt);
  if (e.threat == Threat::NewDevice && !e.mac.isZero()) a = uint8_t((a & ~ActLearn) | ActDetails);  // the lesson is one step further
  return a;
}

void cleanText(char* out, size_t cap, const uint8_t* in, size_t len) {
  if (!cap) return;
  size_t o = 0;
  for (size_t i = 0; i < len && o + 1 < cap; i++) {
    if (in[i] == 0) break;
    out[o++] = (in[i] >= 0x20 && in[i] < 0x7F) ? char(in[i]) : '?';
  }
  out[o] = 0;
}

uint32_t fnv1a(const void* data, size_t len) {
  const uint8_t* p = static_cast<const uint8_t*>(data);
  uint32_t h = 2166136261u;
  while (len--) { h ^= *p++; h *= 16777619u; }
  return h;
}

}  // namespace mc
