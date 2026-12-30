// The heroes who keep watch: their growth, skills, evolutions and moods. A hero grows on distinct finds, on answering
// questions in the field guide and on hours spent on guard, and never decides anything about alerts.
#pragma once
#include <algorithm>

#include "alerts.h"
#include "guide.h"

namespace mc {

enum class Find : uint8_t { Network, Tracker, Camera, Flipper, Skimmer, Tool, Attack, Count };

// Three starters, and Eclipse, whom they become together once all three are fully grown.
// The blue knight's name. Change it here and everything follows.
static constexpr char kKnightName[] = "Taro";
enum class Hero : uint8_t { None, Knight, Mochi, Boba, Eclipse, Count };
// What a hero can be good at. Everyone detects and alerts in full from the start: skill only adds tools and points.
enum class Skill : uint8_t { Wifi, Bluetooth, Tracking, Count };
// The super form a hero picks at stage 5.
enum class Power : uint8_t { None, Solar, Storm, Nova, Count };
// What growing unlocks. Alerts, detection, fox hunts, lists, the log and the field guide are never locked.
enum class Extra : uint8_t { Radar, Tools, Icing, Power, Count };
// Something waiting for the person to decide.
enum class Choice : uint8_t { None, Starter, Power, Join, Fuse };

enum class Mood : uint8_t { Calm, Happy, Wary, Sleepy, Bored };

class Team {
 public:
  static constexpr int kStages = 7, kStarters = 3, kSkillTop = 5;
  static constexpr uint32_t kRefillMs = 7200000, kPatrolMs = 3600000;
  // Something was found. id tells one device from another. Only the first meeting counts, and only a few
  // of each kind per day, so devices that keep changing address cannot be farmed. True if it was new.
  bool find(Find what, uint32_t id, uint32_t now);
  void tick(uint32_t now);
  // What made the hero grow, such as "Grew by finding 8 networks". Attacks are never the reason.
  const char* why() const { return why_; }
  bool grew() { bool g = grew_; grew_ = false; return g; }  // reached a new stage, said once

  Hero hero() const { return Hero(t_.hero); }
  static const char* heroName(Hero h);
  static const char* skillName(Skill s);
  static Skill bestAt(Hero h);
  // Starters join one at a time: the first is picked, and each one who reaches kJoinAt points makes room for another.
  static constexpr uint32_t kJoinAt = 50;
  bool joined(Hero h) const { return h > Hero::None && h < Hero::Count && (t_.joined >> unsigned(h) & 1); }
  bool roomToJoin() const;
  bool heroesLeft() const { return !joined(Hero::Knight) || !joined(Hero::Mochi) || !joined(Hero::Boba); }
  // Puts a hero on guard, joining the team first if there is room. Everyone keeps their own points. all: a grown-up opened everything.
  bool pick(Hero h, bool all = false);
  bool readyToFuse() const { return !joined(Hero::Eclipse) && fullyGrown() == kStarters; }
  int fullyGrown() const;
  bool fuse();

  int stage() const { return stageOf(hero()); }
  int stageOf(Hero h) const;
  uint32_t points() const { return pointsOf(hero()); }
  uint32_t pointsOf(Hero h) const { return h == hero() ? s_.points : h < Hero::Count ? t_.points[int(h)] : 0; }
  uint32_t nextAt() const;     // points for the next stage or level, 0 at the top
  int progress() const { return progressOf(hero()); }
  int progressOf(Hero h) const;  // percent of the way there
  void stageName(char* out, size_t cap) const { nameOf(hero(), out, cap); }
  void nameOf(Hero h, char* out, size_t cap) const;
  int level() const { return hero() == Hero::Eclipse ? 1 + int(s_.points / kEclipseStep) : 0; }

  // 1 to 5. A starter is ahead in one skill, and they all end up equal.
  int skillOf(Hero h, Skill s) const;
  int skill(Skill s) const { return skillOf(hero(), s); }
  // Each skill opens a tool at 3. Once anyone in the team has it, it stays.
  bool tool(Skill s) const;
  static const char* toolName(Skill s);

  static const char* powerName(Power p);
  Power power() const { return powerOf(hero()); }
  Power powerOf(Hero h) const { return h == hero() ? Power(s_.power) : h < Hero::Count ? Power(t_.power[int(h)]) : Power::None; }
  bool choose(Power p);  // false when the hero is not old enough yet
  Choice choice() const;

  bool unlocked(Extra e) const { return oldest() >= unlockStage(e); }
  static int unlockStage(Extra e);
  static const char* extraName(Extra e);
  uint32_t pointsFor(Extra e) const;  // still to go for the hero on guard, 0 when unlocked

