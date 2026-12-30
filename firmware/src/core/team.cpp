#include "name.h"
#include "team.h"

#include <algorithm>
#include <initializer_list>

namespace mc {

static const uint32_t kFrom[Team::kStages] = {0, 12, 35, 80, 130, 200, 300};
static const uint8_t kWorth[] = {1, 3, 3, 2, 5, 5, 0};
static const uint8_t kMost[] = {8, 4, 4, 4, 4, 4, 3, 5};
static constexpr int kPractice = 7;
static_assert(sizeof(kWorth) == size_t(Find::Count), "points for every kind");
static const Hero kStarter[] = {Hero::Knight, Hero::Mochi, Hero::Boba};

const char* Team::heroName(Hero h) {
  static const char* const n[] = {PRODUCT_NAME, kKnightName, "Mochi", "Boba", "Eclipse"};
  return n[h < Hero::Count ? int(h) : 0];
}
const char* Team::skillName(Skill s) {
  static const char* const n[] = {"WiFi", "Bluetooth", "Tracking"};
  return n[s < Skill::Count ? int(s) : 0];
}
const char* Team::toolName(Skill s) {
  static const char* const n[] = {"Channel map", "Bluetooth mix", "Hunt trail"};
  return n[s < Skill::Count ? int(s) : 0];
}
const char* Team::powerName(Power p) {
  static const char* const n[] = {"Super", "Solar", "Storm", "Nova"};
  return n[p < Power::Count ? int(p) : 0];
}
Skill Team::bestAt(Hero h) { return h == Hero::Mochi ? Skill::Tracking : h == Hero::Boba ? Skill::Bluetooth : Skill::Wifi; }

int Team::stageOf(Hero h) const {
  if (h == Hero::Eclipse) return kStages - 1;
  uint32_t p = pointsOf(h);
  int i = kStages - 1;
  while (i && p < kFrom[i]) i--;
  return i;
}
int Team::oldest() const { int top = stage(); for (Hero h : kStarter) if (joined(h)) top = std::max(top, stageOf(h)); return joined(Hero::Eclipse) ? kStages - 1 : top; }
int Team::fullyGrown() const { int n = 0; for (Hero h : kStarter) n += joined(h) && stageOf(h) == kStages - 1; return n; }

void Team::nameOf(Hero h, char* out, size_t cap) const {
  static const char* const names[][5] = {
    {"Baby hero", "Toddler hero", "Young hero", "Pick your hero", "Pick your hero"},
    {"Baby %s", "Toddler %s", "Spark Kid", "Sky Squire", "Moon Knight"},
    {"Baby %s", "Toddler %s", "Fox Scout", "Shadow Scout", "Moon Ninja"},
    {"Baby %s", "Toddler %s", "Bubble Kid", "Star Apprentice", "Moon Mage"}};
  static const char* const top[] = {"Hero", "Knight", "Ninja", "Mage"};
  int s = stageOf(h), k = h < Hero::Eclipse ? int(h) : 0;
  if (h == Hero::Eclipse) snprintf(out, cap, "Eclipse, level %d", 1 + int(pointsOf(h) / kEclipseStep));
  else if (h == Hero::None && s >= 3) snprintf(out, cap, "%s", names[0][3]);
  else if (s < 5) snprintf(out, cap, names[k][s], heroName(h));
  else snprintf(out, cap, "%s%s %s", s == 6 ? "Eternal " : "", powerName(powerOf(h)), top[k]);
}

bool Team::roomToJoin() const {
  int in = 0, ready = 0;
  for (Hero h : kStarter) if (joined(h)) { in++; ready += pointsOf(h) >= kJoinAt; }
  return in < kStarters && in <= ready;
}
void Team::swapIn(Hero h) {
  s_.points = t_.points[int(h)]; s_.power = t_.power[int(h)];
  t_.hero = uint8_t(h);
  s_.path = h == Hero::Eclipse ? 1 : uint8_t(h);  // versions 7 to 9 know only three
  gotNetworks_ = gotFinds_ = gotLessons_ = gotHours_ = gotGames_ = 0;
  changed_ = true;
}
bool Team::pick(Hero h, bool all) {
  if (h == Hero::None || h >= Hero::Count) return false;
  if (hero() == Hero::None) {  // the first one takes over everything earned so far
    if (h == Hero::Eclipse) return false;
    t_.points[int(h)] = s_.points; t_.power[int(h)] = s_.power; t_.learned[int(h)] = g_.learned;
  } else {
    if (!joined(h) && (h == Hero::Eclipse || !(all || roomToJoin()))) return false;
    if (h == hero()) return true;
    stow();
  }
  t_.joined |= uint8_t(1u << unsigned(h));
  swapIn(h);
  return true;
}
bool Team::fuse() {
  if (!readyToFuse()) return false;
  stow();
  t_.joined |= uint8_t(1u << unsigned(Hero::Eclipse));
  swapIn(Hero::Eclipse);
  return true;
}

int Team::skillOf(Hero h, Skill s) const {
  static const uint8_t best[kStages] = {3, 3, 4, 4, 5, 5, 5}, rest[kStages] = {1, 1, 2, 3, 3, 4, 5};
  if (h == Hero::None) return 1;
  int st = stageOf(h);
  return s == bestAt(h) ? best[st] : rest[st];
}
bool Team::tool(Skill s) const {
  for (Hero h : kStarter) if (joined(h) && skillOf(h, s) >= 3) return true;
  return oldest() >= 3;
}

bool Team::choose(Power p) {
  if (p == Power::None || p >= Power::Count || stage() < 5) return false;
  s_.power = uint8_t(p);
  return changed_ = true;
}
Choice Team::choice() const {
  if (hero() == Hero::None) return Choice::Starter;
  if (readyToFuse()) return Choice::Fuse;
  if (stage() >= 5 && !s_.power) return Choice::Power;
  return roomToJoin() ? Choice::Join : Choice::None;
}
int Team::unlockStage(Extra e) {
  static const uint8_t at[] = {1, 3, 4, 5};
  static_assert(sizeof(at) == size_t(Extra::Count), "a stage for every extra");
  return at[e < Extra::Count ? int(e) : 0];
}
const char* Team::extraName(Extra e) {
  static const char* const n[] = {"Radar", "Every hero tool", "Hair colours", "Super evolution"};
  return n[e < Extra::Count ? int(e) : 0];
}
uint32_t Team::pointsFor(Extra e) const { uint32_t at = kFrom[unlockStage(e)]; return unlocked(e) || s_.points >= at ? 0 : at - s_.points; }

Skill Team::skillFor(Find f) {
  switch (f) {
    case Find::Tracker: case Find::Camera: return Skill::Tracking;
    case Find::Flipper: case Find::Skimmer: return Skill::Bluetooth;
    default: return Skill::Wifi;
  }
}
Skill Team::skillFor(Topic t) {
  switch (t) {
    case Topic::Trackers: case Topic::Cameras: case Topic::Glasses: case Topic::PlateCameras: return Skill::Tracking;
    case Topic::Gadgets: case Topic::Flipper: case Topic::Skimmer: case Topic::BleSpam: return Skill::Bluetooth;
    default: return Skill::Wifi;
  }
}

// Double points for what the hero is best at.
int Team::gain(int points, Skill s) {
  if (points && hero() != Hero::None && hero() != Hero::Eclipse && s == bestAt(hero())) points *= 2;
  int before = stage();
  s_.points += uint32_t(points);
  if (stage() > before) {
    grew_ = true;
    char part[5][20] = {{0}};
    int n = 0;
    auto add = [&](int count, const char* what) { if (count) snprintf(part[n++], sizeof(part[0]), "%d %s%s", std::min(count, 9999), what, count == 1 ? "" : "s"); };
    add(gotNetworks_, "network"); add(gotFinds_, "gadget"); add(gotLessons_, "lesson"); add(gotHours_, "guard hour"); add(gotGames_, "game");
    if (!n) snprintf(why_, sizeof(why_), "Grew by meeting new things");
    else snprintf(why_, sizeof(why_), "Grew from %s%s%s%s%s", part[0], n > 1 ? ", " : "", part[1], n > 2 ? ", " : "", part[2]);
    gotNetworks_ = gotFinds_ = gotLessons_ = gotHours_ = gotGames_ = 0;
  }
  changed_ = true;
  return points;
}
bool Team::meet(Topic t) {
  if (t >= Topic::Count || met(t)) return false;
  g_.met |= 1u << unsigned(t);
  gain(lesson(t).attack ? 0 : kMeetPoints, skillFor(t));
  return true;
}
int Team::learn(Topic t) {
  if (t >= Topic::Count) return 0;
  bool first = !learned(t);
  if (!first) { if (!s_.left[kPractice]) return 0; s_.left[kPractice]--; }
  g_.learned |= 1u << unsigned(t);
  if (hero() != Hero::None && hero() != Hero::Eclipse) t_.learned[t_.hero] |= 1u << unsigned(t);
  gotLessons_++;
  return gain(first ? kLearnPoints : kPractisePoints, skillFor(t));
}
int Team::learnedCount() const { int n = 0; for (int i = 0; i < int(Topic::Count); i++) n += learned(Topic(i)); return n; }

Team::Badge Team::badge(int i, int best) const {
  auto bits = [](uint32_t v) { int n = 0; for (; v; v &= v - 1) n++; return n; };
  uint32_t known = g_.learned;
  for (uint32_t l : t_.learned) known |= l;
  int team = 0;
  for (Hero h : kStarter) team += joined(h);
  switch (i) {
    case 0: return {"First steps", "Meet 5 kinds of things", bits(g_.met), 5};
    case 1: return {"Explorer", "Find 50 networks", networks(), kNets};
    case 2: return {"Tag spotter", "Find a tracker", found(Find::Tracker), 1};
    case 3: return {"Tag expert", "Find 10 trackers", found(Find::Tracker), 10};
    case 4: return {"Camera shy", "Find 5 cameras", found(Find::Camera), 5};
    case 5: return {"Dolphin friend", "Find a Flipper Zero", found(Find::Flipper), 1};
    case 6: return {"Bookworm", "Pass 5 different quizzes", bits(known), 5};
    case 7: return {"Professor", "Pass every quiz", bits(known), int(Topic::Count)};
    case 8: return {"Sharp eyes", "Score 20 in the game", best, 20};
    case 9: return {"Untouchable", "Score 45 in the game", best, 45};
    case 10: return {"Full team", "Have all three heroes", team, 3};
    default: return {"Moonrise", "Fuse them into Eclipse", joined(Hero::Eclipse), 1};
  }
}
int Team::play(int points, bool game) {
  int n = std::max(0, std::min(points, kPlayMost - int(t_.played)));
  if (!n) return 0;
  t_.played = uint8_t(t_.played + n);
  if (game) gotGames_++;
  return gain(n, Skill::Count);
}
const char* Team::answer(Touch what, uint32_t turn, bool sleepy) const {
  static const char* const kTap[][5] = {
    {"Hello there!", "Pick a hero first!", "Hee hee!", "Who will it be?", "Hi!"},
    {"Hey! That tickles!", "Knights don't giggle. Hee!", "Ready when you are, partner.", "Careful, I'm charged up!", "Want to see my sword?"},
    {"Not the ears! Hee hee!", "I heard you coming.", "Sniff sniff. It's you!", "Mind the tail!", "Race you to the router!"},
    {"Ooh, you popped a bubble!", "Magic is just science, shh.", "Pick a star, any star.", "My hat is ticklish!", "I knew you'd do that."},
    {"Three giggles at once!", "Even the moon smiles.", "You raised us well.", "We feel your kindness.", "Hello, old friend."}};
  static const char* const kTreat[][3] = {
    {"Yum!", "For me?", "Thank you!"},
    {"A taro bun! My favourite!", "Mmm! Shield at full power!", "Purple food is best food."},
    {"Mochi for Mochi? Funny!", "Crunch crunch. More?", "I'll bury half for later."},
    {"Bubble tea! Extra pearls!", "Slurp! Magic refilled.", "So sweet. Like you!"},
    {"A whole moon cake? For us?", "Three bites, one each.", "Sweeter than starlight."}};
  static const char* const kFive[][3] = {
    {"High five!", "Up high!", "Boom!"},
    {"Boom! Lightning five!", "Best team ever!", "Up high! Shields up!"},
    {"Paw five!", "Too slow! Just kidding.", "Silent ninja five."},
    {"Sparkle five!", "Our magic is stronger now.", "Bubbles everywhere!"},
    {"A cosmic five!", "Three hands, one clap.", "The stars felt that."}};
  // Now and then a tip, because that is what they are here for.
  static const char* const kTips[] = {
    "Tip: update your router. It fixes holes.", "Tip: a long password beats a clever one.", "Tip: turn Bluetooth off when you don't need it.",
    "Tip: never share a code someone asks for.", "Tip: wiggle the card slot at a cash machine.", "Tip: free WiFi can be a trap."};
  static const char* const kSleep[] = {"Zzz... five more minutes.", "Shh. One eye is open.", "Mmh? Is it morning?"};
  if (sleepy) return kSleep[turn % 3];
  int h = int(hero());
  if (what == Touch::Treat) return kTreat[h][turn % 3];
  if (what == Touch::HighFive) return kFive[h][turn % 3];
  return turn % 3 == 2 ? kTips[turn / 3 % 6] : kTap[h][(turn - turn / 3) % 5];
}

uint32_t Team::nextAt() const {
  if (hero() == Hero::Eclipse) return (s_.points / kEclipseStep + 1) * kEclipseStep;
  int i = stage();
  return i + 1 < kStages ? kFrom[i + 1] : 0;
}
int Team::progressOf(Hero h) const {
  uint32_t p = pointsOf(h);
  if (h == Hero::Eclipse) return int(p % kEclipseStep * 100 / kEclipseStep);
  int i = stageOf(h);
  if (i + 1 >= kStages) return 100;
  return int((p - kFrom[i]) * 100 / (kFrom[i + 1] - kFrom[i]));
}

void Team::noteNetwork(uint32_t id) {
  uint16_t h = uint16_t(id ^ id >> 16);
  for (int i = 0; i < n_.count; i++) if (n_.id[i] == h) return;
  if (n_.count < kNets) { n_.id[n_.count++] = h; changed_ = true; }
}
bool Team::find(Find what, uint32_t id, uint32_t now) {
  int k = int(what);
  if (what == Find::Network) noteNetwork(id);
  if (k >= int(Find::Count) || !s_.left[k]) return false;
  uint32_t mix[2] = {id, uint32_t(k)};
  uint32_t h = fnv1a(mix, sizeof(mix));
  uint32_t a = h & 1023, b = h >> 10 & 1023, c = h >> 20 & 1023;
  auto has = [&](uint32_t bit) { return s_.seen[bit / 32] >> (bit & 31) & 1; };
  if (has(a) && has(b) && has(c)) return false;
  if (s_.bits > 512) { memset(s_.seen, 0, sizeof(s_.seen)); s_.bits = 0; }  // too full to tell devices apart
  for (uint32_t bit : {a, b, c}) if (!has(bit)) { s_.seen[bit / 32] |= 1u << (bit & 31); s_.bits++; }
  s_.left[k]--;
  if (what == Find::Network) gotNetworks_++; else if (kWorth[k]) gotFinds_++;
  gain(kWorth[k], skillFor(what));
  if (s_.found[k] < 0xFFFF) s_.found[k]++;
  if (what != Find::Network) { last_ = what; lastAt_ = now; }
  return true;
}

void Team::tick(uint32_t now) {
  if (now - patrolAt_ >= kPatrolMs) { patrolAt_ = now; gotHours_++; gain(1, Skill::Count); }
  if (now - refillAt_ < kRefillMs) return;
  refillAt_ = now;
  if (t_.played) { t_.played = uint8_t(t_.played > 3 ? t_.played - 3 : 0); changed_ = true; }
  for (int k = 0; k < kKinds; k++) if (s_.left[k] < kMost[k]) { s_.left[k]++; changed_ = true; }
}

void Team::load(const void* data, size_t len) {
  if (len != sizeof(s_)) return;
  memcpy(static_cast<void*>(&s_), data, len);
  for (int k = 0; k < kKinds; k++) if (s_.left[k] > kMost[k]) s_.left[k] = kMost[k];
  if (s_.power >= uint8_t(Power::Count)) s_.power = 0;
}
void Team::loadTeam(const void* data, size_t len) {
  if (len != sizeof(t_)) return;
  Together t;
  memcpy(static_cast<void*>(&t), data, len);
  if (t.version != 1 || t.hero >= uint8_t(Hero::Count) || (t.hero && !(t.joined >> t.hero & 1))) return;
  for (auto& p : t.power) if (p >= uint8_t(Power::Count)) p = 0;
  t_ = t;
  // Unplugged half way through a change of hero: the two parts disagree, and this one knows everybody's points.
  if (t_.hero && s_.path != (hero() == Hero::Eclipse ? 1 : t_.hero)) swapIn(hero());
}

Mood Team::mood(AlertCenter::Level level, bool quiet, uint32_t now) const {
  if (level >= AlertCenter::Level::High) return Mood::Wary;
  if (quiet) return Mood::Sleepy;
  if (last_ != Find::Count && now - lastAt_ < 600000) return Mood::Happy;
  if (level == AlertCenter::Level::Raised) return Mood::Wary;
  if (now - lastAt_ > 10800000) return Mood::Bored;
  return Mood::Calm;
}

const char* Team::remark(Mood m, uint32_t turn, uint32_t now) const {
  static const char* const kCalm[][4] = {
    {"Who will stand guard?", "Pick a hero in the menu.", "All quiet so far.", "Three heroes are waiting."},
    {"Sword charged. Shield up.", "I hear every channel.", "Nobody clones my router.", "You rest. I'll guard."},
    {"Ears up. Tail ready.", "I smell signals.", "Nothing can hide from me.", "Quiet paws, sharp eyes."},
    {"I can feel every beacon.", "Pearls of wisdom: patch it.", "Bluetooth is my magic.", "The stars look calm."},
    {"Three hearts, one shield.", "I see every signal.", "The moon is watching.", "All is safe under me."}};
  static const char* const kWary[][3] = {
    {"Something feels wrong.", "Stay close to me.", "I don't like that one."},
    {"Get behind my shield!", "I sense a bad signal.", "I don't like that one."},
    {"My fur is standing up.", "Stay low. Stay close.", "I've got its scent."},
    {"Bad magic nearby.", "Stay inside my circle.", "I don't like that one."},
    {"Darkness? I eat it.", "Stand behind me.", "I don't like that one."}};
  static const char* const kSleepy[] = {"Shh. Still watching.", "One eye open, always.", "Night shift suits me."};
  static const char* const kBored[][3] = {
    {"Hello? Anyone there?", "Take me somewhere new?", "So quiet. Yawn."},
    {"My sword is dusty.", "Take me somewhere new?", "Quiz me? Try Learn."},
    {"Let's hunt something!", "Take me somewhere new?", "Quiz me? Try Learn."},
    {"My tea is getting cold.", "Take me somewhere new?", "Quiz me? Try Learn."},
    {"Even gods get bored.", "Take me somewhere new?", "Quiz me? Try Learn."}};
  static const char* const kSaw[] = {"", "A tracker! Got you.", "A camera! Say cheese!", "A dolphin gadget! Hello.",
                                     "Skimmer? Not on my watch.", "Hacker tool. Gotcha.", "An attack! I saw that."};
  static const char* const kHappy[] = {"I'm getting stronger!", "Good hunting today.", "Did you see that? I did!"};
  int h = int(hero());
  switch (m) {
    case Mood::Happy:
      if (turn % 2 == 0 && last_ != Find::Count && now - lastAt_ < 600000) return kSaw[int(last_)];
      return kHappy[turn % 3];
    case Mood::Wary: return kWary[h][turn % 3];
    case Mood::Sleepy: return kSleepy[turn % 3];
    case Mood::Bored: return kBored[h][turn % 3];
    default: return kCalm[h][turn % 4];
  }
}

}  // namespace mc
