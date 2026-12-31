#include "core/name.h"
#include "card.h"

#include <Arduino.h>
#include <SPI.h>
#ifdef SENTRY_EMULATOR
#include <esp_flash.h>
#endif
#include <esp_timer.h>
#include <sd_diskio.h>

#include <memory>
#include <new>

#include "app.h"
#include "around.h"
#include "core/art.h"
#include "bootguard.h"
#include "core/clock.h"
#include "core/netcheck.h"
#include "fat.h"
#include "packin.h"

namespace card {

static constexpr int kCs = 5, kClk = 18, kMiso = 19, kMosi = 23;
// On the drive that the card got, see on().
static constexpr const char* kLog = "/" PRODUCT_FILE "-log.csv";
static constexpr const char* kOld = "/" PRODUCT_FILE "-log-old.csv";
static constexpr const char* kFound = "/" PRODUCT_FILE "-found.csv";
static constexpr const char* kFoundOld = "/" PRODUCT_FILE "-found-old.csv";
static constexpr const char* kDiary = "/" PRODUCT_FILE "-feelings.csv";
static constexpr const char* kDiaryOld = "/" PRODUCT_FILE "-feelings-old.csv";
static constexpr uint32_t kMaxFound = 20000000;  // about 200,000 finds, and as many again in the older file
static constexpr uint32_t kMaxBytes = 1000000;  // about 10,000 events, then the older file is replaced
static constexpr uint32_t kWorthIt = 1000000, kLowSectors = 16384;  // 8 MB left
static constexpr uint32_t kWriteMs = 60000, kRetryMs = 600000;  // looking for a missing card stalls the sentry a little
static constexpr uint32_t kRoom = 9000;         // the file system needs about 1.5 KB for a moment

static SPIClass spi(VSPI);
static State state = {};
static uint8_t drive = 0xFF;                    // set while the card is powered up and answering
static bool held = false;
static fat::Disk disk;                          // while the file system is in use
static fat::File out, in;
static uint32_t speed = 8000000, nextAt = 8000;
static int part = 0;
uint32_t bytesRead = 0, microsRead = 0;

static void leave() {
  if (!disk) return;
  char d[3] = {char('0' + drive), ':', 0};
  f_mount(nullptr, d, 0);
  disk.reset();
}
static void drop() {
  leave();
  if (drive != 0xFF) { sdcard_unmount(drive); sdcard_uninit(drive); spi.end(); }
  drive = 0xFF;
}
static bool wake() {
  if (!state.possible) return false;
  if (drive != 0xFF) return true;
  spi.begin(kClk, kMiso, kMosi, kCs);
  drive = sdcard_init(kCs, &spi, int(speed));
  if (drive == 0xFF) { spi.end(); return false; }
  if (disk_initialize(drive) & STA_NOINIT) { drop(); return false; }
  return true;
}
static bool mount() {
  if (disk) return true;
  bool ok = wake() && fat::mounts(drive) && heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) > kRoom;
  if (ok && (disk = fat::disk())) {
    char d[3] = {char('0' + drive), ':', 0};
    if (f_mount(disk.get(), d, 1) != FR_OK) leave();
  }
  const bool mounted = bool(disk);
  if (ok && !mounted) drop();
  if (ok || drive == 0xFF) state.present = mounted;
  return mounted;
}
static void unmount() {  // the card itself stays awake while it is held
  leave();
  if (!held) drop();
}

bool hold(uint32_t hz) {
#ifdef SENTRY_EMULATOR
  return true;
#endif

  if (held && drive != 0xFF && speed == hz) return true;
  held = false;
  unmount();
  speed = hz;
  held = wake();
  state.present = held;
  return held;
}
bool nearlyFull() { return state.present && state.low; }
bool awake() { return drive != 0xFF; }
void release() { held = false; unmount(); speed = 8000000; }  // slow is safe for the log

