#include "camera_match.h"

#include "camera_ouis.h"
#include "gadget.h"

namespace mc {

const char* cameraMaker(const Mac& m) {
  uint32_t o = m.oui();
  size_t lo = 0, hi = kCameraOuiCount;
  while (lo < hi) {
    size_t mid = (lo + hi) / 2;
    if (kCameraOuis[mid].oui == o) return kCameraMakers[kCameraOuis[mid].maker];
    if (kCameraOuis[mid].oui < o) lo = mid + 1; else hi = mid;
  }
  return nullptr;
}

static bool startsWithNoCase(const char* s, const char* prefix) {
  for (; *prefix; s++, prefix++) {
    char a = *s, b = *prefix;
    if (a >= 'a' && a <= 'z') a = char(a - 32);
    if (a != b) return false;
  }
  return true;
}

static bool allOf(const char* s, size_t n, bool hex) {
  if (strlen(s) != n) return false;
  for (; *s; s++) {
    bool digit = *s >= '0' && *s <= '9', letter = (*s >= 'a' && *s <= 'f') || (*s >= 'A' && *s <= 'F');
    if (!digit && !(hex && letter)) return false;
  }
  return true;
}

// Names and address block from public research into these cameras. Many also use
// WiFi parts shared with other products, which would give false alarms.
bool flockWifi(const Mac& m, const char* s) {
  return m.oui() == kFlockOui || (startsWithNoCase(s, "FLOCK-") && allOf(s + 6, 6, true)) ||
         !strcmp(s, "Flock") || !strcmp(s, "test_flck") || !strcmp(s, "Flock Camera net.") || !strcmp(s, "FS Ext Battery");
}
bool hobbyChip(const Mac& m) {
  Mac real = m;
  real.b[0] &= uint8_t(~2);  // the ESP8266 sets this bit for its own hotspot
  const char* b = brandOf(real);
  return b && (!strncmp(b, "ESP32", 5) || !strcmp(b, "Raspberry Pi"));
}

static bool hasNoCase(const char* s, const char* what) {
  for (; *s; s++) if (startsWithNoCase(s, what)) return true;
  return false;
}
bool publicName(const char* s) {
  static const char* const kWords[] = {"FREE WIFI", "FREE WI-FI", "FREEWIFI", "FREE_WIFI", "FREE-WIFI", "FREE INTERNET", "PUBLIC WIFI", "PUBLIC WI-FI", "GUEST WIFI", "GUEST WI-FI",
    "WIFI FREE", "OPEN WIFI", "AIRPORT", "STARBUCKS", "MCDONALD", "COSTA COFFEE", "HOTEL", "WIFI GUEST"};
  for (const char* w : kWords) if (hasNoCase(s, w)) return true;
  return false;
}

const char* attackTool(const Mac& m, const char* s, bool open) {
  static const uint8_t kGrid[2][6] = {{0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD}, {0xA1, 0x00, 0x64, 0xE6, 0x0B, 0x8B}};  // the same for all of them
  if (!memcmp(m.b, kGrid[0], 6) || !memcmp(m.b, kGrid[1], 6)) return "Pwnagotchi";
  if (m.oui() == 0x001337 || (!strncmp(s, "Pineapple_", 10) && allOf(s + 10, 4, true))) return "WiFi Pineapple";
  if (!strcmp(s, "pwned")) return "ESP8266 Deauther";
  if (!strcmp(s, "MarauderOTA")) return "ESP32 Marauder";
  if (!strcmp(s, "PORTAL") && open && hobbyChip(m)) return "Marauder fake sign-in page";
  if (!strcmp(s, "USSID FATHERSHIP")) return "Porkchop";
  if (!strcmp(s, "BruceNet")) return "Bruce";
  if (!strcmp(s, "GhostNet")) return "GhostESP";
  if (!strcmp(s, "Nemo Free WiFi")) return "NEMO fake sign-in page";
  if (startsWithNoCase(s, "EVIL-M5") || startsWithNoCase(s, "EVIL-CARDPUTER")) return "Evil-M5 or Evil-Cardputer";
  if (!strcmp(s, "O.MG")) return "O.MG cable";
  return nullptr;
}

bool flockBluetoothName(const char* s) {
  return !strcmp(s, "FS Ext Battery") || (!strncmp(s, "Penguin-", 8) && allOf(s + 8, 10, false));
}

bool cameraSsid(const char* s) {
  static const char* const kPrefixes[] = {
    "IPCAM", "IPC-", "IPC_", "IP_CAM", "HDWIFICAM", "WIFICAM", "WIFI_CAM", "SPYCAM", "MINICAM",
    "ESP32-CAM", "CAMERA-", "CAMERA_", "P2PCAM", "EZVIZ_", "REOLINK", "DAP-CAM",
    "TAPO_CAM", "LOOKCAM", "HDMINICAM", "GWIPC", "YDXJ_", "ARLO_VMB_",
  };
  size_t n = strlen(s);
  if (n > 4 && !strcmp(s + n - 4, ".OSC")) return true;  // 360 degree cameras
  if (!strncmp(s, "GP", 2) && allOf(s + 2, 8, false)) return true;  // GoPro
  if (!strncmp(s, "MV", 2) && allOf(s + 2, 8, false)) return true;  // V380 mini cameras
  for (const char* p : kPrefixes) if (startsWithNoCase(s, p)) return true;
  return false;
}

}  // namespace mc
