#include "gadget.h"

#include "maker_data.h"

namespace mc {

template <typename T, size_t N> static constexpr size_t countOf(const T (&)[N]) { return N; }

// Starting with a small letter means that the maker goes in front.
static const char* const kNames[] = {
  "", "Apple device", "accessory", "computer", "phone", "Android phone", "iPhone, iPad or Mac", "iPhone", "Windows PC", "Xbox", "Location beacon", "watch", "audio device", "headphones", "speaker", "TV", "remote",
  "keyboard", "mouse", "gamepad", "printer", "fitness tracker", "health monitor", "scale", "light", "door lock", "sensor", "smart home gadget", "vehicle", "smart glasses", "Apple TV", "HomePod",
  "AirPods", "AirPods Pro", "AirPods Max", "Beats headphones", "Drone", "Find My tag", "AirPods left behind", "AirTag"};
static_assert(countOf(kNames) == size_t(Gadget::Count), "a name for every gadget");
const char* gadgetName(Gadget g) { return g < Gadget::Count ? kNames[int(g)] : ""; }

// Names from the memory card, for makers that are not among the common ones. The oldest makes room.
static constexpr int kCache = 20;
static struct { uint16_t id; char name[21]; } cache[kCache];
static int cached = 0, cacheAt = 0;
static uint16_t wanted[8];
static int wants = 0;

const char* makerName(uint16_t id) {
  if (id == kNoMaker) return "";
  size_t lo = 0, hi = countOf(kCompanies);
  while (lo < hi) {
    size_t mid = (lo + hi) / 2;
    if (kCompanies[mid].id == id) return kMakerText + kCompanies[mid].at;
    if (kCompanies[mid].id < id) lo = mid + 1; else hi = mid;
  }
  for (int i = 0; i < cached; i++) if (cache[i].id == id) return cache[i].name;
  for (int i = 0; i < wants; i++) if (wanted[i] == id) return "";
  if (wants < int(countOf(wanted))) wanted[wants++] = id;
  return "";
}
uint16_t makerWanted() { return wants ? wanted[0] : kNoMaker; }
void makerFound(uint16_t id, const char* name) {
  if (wants && wanted[0] == id) memmove(wanted, wanted + 1, size_t(--wants) * sizeof(wanted[0]));
  cache[cacheAt].id = id;
  snprintf(cache[cacheAt].name, sizeof(cache[0].name), "%s", name);
  if (cached < kCache) cached++;
  cacheAt = (cacheAt + 1) % kCache;
}

const char* brandOf(const Mac& m) {
  if (madeUp(m)) return nullptr;
  uint32_t o = m.oui();
  size_t lo = 0, hi = countOf(kBrandOuis);
  while (lo < hi) {
    size_t mid = (lo + hi) / 2;
    if (kBrandOuis[mid].oui == o) return kMakerText + kBrandAt[kBrandOuis[mid].brand];
    if (kBrandOuis[mid].oui < o) lo = mid + 1; else hi = mid;
  }
  return nullptr;
}

uint16_t memberMaker(uint16_t u) {
  // Service numbers that Bluetooth SIG gave to makers whose gadgets are common.
  static const struct { uint16_t uuid, maker; } known[] = {
    {0xFEF3, 0x00E0}, {0xFE9F, 0x00E0}, {0xFE2C, 0x00E0}, {0xFCF1, 0x00E0}, {0xFE50, 0x00E0}, {0xFE55, 0x00E0}, {0xFEA0, 0x00E0}, {0xFDF0, 0x00E0}, {0xFDE2, 0x00E0}, {0xFD96, 0x00E0}, {0xFD87, 0x00E0}, {0xFC73, 0x00E0}, {0xFC56, 0x00E0},
    {0xFD5A, 0x0075}, {0xFD59, 0x0075}, {0xFD69, 0x0075}, {0xFD6C, 0x0075}, {0xFD7E, 0x0075}, {0xFD4B, 0x0075}, {0xFDDB, 0x0075}, {0xFD1D, 0x0075}, {0xFC91, 0x0075},
    {0xFE95, 0x038F}, {0xFDAA, 0x038F}, {0xFDAB, 0x038F}, {0xFD2D, 0x038F}, {0xFCC0, 0x038F}, {0xFEE0, 0x0157}, {0xFEE1, 0x0157}, {0xFE07, 0x05A7}, {0xFC6A, 0x05A7}, {0xFC6B, 0x05A7},
    {0xFEBE, 0x009E}, {0xFE21, 0x009E}, {0xFDD2, 0x009E}, {0xFC8F, 0x009E}, {0xFE03, 0x0171}, {0xFE00, 0x0171}, {0xFE15, 0x0171}, {0xFCDC, 0x0171}, {0xFE61, 0x01DA}, {0xFD72, 0x01DA}, {0xFE1F, 0x0087},
    {0xFE86, 0x027D}, {0xFE35, 0x027D}, {0xFE36, 0x027D}, {0xFDEE, 0x027D}, {0xFD22, 0x027D}, {0xFD21, 0x027D}, {0xFE97, 0x022B}, {0xFE96, 0x022B}, {0xFD82, 0x012D}, {0xFD2A, 0x012D}, {0xFCE1, 0x012D},
    {0xFEB2, 0x0006}, {0xFE08, 0x0006}, {0xFEB7, 0x01AB}, {0xFEB8, 0x01AB}, {0xFDB0, 0x02B2}, {0xFDB1, 0x02B2}, {0xFE0F, 0x060F}, {0xFE4B, 0x060F}, {0xFD8A, 0x060F}, {0xFD3D, 0x0969}, {0xFD02, 0x0397}, {0xFC96, 0x0397},
    {0xFEB9, 0x00C4}, {0xFD31, 0x00C4}, {0xFC79, 0x00C4}, {0xFC52, 0x00C4}, {0xFDDF, 0x0057}, {0xFC7E, 0x0057}, {0xFC69, 0x0057}, {0xFEFF, 0x0067}, {0xFED5, 0x0055}, {0xFDCE, 0x0494}, {0xFD77, 0x03FF}, {0xFD7A, 0x03FF},
    {0xFEBC, 0x00D0}, {0xFDE3, 0x03BB}, {0xFDF7, 0x0065}, {0xFDB4, 0x0065}, {0xFCC3, 0x0065}, {0xFEAF, 0x01B5}, {0xFEB0, 0x01B5}, {0xFE0D, 0x00DC}, {0xFE0C, 0x00DC}, {0xFCF7, 0x09C6}, {0xFCF8, 0x09C6}, {0xFD70, 0x079A},
    {0xFEEE, 0x006B}, {0xFEEF, 0x006B}, {0xFE24, 0x01D1}};
  for (auto& k : known) if (k.uuid == u) return k.maker;
  return kNoMaker;
}

static void raise(Clues& c, Gadget g) { if (g > c.what) c.what = g; }

static Gadget fromAppearance(uint16_t v) {
  int sub = v & 63;
  switch (v >> 6) {
    case 0x01: return Gadget::Phone;
    case 0x02: return Gadget::Computer;
    case 0x03: return Gadget::Watch;
    case 0x05: case 0x28: return Gadget::Tv;
    case 0x06: return Gadget::Remote;
    case 0x07: return Gadget::Glasses;
    case 0x0A: case 0x21: return Gadget::Speaker;
    case 0x0C: case 0x15: return Gadget::Sensor;
    case 0x0D: case 0x11: case 0x12: return Gadget::Fitness;
    case 0x0E: case 0x10: case 0x31: case 0x34: case 0x35: return Gadget::Health;
    case 0x0F: return sub == 1 ? Gadget::Keyboard : sub == 2 || sub == 9 ? Gadget::Mouse : sub == 3 || sub == 4 ? Gadget::Gamepad : Gadget::Accessory;
    case 0x16: case 0x1F: return Gadget::Light;
    case 0x13: case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1E: case 0x20: case 0x24: return Gadget::Smart;
    case 0x1C: return Gadget::Lock;
    case 0x23: return Gadget::Vehicle;
    case 0x25: case 0x29: return Gadget::Headphones;
    case 0x2A: return Gadget::Gamepad;
    case 0x32: return Gadget::Scale;
    default: return Gadget::None;
  }
}

static void fromService(uint16_t u, Clues& c) {
  switch (u) {
    case 0xFEF3: raise(c, Gadget::Android); break;
    case 0x180D: case 0x1816: case 0x1818: case 0x1826: case 0x1814: raise(c, Gadget::Fitness); break;
    case 0x1810: case 0x1808: case 0x181F: case 0x1809: raise(c, Gadget::Health); break;
    case 0x181D: case 0x181B: raise(c, Gadget::Scale); break;
    case 0x184E: case 0x1850: raise(c, Gadget::Audio); break;
    case 0x181A: raise(c, Gadget::Sensor); break;
    case 0x1812: raise(c, Gadget::Accessory); break;
    case 0xFFF6: raise(c, Gadget::Smart); break;  // Matter, waiting to be set up
    default: break;
  }
  if (c.maker == kNoMaker) c.maker = memberMaker(u);
}

// Apple's messages come as a type, a length and data, often several in a row.
static void fromApple(const uint8_t* d, size_t n, Clues& c) {
  raise(c, Gadget::Apple);
  for (size_t i = 0; i + 1 < n;) {
    uint8_t type = d[i];
    size_t len = d[i + 1];
    const uint8_t* v = d + i + 2;
    if (i + 2 + len > n) len = n - i - 2;  // some fill the rest of the message
    switch (type) {
      case 0x02: if (len == 21) raise(c, Gadget::Beacon); break;
      case 0x06: raise(c, Gadget::Smart); break;  // a HomeKit gadget
      case 0x07:
        if (len < 3) break;
        switch (v[1] << 8 | v[2]) {
          case 0x0220: case 0x0F20: case 0x1320: case 0x1920: case 0x1B20: raise(c, Gadget::AirPods); break;
          case 0x0E20: case 0x1420: case 0x2420: raise(c, Gadget::AirPodsPro); break;
          case 0x0A20: raise(c, Gadget::AirPodsMax); break;
          case 0x0320: case 0x0520: case 0x0620: case 0x0920: case 0x0B20: case 0x0C20: case 0x1020: case 0x1120: case 0x1220: raise(c, Gadget::Beats); break;
          case 0x0055: raise(c, Gadget::AirTag); break;
          default: raise(c, Gadget::Headphones);
        }
        break;
      case 0x08: if (len == 7 && ((v[4] == 0 && v[5] == 7) || (v[4] == 7 && v[5] == 0))) raise(c, Gadget::HomePod); break;
      case 0x09: raise(c, Gadget::AppleTv); break;
      case 0x0E: raise(c, Gadget::IPhone); break;  // offers its mobile internet
      case 0x0C: case 0x0F: case 0x10: case 0x05: case 0x0D: raise(c, Gadget::ApplePhone); break;
      case 0x12: {  // Find My. Bits 4 and 5 give the type of thing: 0 is a phone, tablet or laptop.
        if (!len) break;
        int what = v[0] >> 4 & 3;
        raise(c, what == 1 ? Gadget::AirTag : what == 2 ? Gadget::FindMyTag : what == 3 ? (len >= 0x19 ? Gadget::LostAirPods : Gadget::AirPods) : Gadget::ApplePhone);
        break;
      }
      default: break;
    }
    i += 2 + len;
  }
}

void readClues(uint8_t type, const uint8_t* d, size_t n, Clues& c) {
  uint16_t id = n >= 2 ? uint16_t(d[0] | d[1] << 8) : 0;
  if (type == 0xFF && n >= 2) {
    c.maker = id;
    if (id == 0x004C) fromApple(d + 2, n - 2, c);
    else if (id == 0x0006 && n >= 4 && d[2] == 0x01) {  // Windows says what it runs on
      int on = d[3] & 31;
      if (on == 1) raise(c, Gadget::Xbox);
      else if (on == 9 || (on >= 14 && on <= 16)) raise(c, Gadget::WindowsPc);
    }
  } else if (type == 0x19 && n >= 2) raise(c, fromAppearance(id));
  else if (type == 0x16 && n >= 3) {
    if (id == 0xFFFA) raise(c, Gadget::Drone);  // drones have to say where they are
    else if (id == 0xFEAA && d[2] <= 0x30) raise(c, Gadget::Beacon);
    else fromService(id, c);
  } else if (type == 0x02 || type == 0x03) for (size_t k = 0; k + 1 < n; k += 2) fromService(uint16_t(d[k] | d[k + 1] << 8), c);
}

Gadget gadgetFromClass(uint32_t cod) {
  int minor = int(cod >> 2 & 63);
  switch (cod >> 8 & 31) {
    case 1: return Gadget::Computer;
    case 2: return Gadget::Phone;
    case 4: return minor == 1 || minor == 2 || minor == 6 ? Gadget::Headphones : minor == 5 || minor == 7 || minor == 10 ? Gadget::Speaker : minor == 8 ? Gadget::Vehicle : minor == 9 || minor == 14 || minor == 15 ? Gadget::Tv : Gadget::Audio;
    case 5: return minor >> 4 & 1 ? Gadget::Keyboard : minor >> 4 == 2 ? Gadget::Mouse : (minor & 15) == 1 || (minor & 15) == 2 ? Gadget::Gamepad : (minor & 15) == 3 ? Gadget::Remote : Gadget::Accessory;
    case 6: return minor & 32 ? Gadget::Printer : minor & 4 ? Gadget::Tv : Gadget::None;
    case 7: return minor == 1 ? Gadget::Watch : minor == 5 ? Gadget::Glasses : Gadget::None;
    case 9: return minor == 3 ? Gadget::Scale : Gadget::Health;
    default: return Gadget::None;
  }
}

void describe(const Clues& c, const Mac& m, bool privateAddress, char* out, size_t cap) {
  const char* what = gadgetName(c.what);
  const char* maker = makerName(c.maker);
  if (!maker[0] && !privateAddress) if (const char* b = brandOf(m)) maker = b;
  bool general = (what[0] >= 'a' && what[0] <= 'z') && strncmp(what, "iPhone", 6) ? true : !strcmp(what, "TV");
  if (c.what == Gadget::Smart && c.maker == 0x004C) maker = "";  // anyone's HomeKit gadget uses Apple's number
  if (!what[0]) { if (maker[0]) snprintf(out, cap, "%s device", maker); else if (cap) out[0] = 0; }
  else if (!general) snprintf(out, cap, "%s", what);
  else if (maker[0]) snprintf(out, cap, "%s %s", maker, what);
  else { snprintf(out, cap, "%s", what); if (cap && out[0] >= 'a' && out[0] <= 'z') out[0] = char(out[0] - 32); }
}

}  // namespace mc
