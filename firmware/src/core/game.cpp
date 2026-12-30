#include "game.h"

namespace mc {

// Pairs that look alike on purpose.
static const GameItem kItems[] = {
  {"Fake WiFi", Thing::Wifi, true}, {"Home WiFi", Thing::Wifi, false},
  {"Stray tag", Thing::Tag, true}, {"My key tag", Thing::Tag, false},
  {"Spy cam", Thing::Camera, true}, {"Doorbell", Thing::Camera, false},
  {"Skimmer", Thing::Card, true}, {"Bank card", Thing::Card, false},
  {"Scam call", Thing::Phone, true}, {"Mum calls", Thing::Phone, false},
  {"Hack tool", Thing::Chip, true}, {"Smart plug", Thing::Chip, false},
  {"Scam text", Thing::Message, true}, {"Mum's text", Thing::Message, false},
  {"Virus file", Thing::Download, true}, {"Update", Thing::Download, false},
  {"Stolen key", Thing::Key, true}, {"Passcode", Thing::Key, false}};
static constexpr int kCount = int(sizeof(kItems) / sizeof(kItems[0]));
const GameItem& Game::item(int i) { return kItems[i >= 0 && i < kCount ? i : 0]; }
int Game::items() { return kCount; }

void Game::start(uint32_t now, uint32_t seed) {
  *this = Game();
  seed_ = seed ? seed : 1;
  shields_ = kShields;
  startAt_ = now;
  nextAt_ = now + 600;
  on_ = true;
}
void Game::resume(uint32_t now) {
  if (!held_) return;
  uint32_t away = now - heldAt_ + 800;
  held_ = false;
  startAt_ += away; nextAt_ += away;
  for (auto& u : until_) u += away;
}
int Game::percentLeft(uint32_t now) const {
  uint32_t t = held_ ? heldAt_ : now;
  if (int32_t(t - startAt_) < 0) return 100;
  return t - startAt_ >= kLengthMs ? 0 : int(100 - (t - startAt_) * 100 / kLengthMs);
}
void Game::tick(uint32_t now) {
  if (!on_ || held_) return;
  if (int32_t(now - startAt_) >= int32_t(kLengthMs)) { on_ = false; return; }
  int up = 0, empty = 0;
  for (int i = 0; i < kBoxes; i++) {
    if (what_[i] >= 0 && int32_t(now - until_[i]) >= 0) {
      int gone = what_[i];
      what_[i] = -1;
      if (kItems[gone].threat) { lose(gone); if (!on_) return; }  // a threat got past
    }
    if (what_[i] >= 0) up++; else empty++;
  }
  if (int32_t(now - nextAt_) < 0 || !empty || up >= 5) return;
  // Faster as it goes on.
  uint32_t gone = now - startAt_;
  nextAt_ = now + 1000 - gone * 500 / kLengthMs;
  int nth = int(random() % uint32_t(empty)), pick = int(random() % uint32_t(kCount));
  if (random() % 100 < 12) pick &= ~1;  // a few more threats than friends
  for (int i = 0; i < kBoxes; i++) {
    if (what_[i] == pick) return;  // one of each at a time
  }
  for (int i = 0; i < kBoxes; i++) {
    if (what_[i] >= 0 || nth--) continue;
    what_[i] = int8_t(pick);
    until_[i] = now + 2800 - gone * 1300 / kLengthMs;
    break;
  }
}
Game::Hit Game::tap(int box, uint32_t now) {
  if (!on_ || held_ || box < 0 || box >= kBoxes || what_[box] < 0) return Hit::None;
  int w = what_[box];
  what_[box] = -1;
  if (!kItems[w].threat) { lose(w); return Hit::Friend; }
  score_++;
  if (++streak_ % 5 == 0) score_++;
  if (int32_t(nextAt_ - now) > 350) nextAt_ = now + 350;
  return Hit::Caught;
}

}  // namespace mc
