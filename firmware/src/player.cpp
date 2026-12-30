#include "player.h"

#include <Arduino.h>
#include <fcntl.h>
#include <unistd.h>
#ifdef SENTRY_EMULATOR
#include <esp_flash.h>
#endif

#include <memory>
#include <new>

#include "card.h"
#include "core/pak.h"

namespace player {

using mc::Pak;

static constexpr const char* kFile = "/sd/sentry.pak";
static constexpr uint32_t kSliceMs = 12;      // longest time away from listening, give or take one box
static constexpr uint32_t kClipMs = 20000;    // then another clip, when nobody taps

struct File : Pak::Source {
  int fd = -1;
  uint32_t at = 0, bytes = 0, micro = 0;
#ifdef SENTRY_EMULATOR  // no memory card there, so the file sits in the second program slot
  bool open() { fd = 1; return true; }
  void close() { fd = -1; }
  bool read(uint32_t from, void* to, uint32_t len) override { bytes += len; return fd > 0 && esp_flash_read(nullptr, to, 0x1F0000 + from, len) == ESP_OK; }
#else
  bool open() { close(); fd = ::open(kFile, O_RDONLY); at = 0; return fd >= 0; }
  void close() { if (fd >= 0) ::close(fd); fd = -1; }
  bool read(uint32_t from, void* to, uint32_t len) override {
    if (fd < 0) return false;
    uint32_t t = micros();
    if (from != at && lseek(fd, off_t(from), SEEK_SET) < 0) return false;
    bool ok = ::read(fd, to, len) == int(len);
    at = ok ? from + len : 0xFFFFFFFFu;
    micro += micros() - t;
    bytes += len;
    return ok;
  }
#endif
};
#ifdef SENTRY_EMULATOR
static bool hold(uint32_t) { return true; }
#else
static bool hold(uint32_t hz) { return card::hold(hz); }
#endif
static File file;
static std::unique_ptr<Pak> pak;
static State now_ = State::NoCard;
static Stats st = {};
static int clip = 0, px = 0, py = 0, cropFrom = 0, cropRows = 252;
static bool drawing = false, renamed = true;
static uint32_t dueAt = 0, clipAt = 0;
static uint32_t windowAt = 0, windowPics = 0, windowBytes = 0, allPics = 0, allMs = 0;
static char title[28] = "";

struct Out : Pak::Canvas {
  lgfx::LGFXBase* g = nullptr;
  void box(int x, int y, int w, int h) override { g->setAddrWindow(px + x, py + y, w, h); }
  void pixels(const uint16_t* p, int n) override { g->writePixels(reinterpret_cast<const lgfx::swap565_t*>(p), n); }
};

static uint32_t measure() {  // KB a second, 0 when anything came back wrong
  if (!file.open() || !pak->open(file)) return 0;
  uint32_t from = pak->testAt(), len = pak->testLen(), want = pak->testCrc(), crc = 0, t = 0;
  if (from % Pak::kSector || len % Pak::kBuffer || !len || len > 1000000) return 0;
  for (uint32_t i = 0; i < len; i += Pak::kBuffer) {
    uint32_t a = micros();
    if (!file.read(from + i, pak->buffer(), Pak::kBuffer)) return 0;
    t += micros() - a;
    crc = mc::crc32(crc, pak->buffer(), Pak::kBuffer);
  }
  return crc == want && t ? uint32_t(uint64_t(len) * 1000000 / 1024 / t) : 0;
}

State test() {
  release();
  memset(st.speed, 0, sizeof(st.speed));
  st.best = -1;
  now_ = State::NoCard;
  pak.reset(new (std::nothrow) Pak);
  if (!pak) return now_;
  for (int i = 0; i < 4; i++) {
    card::release();
    if (!hold(uint32_t(kMHz[i]) * 1000000)) { if (!i) break; continue; }
    if (!i) {
      now_ = State::NoFile;
      if (!file.open()) break;
      now_ = State::Damaged;
    }
    st.speed[i] = measure();
    file.close();
    if (st.speed[i] && (st.best < 0 || st.speed[i] > st.speed[st.best])) st.best = i;
    Serial.printf("[card] %d MHz: %u KB a second\n", kMHz[i], unsigned(st.speed[i]));
  }
  card::release();
  if (st.best >= 0) now_ = State::Ready;
  pak.reset();
  return now_;
}

State state() { return now_; }
void place(int x, int y, int crop, int rows) { px = x; py = y; cropFrom = crop; cropRows = rows; }

static void fail() {
  Serial.println("[card] stopped answering");
  st.failures++;
  release();
  now_ = State::NoCard;
}

static bool pick() {
  clip %= pak->clips();
  if (!pak->select(clip)) return false;
  pak->crop(cropFrom, cropRows);
  snprintf(title, sizeof(title), "%s", pak->name());
  renamed = true;
  drawing = false;
  clipAt = dueAt = millis();
  return true;
}

void start() {
  stop();
  if (now_ != State::Ready) return;
  pak.reset(new (std::nothrow) Pak);
  if (!pak || !hold(uint32_t(kMHz[st.best]) * 1000000) || !file.open() || !pak->open(file) || !pick()) { fail(); return; }
  windowAt = millis(); windowPics = 0; windowBytes = file.bytes;
}

void stop() { file.close(); pak.reset(); drawing = false; }
void release() { stop(); card::release(); }
void next() { clip++; if (pak && !pick()) fail(); }
const char* name() { return title; }
bool changed() { bool r = renamed; renamed = false; return r; }
const Stats& stats() { return st; }

bool tick(lgfx::LGFXBase& g, uint32_t now) {
  if (!pak) return now_ == State::Ready;
  if (now - windowAt >= 5000) {
    float per = float(windowPics) * 1000 / float(now - windowAt);
    st.now = per;
    if (!allMs || per < st.slowest) st.slowest = per;
    allPics += windowPics; allMs += now - windowAt;
    st.average = float(allPics) * 1000 / float(allMs);
    st.used = (file.bytes - windowBytes) / 1024 * 1000 / (now - windowAt);
    windowAt = now; windowPics = 0; windowBytes = file.bytes;
  }
  if (!drawing) {
    if (int32_t(now - dueAt) < 0) return true;
    if (now - clipAt > kClipMs) next();
    if (!pak) return false;
    if (!pak->next()) { fail(); return false; }
    // Never skip a picture, because each one builds on the last. After a pause it carries on from here.
    uint32_t each = 1000u / uint32_t(pak->rate());
    dueAt = now - dueAt > 2 * each ? now + each : dueAt + each;
    drawing = true;
  }
  static Out out;
  out.g = &g;
  g.startWrite();
  Pak::Step s;
  do s = pak->draw(out); while (s == Pak::Step::More && millis() - now < kSliceMs);
  g.endWrite();
  if (s == Pak::Step::Failed) { fail(); return false; }
  if (s == Pak::Step::Done) { drawing = false; windowPics++; }
  return true;
}

}  // namespace player
