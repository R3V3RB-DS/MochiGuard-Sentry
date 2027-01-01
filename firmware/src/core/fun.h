// The rules of the small games, and which place suits the season. No drawing here.
#pragma once
#include "animal.h"
#include <cstdint>

namespace mc {

// Rock, paper, scissors for sentries: a Wall stops a Bug, a Bug spoils a Trick, a Trick gets past a Wall.
enum class Move : uint8_t { Wall, Bug, Trick, None };
int against(Move mine, Move other);  // 1 won, 0 the same, -1 lost

class Duel {
 public:
  static constexpr int kHearts = 3;
  void start(uint32_t seed) { r_ = seed | 1; mine_ = other_ = kHearts; next(); }
  // What the other one seems to be up to. Right two times out of three, so watching it pays.
  Move hint() const { return hint_; }
  Move plan() const { return plan_; }
  int play(Move m);  // plays a round against its plan
  int mine() const { return mine_; }
  int other() const { return other_; }
  bool over() const { return !mine_ || !other_; }

 private:
  uint32_t roll() { r_ ^= r_ << 13; r_ ^= r_ >> 17; r_ ^= r_ << 5; return r_; }
  void next();
  uint32_t r_ = 1;
  Move plan_ = Move::Wall, hint_ = Move::Wall;
  int mine_ = kHearts, other_ = kHearts;
};

// Copy the cat: a row of moves that gets one longer every time.
class CopyCat {
 public:
  static constexpr int kMoves = 4, kMost = 40;
  void start(uint32_t seed) { r_ = seed | 1; length_ = 0; more(); }
  void more() { if (length_ < kMost) length_++; at_ = 0; }
  int length() const { return length_; }
  int move(int i) const;
  // 0: wrong, 1: right so far, 2: the whole row was right
  int press(int m) { if (m != move(at_)) return 0; return ++at_ == length_ ? 2 : 1; }
  int done() const { return at_; }

 private:
  uint32_t r_ = 1;
  int length_ = 0, at_ = 0;
};

// One attack often sets off several alerts. The cat fights each kind of attacker once, and again only when it has been quiet for half
// an hour. Two different ones shortly after each other are one fight as well.
class Fights {
 public:
  bool begin(int foe, uint32_t now);
 private:
  static constexpr int kFoes = 16;
  uint32_t at_[kFoes] = {0}, any_ = 0;
};

// A theme for the time of year and the hour. month 1 to 12 or 0 when unknown, hour 0 to 23 or -1.
int seasonTheme(int month, int day, int hour);
bool darkHour(int hour);  // when the pictures are a little darker

// What a cat of this stage can wear, and what suits it in this place when it may pick for itself.
bool isCollar(int fit);                       // dogs have those as well, numbered from cast::kCollarAt on. For all ages
bool fitsStage(int fit, int stage);
int fitForStage(int fit, int stage, int theme);  // fit 255: it picks

}  // namespace mc
