#include "library.h"

#include <Arduino.h>

#include "card.h"
#include "core/gadget.h"
#include "core/words.h"

namespace library {

using namespace mc;
static constexpr uint32_t kHz = 8000000;
static uint32_t lookedAt = 0;

Use::Use() : mine_(!card::awake() && card::hold(kHz)) {}
Use::~Use() { if (mine_) card::release(); }

static struct Reader : Pack::Source {
  card::File file;
  bool read(uint32_t sector, void* to, int count) override { Use u; return card::awake() && file.read(sector, to, count); }
} reader;

void find() {
  lookedAt = millis() | 1;
  words::close();
  Use u;
  if (!card::awake() || card::find(card::kWords, reader.file) != card::Found::Yes) return;
  const bool ok = words::open(reader, reader.file.sectors);
  Serial.printf("[card] words.pak: %s\n", ok ? "in use" : "can't be used");
}
void again() { if (!words::open() && (!lookedAt || millis() - lookedAt > 60000)) find(); }

void tick(uint32_t now) {
  static uint32_t next = 0;
  if (int32_t(now - next) < 0) return;
  const uint16_t id = makerWanted();
  next = now + (id == kNoMaker || !words::open() ? 1000 : card::awake() ? 200 : 3000);  // waking the card takes longer
  if (id == kNoMaker || !words::open()) return;
  char name[21];
  words::get(words::Group::Maker, id, name, sizeof(name));
  if (words::open()) makerFound(id, name);
}

}  // namespace library
