#include "packin.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

#include "core/stage.h"
#include "fat.h"

namespace packin {

static constexpr UINT kBuf = 2048;     // with the portal open there is little memory to spare
static fat::File f;
static std::unique_ptr<uint8_t[]> buf;
static UINT held = 0;
static uint32_t got = 0, size = 0, piece = 0, crc = 0, art_ = 0;  // piece: bytes of this piece so far
static int number_ = 0;
static bool bad = false;
static char disk = '0';

static void path(char* out, size_t cap, int number, const char* end = "pak") {  // 0: the one that is on its way
  if (!number) snprintf(out, cap, "%c:/sentry-new.tmp", disk);
  else if (number == kWords) snprintf(out, cap, "%c:/words.%s", disk, end);
  else if (number == kGuests) snprintf(out, cap, "%c:/guests.%s", disk, end);
  else if (number == 1) snprintf(out, cap, "%c:/sentry.%s", disk, end);
  else snprintf(out, cap, "%c:/sentry%d.%s", disk, number, end);
}

static void drain() {
  UINT n = 0;
  if (held && !bad) { crc = mc::crc32(crc, buf.get(), held); bad = f_write(f.get(), buf.get(), held, &n) != FR_OK || n != held; }
  held = 0;
}

void stop() {
  if (f) f_close(f.get());
  f.reset(); buf.reset();
}
uint32_t have() { return got; }

const char* start(char drive, int number, uint32_t at, uint32_t total, uint32_t art) {
  stop();
  disk = drive;
  if (number < 1 || (number > kMost && number != kWords && number != kGuests) || total < 1024) return "That is not a card file. They are called words.pak, or sentry7.pak and so on.";
  if (at && (at != got || number != number_ || total != size)) return "Start again from the beginning.";
  fat::File file = fat::file();
  buf.reset(new (std::nothrow) uint8_t[kBuf]);
  if (!file || !buf) { buf.reset(); return "There is too little memory right now."; }
  char name[24];
  path(name, sizeof(name), 0);
  if (f_open(file.get(), name, BYTE(FA_READ | FA_WRITE | (at ? FA_OPEN_EXISTING : FA_CREATE_ALWAYS))) != FR_OK) { buf.reset(); return "The card can't be written to."; }
  f = std::move(file);
  if (!at) {
    got = 0; number_ = number; size = total; art_ = art;
    // All the room at once, in one stretch: a scattered file can't be played.
    if (f_expand(f.get(), total, 1) != FR_OK) { stop(); f_unlink(name); return "The card has no room for it."; }
  }
  held = 0; crc = piece = 0;
  bad = f_lseek(f.get(), at) != FR_OK;
  return nullptr;
}

void feed(const uint8_t* p, size_t n) {
  if (!f || bad) return;
  if (n > size - got - piece) { bad = true; return; }
  piece += uint32_t(n);
  while (n && !bad) {
    UINT c = kBuf - held < n ? kBuf - held : UINT(n);
    memcpy(buf.get() + held, p, c);
    held += c; p += c; n -= c;
    if (held == kBuf) drain();
  }
}

static const char* place() {  // everything is there: give it its name
  uint32_t h[8];
  UINT n = 0;
  bool ok = f_lseek(f.get(), 0) == FR_OK && f_read(f.get(), h, sizeof(h), &n) == FR_OK && n == sizeof(h) && (number_ == kWords ? !memcmp(h, "SNTRYWRD", 8) && uint64_t(h[3]) * 512 == size : !memcmp(h, "SNTRYPK2", 8) && uint64_t(h[6]) * 512 == size);
  stop();
  got = 0;
  char now[24], name[24], old[24];
  path(now, sizeof(now), 0); path(name, sizeof(name), number_); path(old, sizeof(old), number_, "old");
  FILINFO i;
  bool there = f_stat(name, &i) == FR_OK;
  if (!ok) { f_unlink(now); return "That is not a card file. Nothing was changed."; }
  if (there && number_ != kWords && number_ != kGuests && h[7] != art_) { f_unlink(now); return "That file belongs to another version, and one with its name is in use. Nothing was changed."; }
  f_unlink(old);
  if ((there && f_rename(name, old) != FR_OK) || f_rename(now, name) != FR_OK) { if (there) f_rename(old, name); f_unlink(now); return "The card can't be written to."; }
  if (there) f_unlink(old);
  return nullptr;
}

const char* finish(bool& done) {
  done = false;
  if (!f) return "No file arrived";
  drain();
  uint32_t left = piece, back = 0;
  bad = bad || !piece || f_sync(f.get()) != FR_OK || f_lseek(f.get(), got) != FR_OK;
  while (!bad && left) {
    UINT want = left < kBuf ? UINT(left) : kBuf, n = 0;
    bad = f_read(f.get(), buf.get(), want, &n) != FR_OK || n != want;
    back = mc::crc32(back, buf.get(), n);
    left -= want;
  }
  if (bad || back != crc) { stop(); return "A piece arrived damaged."; }
  got += piece;
  if (got < size) { stop(); return nullptr; }
  const char* wrong = place();
  done = !wrong;
  return wrong;
}
}  // namespace packin
