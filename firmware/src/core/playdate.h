// Cats that play together. Every Sentry keeps saying who it is and what it is doing, 27 bytes at a time, and listens to the others.
// Nobody connects to anybody, so there is nothing to break into and nothing that can lag: whoever misses a message hears the next one.
// Only a number, a look, a name from the built-in list and button numbers are sent, never words of anyone's own.
// Two are together once both said yes. Up to four can be, and a new one needs a yes from everybody.
#pragma once
#include "animal.h"
#include <cstddef>
#include <cstdint>

namespace mc {

enum class Date : uint8_t { None, Battle, BugHunt, Race, Hide, No = 15 };

struct Buddy {                     // another Sentry
  uint16_t id = 0;                 // 0: an empty place
  uint8_t name = 0, coat = 0, fit = 1, stage = 0;
  uint8_t kind = 0;                // what animal, see kCat. The look is a number in the lists of that animal
  bool open = false, full = false;
  int8_t rssi = 0;
  uint32_t heard = 0;
  uint16_t with[3] = {0}, want = 0, target = 0, seed = 0;
  uint32_t code = 0;               // for the list of friends. Only told to those it is together with, and not during a game
  uint8_t mood = 0, moods = 0;     // the last message, and how many it sent
  Date game = Date::None;
  uint8_t state = 0, number = 0, a = 0, b = 0;
  bool knows(uint16_t i) const { return i && (with[0] == i || with[1] == i || with[2] == i); }
};

class PlayDate {
 public:
  static constexpr uint8_t kCat = 0, kDog = 1, kMine = CAT_DOG(kCat, kDog);           // 2 bits. Build 27 leaves them at 0 and doesn't look
  static constexpr uint8_t kNameless = 255;              // the name of one whose den is closed
  static constexpr int kBytes = 27, kBuddies = 8, kFriends = 3, kRounds = 5;
  static constexpr uint8_t kHidden = 1, kShown = 2;      // a move that was picked, and one that everybody may see
  enum class Ask : uint8_t { None, Play, Join, Swap, Game };  // what the person is asked. Play: shall we. Join: it wants to join
  enum class State : uint8_t { None, Agreed, On, Over };

  void setMe(uint16_t id, uint8_t name, uint8_t coat, uint8_t fit, uint8_t stage, uint8_t kind = kCat) { me_.kind = kind; me_.id = id ? id : 1; me_.name = name; me_.coat = coat; me_.fit = fit; me_.stage = stage; }
  void setCode(uint32_t c) { me_.code = c; }
  void open(uint32_t now);         // at the den, ready to play
  void close();                    // leaves everybody
  bool isOpen() const { return me_.open; }

  bool hear(const uint8_t* p, size_t len, int8_t rssi, uint32_t now);
  void say(uint8_t out[kBytes]) const;
  void tick(uint32_t now, uint32_t random);

  Ask ask(uint16_t& who) const { who = asking_; return ask_; }
  void answer(bool yes, uint32_t now);
  void wantSwap(uint16_t who) { me_.want = who; }        // that den is full, may I have a turn?

  int friends() const { int n = 0; for (int i = 0; i < kFriends; i++) n += together(me_.with[i]) != nullptr; return n; }
  const Buddy* mate(int i) const { return i >= 0 && i < kFriends ? together(me_.with[i]) : nullptr; }
  const Buddy* buddy(int i) const { return b_[i].id ? &b_[i] : nullptr; }
  const Buddy* find(uint16_t id) const;
  const Buddy& me() const { return me_; }
  bool waiting() const;                                  // I said yes, and wait for the other
  void mood(uint8_t m) { me_.mood = m; me_.moods++; }

  // Games. target: what to race for, or 0.
  void propose(Date g, uint32_t now, uint32_t random, uint16_t target = 0);
  Date game() const { return me_.game; }
  State state() const { return State(me_.state); }
  uint32_t seed() const { return me_.seed * 2654435761u | 1; }
  uint32_t since(uint32_t now) const { return now - at_; }  // since the state changed
  uint16_t target() const { return me_.target; }
  void stopGame();
  int players() const;
  bool plays(const Buddy& b) const { return b.number == me_.number && b.game == me_.game && b.state; }
  uint16_t winner() const { return winner_; }            // when it is over. 0: nobody

  void move(int m);                                      // battle: 0 to 2
  int round() const { return round_; }
  bool moved() const { return (me_.a >> 2 & 3) != 0; }
  bool showing() const { return showing_; }              // everybody's moves are known, for a moment
  int moveOf(const Buddy& b) const { return plays(b) && int(b.a >> 4) == round_ && (b.a >> 2 & 3) == kShown ? b.a & 3 : -1; }
  int score() const { return me_.b; }

  void finished(int score) { if (me_.game == Date::BugHunt && state() == State::On) { me_.b = uint8_t(score > 255 ? 255 : score); me_.a = 1; } }
  void reached(uint32_t now);                            // race and hide and seek: I found it
  bool hider() const { return me_.game == Date::Hide && me_.target == me_.id; }
  static constexpr uint32_t kHideMs = 45000, kSeekMs = 240000, kRaceMs = 300000, kTossMs = 5000;

 private:
  const Buddy* together(uint16_t id) const { const Buddy* b = me_.knows(id) ? find(id) : nullptr; return b && b->knows(me_.id) ? b : nullptr; }
  bool add(uint16_t id);
  void drop(uint16_t id);
  void set(State s, uint32_t now) { me_.state = uint8_t(s); at_ = now; }
  void over(uint16_t winner, uint32_t now) { winner_ = winner; set(State::Over, now); }
  void playOn(uint32_t now);
  bool refused(uint16_t id, uint32_t now) const;
  Buddy me_, b_[kBuddies];
  struct { uint16_t id = 0; uint32_t until = 0; } no_[4];
  uint32_t joinedAt_[kFriends] = {0}, openAt_ = 0, at_ = 0, shownAt_ = 0;
  bool met_[kFriends] = {false};
  Ask ask_ = Ask::None;
  uint16_t asking_ = 0, winner_ = 0, lastHider_ = 0;
  uint8_t turnedDown_ = 0;
  int round_ = 0;
  bool showing_ = false;
};

}  // namespace mc
