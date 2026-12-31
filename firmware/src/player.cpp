#include "player.h"

#include <Arduino.h>

#include <memory>
#include <new>

#include "card.h"

namespace player {

using namespace mc;

static constexpr uint32_t kSliceMs = 12;   // longest time away from listening, give or take a row
static constexpr uint32_t kPictureMs = 66;

// One for each card file there is. They are found once, at the start, and on the heap because most cards have few.
struct Held { card::File file; Pack pack; };
static std::unique_ptr<Held> held[card::kFiles], guest;  // guest: the other animal's play date pictures
static int files = 0;
static State now_ = State::NoCard;
static Stats st = {};
static int px = 0, py = 0, cropFrom = 0, cropRows = 252;
static bool small = false;

struct Playing { std::unique_ptr<uint8_t[]> buffer; std::unique_ptr<Layer> layer; uint32_t nextAt = 0; };
static Playing slot[Slots];
static Part part[Slots];
static std::unique_ptr<Stage> stage;
static Hole holes[Stage::kHoles];
static Tint shade;
static bool drawing = false;
static uint32_t dueAt = 0, windowAt = 0, windowPics = 0, windowBytes = 0, allPics = 0, allMs = 0;

struct Out : Stage::Canvas {
  lgfx::LGFXBase* g = nullptr;
  void line(int x, int y, int n, const uint16_t* p) override {
    g->setAddrWindow(px + x, py + y - cropFrom, n, 1);
    g->writePixels(reinterpret_cast<const lgfx::rgb565_t*>(p), n);
  }
};

static uint32_t measure() {  // KB a second, 0 when anything came back wrong
  Pack& p = held[0]->pack;
  if (!p.open(held[0]->file) || !p.testLen) return 0;
  constexpr int kSectors = 4;
  std::unique_ptr<uint8_t[]> b(new (std::nothrow) uint8_t[kSectors * Pack::kSector]);
  if (!b) return 0;
  uint32_t crc = 0, t = 0;
  for (uint32_t s = 0; s < p.testLen / Pack::kSector; s += kSectors) {
    uint32_t a = micros();
    if (!held[0]->file.read(p.testAt + s, b.get(), kSectors)) return 0;
    t += micros() - a;
    crc = crc32(crc, b.get(), kSectors * Pack::kSector);
  }
  return crc == p.testCrc && t ? uint32_t(uint64_t(p.testLen) * 1000000 / 1024 / t) : 0;
}

State test() {
  release();
  memset(st.speed, 0, sizeof(st.speed));
  st.best = -1;
  st.files = files = 0;
  for (auto& h : held) h.reset();
  guest.reset();
  now_ = State::NoCard;
  if (!card::hold(uint32_t(kMHz[0]) * 1000000)) return now_;
  now_ = State::NoFile;
  bool scattered = false;
  for (int i = 0; i < card::kFiles; i++) {
    if (!held[files]) held[files].reset(new (std::nothrow) Held);
    if (!held[files]) break;
    card::Found f = card::find(i, held[files]->file);
    if (f == card::Found::Pieces) scattered = true;
    if (f == card::Found::Yes) files++; else if (!i) break;  // the first one holds everything but the outfits
  }
  if (!files && scattered) now_ = State::Pieces;
  if (files) {
    now_ = State::Damaged;
    for (int i = 0; i < 4; i++) {
      if (!card::hold(uint32_t(kMHz[i]) * 1000000)) { if (!i) break; continue; }
      st.speed[i] = measure();
      if (st.speed[i] && (st.best < 0 || st.speed[i] > st.speed[st.best])) st.best = i;
      Serial.printf("[card] %d MHz: %u KB a second\n", kMHz[i], unsigned(st.speed[i]));
    }
  }
  if (st.best >= 0 && card::hold(uint32_t(kMHz[st.best]) * 1000000)) {
    now_ = State::Ready;
    int good = 0;
    for (int i = 0; i < files; i++) {
      Held& h = *held[i];
      if (h.pack.open(h.file) && h.pack.art == cast::kArt && h.pack.sectors <= h.file.sectors) { if (good != i) held[good] = std::move(held[i]); good++; }
      else if (!i) { now_ = h.pack.art == cast::kArt || !h.pack.clips ? State::Damaged : State::Old; break; }
    }
#ifdef SENTRY_EMULATOR
    if (files) { good = 1; now_ = State::Ready; }
#endif
    st.files = files = good;
    if (now_ == State::Ready) {
      guest.reset(new (std::nothrow) Held);
      if (guest && !(card::find(card::kGuests, guest->file) == card::Found::Yes && guest->pack.open(guest->file) && guest->pack.art == cast::kGuests && guest->pack.sectors <= guest->file.sectors)) guest.reset();
    }
  }
  for (int i = files; i < card::kFiles; i++) held[i].reset();
  card::release();
  return now_;
}

State state() { return now_; }
bool ready() { return now_ == State::Ready; }
bool hasGuest(int kind) { return guest && guest->pack.find(cast::guest(kind, 1, 1, 1, cast::Act::Idle)); }
bool hasFit(int f) { for (int i = 0; i < files; i++) if (held[i]->pack.fit(f)) return true; return false; }
void place(int x, int y, int crop, int rows, bool s) { px = x; py = y; cropFrom = crop; cropRows = rows; small = s; }
const Stats& stats() { return st; }

static void fail() {
  Serial.println("[card] stopped answering");
  st.failures++;
  release();
  now_ = State::NoCard;
}

static void close(int i) {
  if (stage) { stage->layer[i] = nullptr; stage->all(); }
  drawing = false;
  slot[i].layer.reset();
  slot[i].buffer.reset();
}

static void load(int i) {
  close(i);
  const Part& p = part[i];
  if (!stage || !p.id) return;
  int from = 0;
  uint32_t at = 0;
  const bool cat = p.id >> 24 == 1;
  for (; from < files && !at; from++) if (cat ? held[from]->pack.fit(int(p.id >> 16 & 255)) : !from) at = held[from]->pack.find(p.id);
  if (!at && cat && files) { from = 1; at = held[0]->pack.find((p.id & 0xFF00FFFF) | 0x10000); }  // rather no clothes than no cat
  Held* in = from ? held[from - 1].get() : nullptr;
  if (!at && p.id >> 24 > 4 && guest) {  // rather its bandana, another move or another breed than nobody
    in = guest.get();
    at = in->pack.find(p.id);
    if (!at) at = in->pack.find((p.id & 0xFFFF01FF) | 0x200);
    if (!at) at = in->pack.find((p.id & 0xFFFF0100) | 0x200);
    if (!at) at = in->pack.find((p.id & 0xFF000100) | 0x200);
  }
  if (!at || !in) return;
  int sectors = i == Place ? 3 : 2;
  slot[i].buffer.reset(new (std::nothrow) uint8_t[size_t(sectors) * Pack::kSector]);
  if (slot[i].buffer) slot[i].layer.reset(new (std::nothrow) Layer(slot[i].buffer.get(), sectors));
  if (!slot[i].layer) { slot[i].buffer.reset(); Serial.println("[player] no memory for a layer"); return; }
  if (!slot[i].layer->open(in->file, at, p.coat, shade)) { fail(); return; }
  slot[i].layer->put(p.dx, p.dy, p.flip);
  slot[i].nextAt = millis() + 1000u / uint32_t(slot[i].layer->rate());
  stage->layer[i] = slot[i].layer.get();
}

void set(int i, const Part& p) {
  if (i < 0 || i >= Slots || p == part[i]) return;
  part[i] = p;
  if (stage) load(i);
}
bool bounds(int i, int& x, int& y, int& w, int& h) {
  const Layer* l = slot[i].layer.get();
  if (!l) return false;
  x = l->left(); y = l->top(); w = l->width(); h = l->height();
  return true;
}
int rounds(int i) { return slot[i].layer ? slot[i].layer->rounds() : 1; }

void tint(const Tint& t) {
  if (t.r == shade.r && t.g == shade.g && t.b == shade.b && t.to == shade.to && t.much == shade.much) return;
  shade = t;
  if (stage) for (int i = 0; i < Slots && stage; i++) load(i);
}

void hole(int i, int x, int y, int w, int h, int r) {
  Hole& o = holes[i];
  if (o.x == x && o.y == y && o.w == w && o.h == h) return;
  o.x = int16_t(x); o.y = int16_t(y); o.w = int16_t(w); o.h = int16_t(h); o.r = int16_t(r);
  if (stage) { stage->hole[i] = o; stage->all(); drawing = false; }
}

void start() {
  if (now_ != State::Ready) return;
  if (!stage) {
    if (!card::hold(uint32_t(kMHz[st.best]) * 1000000)) { fail(); return; }
    stage.reset(new (std::nothrow) Stage);
    if (!stage) return;
    for (int i = 0; i < Stage::kHoles; i++) stage->hole[i] = holes[i];
    for (int i = 0; i < Slots && stage; i++) load(i);
    if (!stage) return;
    windowAt = millis(); windowPics = 0; windowBytes = card::bytesRead;
  }
  stage->from = cropFrom; stage->to = cropFrom + cropRows;
  stage->small = small;
  stage->all();
  drawing = false;
  dueAt = millis();
}

void stop() {
  for (int i = 0; i < Slots; i++) close(i);
  stage.reset();
  drawing = false;
}
void release() { stop(); card::release(); }

bool tick(lgfx::LGFXBase& g, uint32_t now) {
  if (!stage) return now_ == State::Ready;
  if (now - windowAt >= 5000) {
    float per = float(windowPics) * 1000 / float(now - windowAt);
    st.now = per;
    if (!allMs || per < st.slowest) st.slowest = per;
    allPics += windowPics; allMs += now - windowAt;
    st.average = float(allPics) * 1000 / float(allMs);
    st.used = (card::bytesRead - windowBytes) / 1024 * 1000 / (now - windowAt);
    windowAt = now; windowPics = 0; windowBytes = card::bytesRead;
  }
  if (!drawing) {
    if (int32_t(now - dueAt) < 0) return true;
    for (int i = 0; i < Slots; i++) {
      Layer* l = slot[i].layer.get();
      if (!l) continue;
      int32_t late = int32_t(now - slot[i].nextAt);
      if (late < 0) continue;
      uint32_t each = 1000u / uint32_t(l->rate());
      int steps = 1 + late / int32_t(each);
      if (steps > 3) { steps = 1; slot[i].nextAt = now + each; } else slot[i].nextAt += uint32_t(steps) * each;
      if (part[i].once && l->picture() + steps >= l->pictures()) steps = l->pictures() - 1 - l->picture();
      if (steps > 0 && !l->next(steps)) { fail(); return false; }
    }
    stage->begin();
    dueAt = now + kPictureMs;
    drawing = true;
  }
  static Out out;
  out.g = &g;
  g.startWrite();
  Stage::Step s;
  do s = stage->step(out); while (s == Stage::Step::More && millis() - now < kSliceMs);
  g.endWrite();
  if (s == Stage::Step::Failed) { fail(); return false; }
  if (s == Stage::Step::Done) { drawing = false; windowPics++; }
  return true;
}

}  // namespace player
