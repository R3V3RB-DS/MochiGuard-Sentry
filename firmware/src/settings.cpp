#include "settings.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_random.h>
#include <mbedtls/pkcs5.h>

#include <algorithm>
#include <cstddef>
#include <memory>

namespace store {

static constexpr const char* kSpace = "mooncake";
static constexpr size_t kFirstSize = 200;  // before version 4
static_assert(offsetof(Settings, v4) == kFirstSize, "new settings may only go at the end");

void load(Settings& s, mc::DeviceLists& lists, mc::MacSet<96>& known, mc::MacSet<12>& trusted, mc::LogBook& log, mc::Journal& journal, mc::Team& team) {
  Preferences p;
  if (!p.begin(kSpace, true)) return;  // first start
  constexpr size_t kBuf = mc::LogBook::kMax * sizeof(mc::LogEntry);
  std::unique_ptr<uint8_t[]> hold(new uint8_t[kBuf]);
  uint8_t* buf = hold.get();
  // Settings from an older or newer version are shorter or longer, and agree on the part they share.
  size_t len = p.getBytesLength("cfg");
  if (len >= kFirstSize && len <= kBuf && p.getBytes("cfg", buf, len) == len) {
    Settings tmp;
    memcpy(static_cast<void*>(&tmp), buf, std::min(len, sizeof(tmp)));
    if (tmp.version == Settings::kVersion) {
      s = tmp;
      s.ssid[32] = 0;
      s.pass[64] = 0;
    }
  }
  static_assert(kBuf >= mc::Journal::kMax * sizeof(mc::JournalEntry), "the journal fits too");
  static_assert(kBuf >= mc::DeviceLists::kMax * sizeof(mc::ListEntry), "one buffer fits every list");
  size_t n = p.getBytesLength("lists");
  if (n && n <= kBuf && p.getBytes("lists", buf, n) == n) lists.load(buf, n);
  n = p.getBytesLength("known");
  if (n && n <= kBuf && p.getBytes("known", buf, n) == n) known.load(buf, n);
  n = p.getBytesLength("trusted");
  if (n && n <= kBuf && p.getBytes("trusted", buf, n) == n) trusted.load(buf, n);
  n = p.getBytesLength("log");
  if (n && n <= kBuf && p.getBytes("log", buf, n) == n) log.load(buf, n);
  n = p.getBytesLength("journal");
  if (n && n <= kBuf && p.getBytes("journal", buf, n) == n) journal.load(buf, n);
  n = p.getBytesLength("crumb");
  if (n && n <= kBuf && p.getBytes("crumb", buf, n) == n) team.load(buf, n);
  n = p.getBytesLength("guide");
  if (n && n <= kBuf && p.getBytes("guide", buf, n) == n) team.loadGuide(buf, n);
  n = p.getBytesLength("team");
  if (n && n <= kBuf && p.getBytes("team", buf, n) == n) team.loadTeam(buf, n);
  n = p.getBytesLength("nets");
  if (n && n <= kBuf && p.getBytes("nets", buf, n) == n) team.loadNets(buf, n);
  p.end();
}

static bool failed = false;
bool saveFailed() { bool f = failed; failed = false; return f; }

static void put(const char* key, const void* data, size_t len) {
  Preferences p;
  if (!p.begin(kSpace, false)) { failed = true; return; }
  if (!len) p.remove(key);
  else if (p.putBytes(key, data, len) != len) { failed = true; Serial.printf("[store] could not save %s\n", key); }
  p.end();
}

void saveSettings(const Settings& s) { put("cfg", &s, sizeof(s)); }
void saveLists(const mc::DeviceLists& l) { put("lists", l.blob(), l.blobSize()); }
void saveLog(const mc::LogBook& l) { put("log", l.blob(), l.blobSize()); }
void saveJournal(const mc::Journal& j) { put("journal", j.blob(), j.blobSize()); }
// Three parts, so versions 6 to 9 can still read the first two.
void saveTeam(mc::Team& t) { put("crumb", t.blob(), t.blobSize()); put("guide", t.guideBlob(), t.guideSize()); put("team", t.teamBlob(), t.teamSize()); put("nets", t.netsBlob(), t.netsSize()); }
void savePlaces(const mc::Places& p) { put("places", p.blob(), mc::Places::blobSize()); }
void loadPlaces(mc::Places& t) {
  Preferences p;
  uint8_t buf[mc::Places::blobSize()];
  if (!p.begin(kSpace, true)) return;
  size_t n = p.getBytesLength("places");
  if (n && n <= sizeof(buf) && p.getBytes("places", buf, n) == n) t.load(buf, n);
  p.end();
}
void savePals(const mc::Pals& p) { put("pals", p.blob(), mc::Pals::blobSize()); }
void loadPals(mc::Pals& t) {
  Preferences p;
  uint8_t buf[mc::Pals::blobSize()];
  if (!p.begin(kSpace, true)) return;
  if (p.getBytesLength("pals") == sizeof(buf) && p.getBytes("pals", buf, sizeof(buf)) == sizeof(buf)) t.load(buf, sizeof(buf));
  p.end();
}
void savePet(const mc::Pet& p) { put("pet", p.blob(), p.blobSize()); }
void loadPet(mc::Pet& p) {
  Preferences f;
  if (!f.begin(kSpace, true)) return;
  uint8_t b[256];
  size_t n = f.getBytesLength("pet");
  if (n && n <= sizeof(b) && f.getBytes("pet", b, n) == n) p.load(b, n);
  f.end();
}
void saveKnown(const mc::MacSet<96>& k) { put("known", k.blob(), k.blobSize()); }
void saveTrusted(const mc::MacSet<12>& t) { put("trusted", t.blob(), t.blobSize()); }

void wipe() {
  Preferences p;
  if (p.begin(kSpace, false)) { p.clear(); p.end(); }
}

static void derive(const uint8_t salt[16], const char* password, uint8_t out[32]) {
  mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, reinterpret_cast<const uint8_t*>(password), strlen(password),
                                salt, 16, 4000, 32, out);
}

void setPassword(Settings& s, const char* password) {
  esp_fill_random(s.salt, sizeof(s.salt));
  derive(s.salt, password, s.hash);
}

bool checkPassword(const Settings& s, const char* password) {
  uint8_t h[32];
  derive(s.salt, password, h);
  uint8_t diff = 0;
  for (int i = 0; i < 32; i++) diff |= h[i] ^ s.hash[i];
  return diff == 0;
}

}  // namespace store