bool File::read(uint32_t sector, void* to, int count) {
  uint8_t* p = static_cast<uint8_t*>(to);
  uint32_t t = micros();
  bytesRead += uint32_t(count) * 512;
#ifdef SENTRY_EMULATOR  // no memory card there, so the file sits in the second program slot
  return esp_flash_read(nullptr, p, 0x1F0000 + sector * 512, uint32_t(count) * 512) == ESP_OK;
#endif
  while (count > 0) {
    int i = pieces - 1;
    while (i > 0 && piece[i].from > sector) i--;
    if (i < 0 || drive == 0xFF) return false;
    if (sector >= sectors) { memset(p, 0, size_t(count) * 512); break; }  // read ahead, past the end
    uint32_t end = i + 1 < pieces ? piece[i + 1].from : sectors, n = end - sector;
    if (n > uint32_t(count)) n = uint32_t(count);
    if (disk_read(drive, p, piece[i].at + (sector - piece[i].from), n) != RES_OK) return false;
    p += n * 512; sector += n; count -= int(n);
  }
  microsRead += micros() - t;
  return true;
}

Found find(int number, File& out) {
  out.pieces = 0;
#ifdef SENTRY_EMULATOR
  if (number) return Found::No;
  out.sectors = 1; out.pieces = 1;
  return Found::Yes;
#endif
  if (!mount()) return Found::No;
  Found r = Found::No;
  fat::File f = fat::file();
  char name[24];
  snprintf(name, sizeof(name), number == kWords ? "%c:/words.pak" : number == kGuests ? "%c:/guests.pak" : number ? "%c:/sentry%d.pak" : "%c:/sentry.pak", '0' + drive, number + 1);
  if (f && f_open(f.get(), name, FA_READ) == FR_OK) {
    FATFS* fs = f->obj.fs;
    uint32_t step = fs->csize, count = 0;
    out.sectors = uint32_t((f_size(f.get()) + 511) / 512);
    r = Found::Yes;
    for (uint32_t s = 0; s < out.sectors; s += step) {
      if (f_lseek(f.get(), std::min<FSIZE_t>(f_size(f.get()), FSIZE_t(s + 1) * 512)) != FR_OK) { r = Found::No; break; }
      uint32_t at = uint32_t(fs->database + LBA_t(f->clust - 2) * fs->csize);
      auto& last = out.piece[out.pieces ? out.pieces - 1 : 0];
      if (!out.pieces || at != last.at + (s - last.from)) {
        if (out.pieces == File::kPieces) { r = Found::Pieces; break; }
        out.piece[out.pieces].from = s; out.piece[out.pieces++].at = at;
      }
      if (++count % 512 == 0) bootguard::alive();
    }
    f_close(f.get());
  }
  f.reset();
  unmount();
  return r;
}

struct Path { char s[36]; };
static Path on(const char* name) { Path p; snprintf(p.s, sizeof(p.s), "%c:%s", '0' + drive, name); return p; }
static bool there(const char* name) { FILINFO i; return f_stat(on(name).s, &i) == FR_OK; }
static uint32_t sizeOf(const char* name) { FILINFO i; return f_stat(on(name).s, &i) == FR_OK ? uint32_t(i.fsize) : 0; }
static void unlink(const char* name) { f_unlink(on(name).s); }
static bool noRoom = false;  // the card took only part of it: it is full
static bool put(const char* s, size_t n) {
  UINT did = 0;
  if (!out || f_write(out.get(), s, UINT(n), &did) != FR_OK) return false;
  if (did == n) return true;
  noRoom = true;
  f_lseek(out.get(), f_tell(out.get()) - did);  // no half lines
  f_truncate(out.get());
  return false;
}
static bool shut() { bool ok = out && f_close(out.get()) == FR_OK; out.reset(); return ok; }

void begin(bool fitted) { state.possible = fitted; }

