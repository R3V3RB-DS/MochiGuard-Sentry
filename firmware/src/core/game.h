// The mini game: things pop up in nine boxes. Catch the threats, leave the friends alone. The names teach the difference.
#pragma once
#include <stdint.h>

namespace mc {

// What the pictures stand for. The screen turns these into icons.
enum class Thing : uint8_t { Wifi, Tag, Camera, Card, Phone, Chip, Message, Download, Key };
struct GameItem { const char* name; Thing thing; bool threat; };

class Game {
 public:
  static constexpr int kBoxes = 9, kShields = 3, kColoured = 8;
  static constexpr uint32_t kLengthMs = 60000;
  enum class Hit : uint8_t { None, Caught, Friend };

  void start(uint32_t now, uint32_t seed);
  void stop() { on_ = false; }
  bool running() const { return on_; }     // also while it is held
  void hold(uint32_t now) { if (!held_) { held_ = true; heldAt_ = now; } }  // an alert came up
  void resume(uint32_t now);               // carries on where it was, with a moment to get ready
  bool held() const { return held_; }
  void tick(uint32_t now);
  Hit tap(int box, uint32_t now);
  bool over() const { return !on_; }

  const GameItem* at(int box) const { return box >= 0 && box < kBoxes && what_[box] >= 0 ? &item(what_[box]) : nullptr; }
  int id(int box) const { return what_[box]; }
  int score() const { return score_; }
  int shields() const { return shields_; }
  int streak() const { return streak_; }
  int percentLeft(uint32_t now) const;
  bool coloured() const { return score_ < kColoured; }  // the first ones have different colours, later only the name tells
  const GameItem* missed() const { return lost_ >= 0 ? &item(lost_) : nullptr; }  // the last mistake, to learn from
  static const GameItem& item(int i);
  static int items();
  static int prize(int score) { return score < 3 ? 0 : score < 10 ? 1 : score < 20 ? 2 : score < 30 ? 3 : score < 40 ? 4 : 5; }
 private:
  uint32_t random() { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return seed_; }
  void lose(int what) { lost_ = int8_t(what); streak_ = 0; if (--shields_ <= 0) on_ = false; }
  int8_t what_[kBoxes] = {-1, -1, -1, -1, -1, -1, -1, -1, -1};
  uint32_t until_[kBoxes] = {0};
  uint32_t seed_ = 1, startAt_ = 0, nextAt_ = 0, heldAt_ = 0;
  int score_ = 0, shields_ = 0, streak_ = 0;
  int8_t lost_ = -1;
  bool on_ = false, held_ = false;
};

}  // namespace mc
