// The cat as a pet: what it needs, how it feels, how it grows and what it has learned. It never decides anything about alerts,
// except for one thing the person asked for: a cat that has been left alone for well over a week stops guarding until it has been
// looked after, unless a grown-up has switched on "Always guard".
#pragma once
#include <cstddef>
#include <cstdint>

namespace mc {

enum class Need : uint8_t { Food, Clean, Happy, Energy, Count };
enum class Feeling : uint8_t { Fine, Glad, Hungry, Dirty, Lonely, Tired, Asleep, Ill, Cross, Upset };  // Cross: not guarding. Upset: something broke, it still guards
enum class Mission : uint8_t { Feed, Wash, Play, TrainWifi, TrainBluetooth, Hunt, Learn, WinGame, Sweep, Dress, Pet, Dance, Count };
enum class Care : uint8_t { Done, Enough, Ill, Asleep, Cross };  // Enough: it does not need that now

class Pet {
 public:
  static constexpr int kStages = 4, kTop = 10000, kLevels = 10, kMissions = 3;
  static constexpr uint8_t kAuto = 255;            // the theme follows the season and the hour, the outfit follows the theme

  // now: milliseconds since the start. clock: seconds since 1970, or 0 while nobody has told the time.
  void tick(uint32_t now, uint32_t clock, bool night);

  int need(Need n) const { return s_.need[int(n)] / 1000; }   // 0 to 10
  int percent(Need n) const { return s_.need[int(n)] / 100; }
  Feeling feeling() const;
  bool ill() const { return s_.ill; }
  bool asleep() const { return s_.asleep; }
  bool guarding() const { return !s_.cross || s_.always; }
  bool warned() const { return !s_.cross && average() < 2600; }  // it will soon stop guarding

  Care feed(int food);
  Care wash();
  Care play(int toy);
  Care medicine();
  // Something it was playing with broke. It sulks until someone plays with it, or two hours have passed. It guards all the same.
  void broke(int what);
  bool upset() const { return s_.upset; }
  int broken() const { return s_.broken; }
  void sleep(bool on);                              // wakes up by itself when rested
  void stroke();                                    // a tap on the cat
  bool canTrain() const { return !s_.ill && !s_.asleep && !s_.cross && s_.need[int(Need::Energy)] >= 1200; }
  // Training: a scan that gets quicker with every level. Returns true when it reached a new level.
  uint32_t scanMs(bool bluetooth) const;
  bool train(bool bluetooth);
  int level(bool bluetooth) const { return s_.level[bluetooth]; }
  int levelPercent(bool bluetooth) const;

  int stage() const { return stageAt(s_.xp); }      // 0 kitten, 1 young cat, 2 grown cat, 3 legendary
  static int stageAt(uint32_t xp);
  static const char* stageName(int stage);
  uint32_t xp() const { return s_.xp; }
  uint32_t nextAt() const;                          // 0 at the top
  int growth() const;                               // percent of the way to the next stage
  bool gain(int xp);                                // true when it reached a new stage
  bool grew() { bool g = grew_; grew_ = false; return g; }

  // A fight costs energy but never stops it guarding, and only the first of a day teaches it something.
  void fought(uint32_t clock);

  // Three small jobs a day.
  Mission mission(int i) const { return Mission(s_.mission[i]); }
  int done(int i) const { return s_.count[i]; }
  int wanted(int i) const;
  bool finished(int i) const { return done(i) >= wanted(i); }
  static const char* missionText(Mission m);
  void did(Mission m);
  int justFinished() { int m = fresh_; fresh_ = -1; return m; }  // which one, or -1
  int streak() const { return s_.streak; }

  void result(bool won) { s_.played++; if (won) { s_.won++; gain(3); did(Mission::WinGame); } else gain(1); touch(); }
  // The Hackerdex: which attackers it has met. True the first time.
  bool spot(int foe) { if (s_.foes >> foe & 1) return false; s_.foes = uint16_t(s_.foes | 1u << foe); touch(); gain(4); return true; }
  bool spotted(int foe) const { return s_.foes >> foe & 1; }
  int bestMs() const { return s_.bestMs; }          // the fastest pounce, 0 for none yet
  bool pounced(int ms) { if (s_.bestMs && ms >= s_.bestMs) return false; s_.bestMs = uint16_t(ms); touch(); return true; }
  int bestCopy() const { return s_.bestCopy; }
  bool copied(int n) { if (n <= s_.bestCopy) return false; s_.bestCopy = uint8_t(n > 255 ? 255 : n); touch(); return true; }
  int won() const { return s_.won; }
  int played() const { return s_.played; }
  int fights() const { return s_.fights; }
  bool meet(uint32_t id);                           // another Sentry. True the first time
  int friends() const { return s_.friends; }
  uint32_t daysTogether() const { return s_.minutes / 1440; }

