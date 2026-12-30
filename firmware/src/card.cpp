#include "core/name.h"
#include "card.h"

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>

#include "app.h"
#include "core/clock.h"

namespace card {

static constexpr int kCs = 5, kClk = 18, kMiso = 19, kMosi = 23;
static constexpr const char* kLog = "/" PRODUCT_FILE "-log.csv";
static constexpr const char* kOld = "/" PRODUCT_FILE "-log-old.csv";
static constexpr uint32_t kMaxBytes = 1000000;  // about 10,000 events, then the older file is replaced
static constexpr uint32_t kWriteMs = 20000, kRetryMs = 600000;  // looking for a missing card stalls the sentry a little

static SPIClass spi(VSPI);
static State state = {false, false, false, 0, 0};
static bool mounted = false, held = false;
static uint32_t speed = 8000000;
static uint32_t nextAt = 8000;
static File reading;
static int part = 0;

static bool mount() {
  if (!state.possible) return false;
  if (mounted) return true;
  spi.begin(kClk, kMiso, kMosi, kCs);
  mounted = SD.begin(kCs, spi, speed, "/sd", 2, false);  // false: never format someone's card
  if (!mounted) spi.end();
  state.present = mounted;
  return mounted;
}

static void unmount() {
  if (!mounted || held) return;
  SD.end();
  spi.end();
  mounted = false;
}

bool hold(uint32_t hz) {
  if (held && mounted) return true;
  unmount();
  speed = hz;
  held = mount();
  return held;
}
void release() { held = false; unmount(); speed = 8000000; }  // slow is safe for the log

static uint32_t sizeOf(const char* path) {
  if (!SD.exists(path)) return 0;
  File f = SD.open(path, FILE_READ);
  return f ? uint32_t(f.size()) : 0;
}

void begin(bool fitted) { state.possible = fitted; }

void flush() {
  if (!app.journal.pending() || !mount()) return;
  if (sizeOf(kLog) > kMaxBytes) { SD.remove(kOld); SD.rename(kLog, kOld); }
  static constexpr const char* kBefore = "/mooncake-log.csv";  // its name up to version 12
  if (strcmp(kLog, kBefore) && !SD.exists(kLog) && SD.exists(kBefore)) SD.rename(kBefore, kLog);
  bool fresh = !SD.exists(kLog), ok = false;
  if (File f = SD.open(kLog, FILE_APPEND)) {
    ok = !fresh || f.print(mc::kCsvHead) > 0;
    char line[160];
    for (int i = app.journal.size() - 1; i >= 0 && ok; i--) {  // oldest first
      if (!app.journal.pending(i)) continue;
      size_t len = mc::csvLine(app.journal.at(i), app.settings.v4.tzMinutes, line, sizeof(line));
      ok = f.write(reinterpret_cast<const uint8_t*>(line), len) == len;
    }
    f.close();
  }
  state.full = !ok;
  if (ok) app.journal.written();
  else Serial.println("[card] could not write the log");
  unmount();
}

void tick(uint32_t now) {
  if (!state.possible || int32_t(now - nextAt) < 0) return;
  // Give a phone or the internet a chance to tell the time first, so the card gets real dates.
  bool dated = time(nullptr) > time_t(mc::JournalEntry::kRealTime);
  if (app.journal.pending() && (dated || now > 120000)) flush();
  nextAt = now + (state.present && !state.full ? kWriteMs : kRetryMs);
}

const State& check() {
  if (mount()) {
    state.bytes = sizeOf(kLog) + sizeOf(kOld);
    state.freeMb = uint32_t((SD.totalBytes() - SD.usedBytes()) >> 20);
    unmount();
    nextAt = millis();  // a card that was just put in gets what is waiting
  } else state.bytes = state.freeMb = 0;
  return state;
}

bool open(uint32_t& bytes) {
  if (!mount()) return false;
  bytes = sizeOf(kLog) + sizeOf(kOld);
  part = 0;
  if (!bytes) unmount();
  return bytes > 0;
}

int read(uint8_t* buf, int cap) {
  while (part < 2 || reading) {
    if (!reading) {
      const char* path = part++ ? kLog : kOld;
      if (SD.exists(path)) reading = SD.open(path, FILE_READ);
      continue;
    }
    int n = int(reading.read(buf, size_t(cap)));
    if (n > 0) return n;
    reading.close();
    reading = File();
  }
  return 0;
}

void close() {
  if (reading) { reading.close(); reading = File(); }
  unmount();
}

bool erase() {
  if (!mount()) return false;
  if (SD.exists(kOld)) SD.remove(kOld);
  bool ok = !SD.exists(kLog) || SD.remove(kLog);
  unmount();
  state.bytes = 0;
  return ok;
}

}  // namespace card
