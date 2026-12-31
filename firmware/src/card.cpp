#include "core/name.h"
#include "card.h"

#include <Arduino.h>
#include <SPI.h>
#ifdef SENTRY_EMULATOR
#include <esp_flash.h>
#endif
#include <diskio.h>
#include <esp_vfs_fat.h>
#include <fcntl.h>
#include <ff.h>
#include <sd_diskio.h>
#include <sys/stat.h>
#include <unistd.h>

#include <memory>
#include <new>

#include "app.h"
#include "bootguard.h"
#include "core/clock.h"

namespace card {

static constexpr int kCs = 5, kClk = 18, kMiso = 19, kMosi = 23;
static constexpr const char* kLog = "/sd/" PRODUCT_FILE "-log.csv";
static constexpr const char* kOld = "/sd/" PRODUCT_FILE "-log-old.csv";
static constexpr uint32_t kMaxBytes = 1000000;  // about 10,000 events, then the older file is replaced
static constexpr uint32_t kWriteMs = 60000, kRetryMs = 600000;  // looking for a missing card stalls the sentry a little
static constexpr uint32_t kRoom = 14000;        // the file system needs about 10 KB for a moment

static SPIClass spi(VSPI);
static State state = {false, false, false, 0, 0};
static uint8_t drive = 0xFF;                    // set while the card is powered up and answering
static bool mounted = false, held = false;
static uint32_t speed = 8000000, nextAt = 8000;
static int reading = -1, part = 0;
uint32_t bytesRead = 0, microsRead = 0;

static void drop() {
  if (drive != 0xFF) { sdcard_unmount(drive); sdcard_uninit(drive); spi.end(); }
  drive = 0xFF;
  mounted = false;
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
  if (mounted) return true;
  bool ok = wake() && heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) > kRoom;
  if (ok) mounted = sdcard_mount(drive, "/sd", 1, false);  // false: never format someone's card
  if (ok && !mounted) drop();
  if (ok || drive == 0xFF) state.present = mounted;
  return mounted;
}
static void unmount() {  // the card itself stays awake while it is held
  if (mounted) {
    char d[3] = {char('0' + drive), ':', 0};
    f_mount(nullptr, d, 0);
    esp_vfs_fat_unregister_path("/sd");
    mounted = false;
  }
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
  std::unique_ptr<FIL> f(new (std::nothrow) FIL);
  char name[24];
  snprintf(name, sizeof(name), number ? "%c:/sentry%d.pak" : "%c:/sentry.pak", '0' + drive, number + 1);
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

static uint32_t sizeOf(const char* path) { struct stat s; return stat(path, &s) ? 0 : uint32_t(s.st_size); }
static bool there(const char* path) { struct stat s; return !stat(path, &s); }

void begin(bool fitted) { state.possible = fitted; }

void flush() {
  if (!app.journal.pending() || !mount()) return;
  if (sizeOf(kLog) > kMaxBytes) { unlink(kOld); rename(kLog, kOld); }
  bool fresh = !there(kLog), ok = false;
  int f = ::open(kLog, O_WRONLY | O_CREAT | O_APPEND, 0666);
  if (f >= 0) {
    ok = !fresh || ::write(f, mc::kCsvHead, strlen(mc::kCsvHead)) > 0;
    char line[160];
    for (int i = app.journal.size() - 1; i >= 0 && ok; i--) {  // oldest first
      if (!app.journal.pending(i)) continue;
      size_t len = mc::csvLine(app.journal.at(i), app.settings.v4.tzMinutes, line, sizeof(line));
      ok = ::write(f, line, len) == int(len);
    }
    ok = !::close(f) && ok;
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
    uint64_t total = 0, left = 0;
    esp_vfs_fat_info("/sd", &total, &left);
    state.freeMb = uint32_t(left >> 20);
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
  while (part < 2 || reading >= 0) {
    if (reading < 0) { reading = ::open(part++ ? kLog : kOld, O_RDONLY); continue; }
    int n = int(::read(reading, buf, size_t(cap)));
    if (n > 0) return n;
    ::close(reading);
    reading = -1;
  }
  return 0;
}

void close() {
  if (reading >= 0) { ::close(reading); reading = -1; }
  unmount();
}

bool erase() {
  if (!mount()) return false;
  unlink(kOld);
  unlink(kLog);
  bool ok = !there(kLog) && !there(kOld);
  unmount();
  state.bytes = 0;
  return ok;
}

}  // namespace card