  // Badges are for finding, learning and playing, never for attacks. They are worked out from what is saved anyway.
  struct Badge { const char* name; const char* how; int have, need; bool done() const { return have >= need; } };
  static constexpr int kBadges = 12;
  Badge badge(int i, int bestScore) const;
  int badges(int bestScore) const { int n = 0; for (int i = 0; i < kBadges; i++) n += badge(i, bestScore).done(); return n; }

  // The field guide. Meeting something new and answering its question each count once per hero, and practising an old
  // question earns a little. Attacks earn nothing by themselves, only for learning about them.
  bool meet(Topic t);
  bool met(Topic t) const { return t < Topic::Count && (g_.met >> unsigned(t) & 1); }
  int learn(Topic t);  // the question was answered correctly. Returns the points earned
  bool learned(Topic t) const { return t < Topic::Count && (knows() >> unsigned(t) & 1); }  // by the hero on guard
  int learnedCount() const;
  // Points from the mini game and from spending time together. There is a small budget that fills up again slowly, also
  // across restarts, so playing helps but finding and learning stay the way to grow. Returns the points earned.
  int play(int points, bool game);
  static constexpr int kPlayMost = 15;
  // What the hero says when tapped, given a treat, or high fived.
  enum class Touch : uint8_t { Tap, Treat, HighFive };
  const char* answer(Touch what, uint32_t turn, bool sleepy) const;
  static Skill skillFor(Topic t);
  static Skill skillFor(Find f);
  static constexpr int kLearnPoints = 5, kMeetPoints = 3, kPractisePoints = 2;
  static constexpr uint32_t kEclipseStep = 200;
  int found(Find what) const { return s_.found[int(what)]; }
  Mood mood(AlertCenter::Level level, bool quiet, uint32_t now) const;
  // Something to say. turn picks between the lines for this mood.
  const char* remark(Mood m, uint32_t turn, uint32_t now) const;

  // What is saved, in three parts. The first two are as versions 6 and 7 wrote them.
  const void* blob() const { return &s_; }
  size_t blobSize() const { return sizeof(s_); }
  void load(const void* data, size_t len);
  const void* guideBlob() const { return &g_; }
  size_t guideSize() const { return sizeof(g_); }
  void loadGuide(const void* data, size_t len) { if (len == sizeof(g_)) memcpy(static_cast<void*>(&g_), data, len); }
  const void* teamBlob() { stow(); return &t_; }
  size_t teamSize() const { return sizeof(t_); }
  void loadTeam(const void* data, size_t len);  // after load()
  const void* netsBlob() const { return &n_; }
  size_t netsSize() const { return sizeof(n_); }
  void loadNets(const void* data, size_t len) { if (len == sizeof(n_)) { memcpy(static_cast<void*>(&n_), data, len); if (n_.count > kNets) n_.count = kNets; } }
  bool changed() { bool c = changed_; changed_ = false; return c; }
 private:
  static constexpr int kKinds = 8;  // the last one counts practice questions
  struct Saved {
    uint32_t points = 0;           // of the hero on guard
    uint32_t seen[32] = {0};       // remembers who was met, 1024 bits
    uint16_t bits = 0;
    uint16_t found[kKinds] = {0};
    uint8_t left[kKinds] = {8, 4, 4, 4, 4, 4, 3, 5};
    uint8_t path = 0, power = 0;   // path was the evolution before version 10. Now the hero on guard
  } s_;
  struct Guide { uint32_t met = 0, learned = 0; } g_;
  struct Together {
    uint8_t version = 1, hero = 0, joined = 0, played = 0;  // played: how much of the play budget is used
    uint32_t points[8] = {0};
    uint32_t learned[4] = {0};
    uint8_t power[8] = {0};
  } t_;
  // Different networks met, for the badge. Points for them are limited, so found() stays behind in a busy place.
  static constexpr int kNets = 50;
  struct Nets { uint16_t count = 0, id[kNets] = {0}; } n_;
  int networks() const { return std::max(int(n_.count), found(Find::Network)); }
  void noteNetwork(uint32_t id);
  void stow() { t_.points[t_.hero] = s_.points; t_.power[t_.hero] = s_.power; }
  void swapIn(Hero h);
  uint32_t knows() const { return hero() == Hero::None || hero() == Hero::Eclipse ? g_.learned : t_.learned[t_.hero]; }
  int oldest() const;
  int gain(int points, Skill s);
  Find last_ = Find::Count;
  uint32_t lastAt_ = 0, refillAt_ = 0, patrolAt_ = 0;
  bool grew_ = false, changed_ = false;
  int gotNetworks_ = 0, gotFinds_ = 0, gotLessons_ = 0, gotHours_ = 0, gotGames_ = 0;  // since the last growth
  char why_[80] = {0};
};

}  // namespace mc