  // Looks.
  int coat() const { return s_.coat; }
  int fit() const { return s_.fit; }
  int theme() const { return s_.theme; }
  void dress(int coat, int fit) { s_.coat = uint8_t(coat); s_.fit = uint8_t(fit); did(Mission::Dress); touch(); }
  void decorate(int theme) { s_.theme = uint8_t(theme); touch(); }
  const char* name() const;
  int nameIndex() const { return s_.name; }
  void rename(int i) { s_.name = uint8_t(i); s_.named = true; touch(); }
  bool named() const { return s_.named; }
  bool always() const { return s_.always; }
  void setAlways(bool on) { s_.always = on; touch(); }
  bool tasted(int food) const { return s_.foods >> food & 1; }
  // Its character comes from the number it was born with, so it never changes.
  enum Trait : uint8_t { Cheeky, Cuddly, Brave, Sleepy, Foodie, Curious, Traits };
  Trait trait() const { return Trait(s_.id / 2 % Traits); }
  static const char* traitName(Trait t);
  int cantStand() const { return (s_.favourite + 3 + s_.id / 64 % 5) % 10; }  // a food it pulls a face at
  int favouriteToy() const { return s_.id / 16 % 5; }
  bool triedToy(int t) const { return s_.toys >> t & 1; }

  // A present from the cat, once a day. How many days in a row, or 0 when there is none now.
  int gift();
  void treat() { add(Need::Happy, 300); gain(1); }   // someone answered when it asked for something

  // The quiz: which question comes next, and what an answer does. Questions that went wrong come back.
  int quizLevel() const { return s_.quiz; }          // 5 when all are done
  int quizRight(int level) const;
  int quizNext(uint32_t random, int before) const;
  bool quizAnswer(int question, bool right);         // true when that finished a level
  int favourite() const { return s_.favourite; }    // the food that makes it happiest

  uint16_t id() const { return s_.id; }             // how other Sentries know it again. Made up, and never 0 once it has hatched
  void hatch(uint32_t random);                      // a new cat
  bool fresh() const { return !s_.born; }

  const void* blob() const { return &s_; }
  size_t blobSize() const { return sizeof(s_); }
  bool load(const void* data, size_t len);
  bool changed() { bool c = changed_; changed_ = false; return c; }
  void pass(uint32_t minutes);                      // time goes by. Public for the tests

 private:
  static constexpr size_t kSavedSize = 128;
  struct Saved {
    uint8_t version = 1, coat = 0, fit = kAuto, theme = kAuto, name = 0, favourite = 0;
    bool born = false, named = false, ill = false, cross = false, asleep = false, always = false;
    int16_t need[4] = {7000, 9000, 8000, 10000};
    uint32_t xp = 0, clock = 0, minutes = 0, day = 0, fightDay = 0;
    uint8_t level[2] = {1, 1}, runs[2] = {0, 0};
    uint8_t mission[kMissions] = {0, 2, 3}, count[kMissions] = {0};
    uint8_t rewarded = 0, sickness = 0;
    uint16_t streak = 0, played = 0, won = 0, fights = 0, foods = 0, friends = 0;
    uint32_t met[8] = {0};
    uint16_t foes = 0, bestMs = 0;
    uint8_t bestCopy = 0, spare0 = 0;
    uint16_t id = 0;
    uint8_t upset = 0, broken = 0;                  // minutes left to sulk, and over what
    uint16_t giftDay = 0;                           // the last day it brought a present
    uint8_t gifts = 0, quiz = 0;                    // days in a row with one, and the levels of the quiz that are done
    uint16_t right[5] = {0};                        // questions answered, a bit each
    uint8_t toys = 0;                               // tried, a bit each
    uint8_t spare[7] = {0};
  } s_;
  static_assert(sizeof(Saved) == kSavedSize, "boards out there have saved cats of this size");
  int average() const { return (s_.need[0] + s_.need[1] + s_.need[2]) / 3; }
  void add(Need n, int much);
  void touch() { changed_ = true; }
  void newDay(uint32_t day);
  uint32_t minuteAt_ = 0, strokeAt_ = 0;
  uint16_t carry_ = 0, rest_[4] = {0};
  bool started_ = false, grew_ = false, changed_ = false;
  int fresh_ = -1;
};

}  // namespace mc