// Nothing is ever deleted without asking. The question comes while there is still some room, and only when the logs are what fills
// the card. The free space is read from the card's own note, because counting it takes seconds on a large card.
static void measure() {
  FATFS* fs = disk.get();
  DWORD left = fs->free_clst;
  if (left > fs->n_fatent - 2) {
    if (fs->fsize > 512 || f_getfree(on("").s, &left, &fs) != FR_OK) left = 0xFFFFFFFF;
  }
  const uint32_t logs = sizeOf(kLog) + sizeOf(kOld) + sizeOf(kFound) + sizeOf(kFoundOld);
  state.low = (noRoom && logs) || (logs > kWorthIt && left != 0xFFFFFFFF && uint64_t(left) * fs->csize < kLowSectors);
}

static bool appendTo(const char* path, const char* old, uint32_t most, const char* head) {
  if (sizeOf(path) > most) { unlink(old); f_rename(on(path).s, on(old).s); }
  out = fat::file();
  if (out && f_open(out.get(), on(path).s, FA_WRITE | FA_OPEN_APPEND) != FR_OK) out.reset();
  if (out && !f_size(out.get()) && !put(head, strlen(head))) shut();
  return bool(out);
}

// Everything that was found, once for each time it turns up. It goes straight from the detectors' memory to the card.
static bool foundOk = true;
static bool anyNew() {
  static bool any;
  any = false;
  around::unnoted([](const around::Item&) { any = true; return false; });
  return any;
}
// A new device gets a full report, once it had a minute to say its name. After a network check there is another one, with its ports.
static bool ripe(const mc::LanHost& h) { return h.used && h.tell && millis() - h.born > 60000; }
static bool anyReport() {
  const mc::LanHost* h = app.lan.hosts();
  for (int i = 0; i < mc::LanDetector::kMaxHosts; i++) if (ripe(h[i])) return true;
  return false;
}
static void writeReports() {
  struct Text { char what[330], line[480]; };
  std::unique_ptr<Text> t(new (std::nothrow) Text);
  mc::LanHost* h = app.lan.hosts();
  for (int i = 0; t && i < mc::LanDetector::kMaxHosts && foundOk; i++) {
    if (!ripe(h[i])) continue;
    mc::reportText(h[i], h[i].mac == app.lan.gatewayMac(), millis(), t->what, sizeof(t->what));
    size_t len = mc::reportLine({uint32_t(time(nullptr)), uint32_t(esp_timer_get_time() / 1000000), "Device report", h[i].name, t->what, h[i].mac, mc::Source::Lan, 0}, app.settings.v4.tzMinutes, t->line, sizeof(t->line));
    foundOk = put(t->line, len);
    if (foundOk) h[i].tell = false;
  }
}
static void writeFound() {
  foundOk = appendTo(kFound, kFoundOld, kMaxFound, mc::kFoundHead);
  if (foundOk) around::unnoted([](const around::Item& i) {
    static const char* const kinds[] = {"Tracker", "Camera", "Flipper Zero", "Skimmer part", "Suspicious", "Bluetooth", "WiFi network", "On your WiFi"};
    char line[260];
    uint32_t up = uint32_t(esp_timer_get_time() / 1000000), ago = i.ago / 1000, clock = uint32_t(time(nullptr));
    size_t len = mc::foundLine({clock > ago ? clock - ago : 0, up > ago ? up - ago : 0, kinds[i.group & 7], i.named ? i.name : "", i.what, i.mac, i.source, i.rssi}, app.settings.v4.tzMinutes, line, sizeof(line));
    foundOk = put(line, len);
    return foundOk;
  });
  if (foundOk) writeReports();
  if (out) foundOk = shut() && foundOk;
}

void flush() {
  bool log = app.journal.pending(), found = anyNew() || anyReport();
  if ((!log && !found) || !mount()) return;
  bool ok = true;
  if (log) {
    ok = appendTo(kLog, kOld, kMaxBytes, mc::kCsvHead);
    char line[160];
    for (int i = app.journal.size() - 1; i >= 0 && ok; i--) {  // oldest first
      if (!app.journal.pending(i)) continue;
      size_t len = mc::csvLine(app.journal.at(i), app.settings.v4.tzMinutes, line, sizeof(line));
      ok = put(line, len);
    }
    if (out) ok = shut() && ok;
    if (ok) app.journal.written();
  }
  if (ok && found) { writeFound(); ok = foundOk; }
  if (ok) noRoom = false;
  measure();
  state.full = !ok;
  if (!ok) Serial.println("[card] could not write the log");
  unmount();
}

void tick(uint32_t now) {
  if (!state.possible || int32_t(now - nextAt) < 0) return;
  // Give a phone or the internet a chance to tell the time first, so the card gets real dates.
  bool dated = time(nullptr) > time_t(mc::JournalEntry::kRealTime);
  if (dated || now > 120000) flush();
  nextAt = now + (state.present && !state.full ? kWriteMs : kRetryMs);
}

const State& check() {
  if (mount()) {
    state.bytes = sizeOf(kLog) + sizeOf(kOld);
    state.found = sizeOf(kFound) + sizeOf(kFoundOld);
    DWORD left = 0;
    FATFS* fs = nullptr;
    state.freeMb = f_getfree(on("").s, &left, &fs) == FR_OK ? uint32_t(uint64_t(left) * fs->csize / 2048) : 0;
    unmount();
    nextAt = millis();  // a card that was just put in gets what is waiting
  } else state.bytes = state.freeMb = state.found = 0;
  return state;
}

static bool ofFound = false;
bool open(uint32_t& bytes, bool found) {
  if (!mount()) return false;
  ofFound = found;
  bytes = found ? sizeOf(kFound) + sizeOf(kFoundOld) : sizeOf(kLog) + sizeOf(kOld);
  part = 0;
  if (!bytes) unmount();
  return bytes > 0;
}

int read(uint8_t* buf, int cap) {
  while (part < 2 || in) {
    if (!in) {
      const char* name = part++ ? (ofFound ? kFound : kLog) : ofFound ? kFoundOld : kOld;
      in = fat::file();
      if (in && f_open(in.get(), on(name).s, FA_READ) != FR_OK) in.reset();
      continue;
    }
    UINT n = 0;
    if (f_read(in.get(), buf, UINT(cap), &n) == FR_OK && n) return int(n);
    f_close(in.get());
    in.reset();
  }
  return 0;
}

void close() {
  if (in) { f_close(in.get()); in.reset(); }
  unmount();
}

const char* takeIn(int number, uint32_t at, uint32_t total) {
  if (!mount()) return "I can't read a memory card right now.";
  const char* wrong = packin::start(char('0' + drive), number, at, total, mc::cast::kArt);
  if (wrong) unmount();
  return wrong;
}
const char* tookIn(bool& done) { const char* wrong = packin::finish(done); unmount(); return wrong; }
void stopTaking() { packin::stop(); unmount(); }

bool diary(const char* line, uint32_t len) {
  if (!mount()) return false;
  bool ok = appendTo(kDiary, kDiaryOld, kMaxBytes, mc::kDiaryHead) && put(line, len);
  if (out) ok = shut() && ok;
  measure();
  unmount();
  return ok;
}
bool eraseDiary() {
  if (!mount()) return false;
  unlink(kDiary);
  unlink(kDiaryOld);
  const bool ok = !there(kDiary) && !there(kDiaryOld);
  unmount();
  return ok;
}

bool erase() {
  if (!mount()) return false;
  unlink(kOld);
  unlink(kLog);
  unlink(kFound);
  unlink(kFoundOld);
  bool ok = !there(kLog) && !there(kOld) && !there(kFound) && !there(kFoundOld);
  unmount();
  state.bytes = state.found = 0;
  if (ok) { state.low = state.full = noRoom = false; nextAt = millis() + 3000; }
  return ok;
}

}  // namespace card
