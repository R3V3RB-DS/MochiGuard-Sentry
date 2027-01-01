#include "pet.h"

#include <algorithm>
#include <cstring>

#include "names.h"
#include "quiz.h"

namespace mc {

// Points of ten thousand lost in an hour: quickly down to the line, where it asks for something, and slowly after that, so a few
// days away do no harm. A kitten is hungry again after some four hours, and every stage needs less than the one before.
struct Pace { int16_t line; int16_t fast[Pet::kStages], slow; };
static constexpr Pace kPace[] = {{3800, {1500, 1000, 600, 300}, 9}, {3800, {500, 350, 220, 120}, 9}, {3800, {1100, 750, 450, 220}, 9}, {3000, {400, 400, 400, 300}, 20}};
static constexpr int kBad = 3200;  // hungry or dirty enough to fall ill after a day of it
static constexpr uint32_t kGrowAt[Pet::kStages] = {0, 40, 180, 600};

void Pet::add(Need n, int much) {
  int16_t& v = s_.need[int(n)];
  v = int16_t(std::clamp(int(v) + much, 0, kTop));
  touch();
}

void Pet::hatch(uint32_t random) {
  bool always = s_.always;
  s_ = Saved();
  s_.born = true;
#ifdef SENTRY_DOG
  s_.coat = 4;  // a Shiba, until another breed is chosen
#endif
  s_.always = always;
  s_.favourite = uint8_t(random % 10);
  s_.id = uint16_t(random >> 12 | 1);
  touch();
}

const char* Pet::name() const { return petName(s_.name, CAT_DOG(false, true)); }

void Pet::pass(uint32_t minutes) {
  minutes = std::min<uint32_t>(minutes, 60 * 24 * 60);
  s_.minutes += minutes;
  const int age = stage();
  while (minutes) {
    uint32_t step = std::min<uint32_t>(minutes, 10);
    minutes -= step;
    bool hour = carry_ + step >= 60;
    carry_ = uint16_t((carry_ + step) % 60);
    for (int i = 0; i < 4; i++) {
      if (i == int(Need::Energy) && s_.asleep) continue;
      int perHour = s_.need[i] > kPace[i].line ? kPace[i].fast[age] : kPace[i].slow;
      if (s_.asleep) perHour /= 2;
      rest_[i] = uint16_t(rest_[i] + perHour * int(step));  // in sixtieths of a point
      s_.need[i] = int16_t(std::max(0, s_.need[i] - rest_[i] / 60));
      rest_[i] %= 60;
    }
    s_.upset = uint8_t(s_.upset > step ? s_.upset - step : 0);
    if (s_.asleep) {
      s_.need[3] = int16_t(std::min(int(kTop), s_.need[3] + int(step) * 110));  // an hour and a half from empty to full
      if (s_.need[3] >= kTop) s_.asleep = false;
    }
    // Hungry or dirty for days on end makes it poorly. Medicine and rest help, and it never gets worse than that.
    bool badly = s_.need[0] < kBad || s_.need[1] < kBad;
    if (!badly) s_.sickness = 0;
    else if (!s_.ill && hour && ++s_.sickness >= 24) { s_.ill = true; s_.sickness = 0; }
    if (average() < 1500 && !s_.cross) s_.cross = true;
  }
  touch();
}

void Pet::newDay(uint32_t day) {
  bool all = true;
  for (int i = 0; i < kMissions; i++) all = all && finished(i);
  s_.streak = uint16_t(all && day == s_.day + 1 ? s_.streak + 1 : 0);
  s_.day = day;
  s_.rewarded = 0;
  uint32_t r = day * 2654435761u;
  for (int i = 0; i < kMissions; i++) {
    s_.count[i] = 0;
    for (bool again = true; again;) {
      r = r * 1103515245u + 12345u;
      s_.mission[i] = uint8_t((r >> 16) % uint32_t(Mission::Count));
      again = false;
      for (int k = 0; k < i; k++) again = again || s_.mission[k] == s_.mission[i];
    }
  }
  touch();
}

void Pet::tick(uint32_t now, uint32_t clock, bool night) {
  if (!s_.born) return;
  if (!started_) { started_ = true; minuteAt_ = now; }
  if (clock && !s_.clock) s_.clock = clock;
  if (clock && clock > s_.clock + 300) {  // it was switched off, or the time was only just told. What passed counts
    pass((clock - s_.clock) / 60);
    s_.clock = clock;
    minuteAt_ = now;
  }
  while (now - minuteAt_ >= 60000 && now - minuteAt_ < 0x80000000u) {
    minuteAt_ += 60000;
    pass(1);
    if (clock) s_.clock = clock;
    // At night it goes to sleep by itself, unless someone was just playing with it.
    if (night && !s_.asleep && s_.need[3] < 9000 && int32_t(now - strokeAt_) > 600000) s_.asleep = true;
  }
  // Without a clock a day is 24 hours of running.
  uint32_t day = clock ? clock / 86400 : s_.minutes / 1440 + 1;
  if (day != s_.day) newDay(day);
}

Feeling Pet::feeling() const {
  if (s_.cross) return Feeling::Cross;
  if (s_.ill) return Feeling::Ill;
  if (s_.asleep) return Feeling::Asleep;
  if (s_.upset) return Feeling::Upset;
  int low = 4000;
  Feeling f = Feeling::Fine;
  static constexpr Feeling kOf[] = {Feeling::Hungry, Feeling::Dirty, Feeling::Lonely, Feeling::Tired};
  for (int i = 0; i < 4; i++) {
    int v = i == 3 ? s_.need[i] + 1800 : s_.need[i];
    if (v < low) { low = v; f = kOf[i]; }
  }
  if (f == Feeling::Fine && average() > 8000) return Feeling::Glad;
  return f;
}

// Being looked after makes it willing again once things are above half.
static bool content(const int16_t* n) { return (n[0] + n[1] + n[2]) / 3 > 5000; }

Care Pet::feed(int food) {
  if (s_.asleep) return Care::Asleep;
  if (s_.need[0] > 9400) return Care::Enough;
  if (s_.need[0] < 8000) gain(2);
  if (food >= 0 && food < 16) { if (!(s_.foods >> food & 1)) gain(1); s_.foods = uint16_t(s_.foods | 1u << food); }
  add(Need::Food, 2600);
  add(Need::Happy, food == s_.favourite ? 1200 : food == cantStand() ? -300 : 200);
  add(Need::Clean, -150);
  did(Mission::Feed);
  if (s_.cross && content(s_.need)) s_.cross = false;
  return Care::Done;
}
Care Pet::wash() {
  if (s_.asleep) return Care::Asleep;
  if (s_.need[1] > 9400) return Care::Enough;
  if (s_.need[1] < 8000) gain(3);
  add(Need::Clean, kTop);
  add(Need::Happy, 300);
  did(Mission::Wash);
  if (s_.cross && content(s_.need)) s_.cross = false;
  return Care::Done;
}
Care Pet::play(int toy) {
  if (s_.asleep) return Care::Asleep;
  if (s_.ill) return Care::Ill;
  if (s_.need[3] < 500) return Care::Enough;
  if (s_.need[2] < 9000) gain(2);
  add(Need::Happy, toy == favouriteToy() ? 3000 : 2200);
  if (toy >= 0 && toy < 5) s_.toys = uint8_t(s_.toys | 1u << toy);
  s_.upset = 0;
  add(Need::Energy, -350);
  add(Need::Food, -120);
  did(Mission::Play);
  if (s_.cross && content(s_.need)) s_.cross = false;
  return Care::Done;
}
Care Pet::medicine() {
  if (!s_.ill) return Care::Enough;
  s_.ill = false;
  s_.sickness = 0;
  gain(3);
  // Enough to get back on its feet, so it does not fall ill again before the next meal.
  s_.need[0] = std::max<int16_t>(s_.need[0], 3600);
  s_.need[1] = std::max<int16_t>(s_.need[1], 3600);
  s_.need[3] = std::min<int16_t>(s_.need[3], 4000);  // now it needs a rest
  touch();
  return Care::Done;
}
const char* Pet::traitName(Trait t) { static const char* const n[] = {"Cheeky", "Cuddly", "Brave", "Sleepy", "Foodie", "Curious"}; return n[t < Traits ? t : 0]; }

int Pet::gift() {
  const uint16_t day = uint16_t(s_.day);
  if (!s_.day || day == s_.giftDay || s_.asleep || s_.ill || s_.cross || s_.upset) return 0;
  s_.gifts = uint8_t(uint16_t(s_.giftDay + 1) == day ? std::min(250, s_.gifts + 1) : 1);
  s_.giftDay = day;
  gain(s_.gifts % 7 ? 3 : 10);
  touch();
  return s_.gifts;
}

int Pet::quizRight(int l) const { return l < 0 || l >= kQuizLevels ? 0 : __builtin_popcount(s_.right[l] & ((1u << kQuizEach) - 1)); }
int Pet::quizNext(uint32_t random, int before) const {
  const bool all = s_.quiz >= kQuizLevels;
  const int from = all ? 0 : s_.quiz * kQuizEach, n = all ? kQuizLevels * kQuizEach : kQuizEach;
  int at = int(random % uint32_t(n)), other = from + at;
  for (int k = 0; k < n; k++, at = (at + 1) % n) {
    const int q = from + at;
    if (q == before) continue;
    other = q;
    if (all || !(s_.right[q / kQuizEach] >> (q % kQuizEach) & 1)) return q;
  }
  return other;
}
bool Pet::quizAnswer(int q, bool right) {
  if (q < 0 || q >= kQuizLevels * kQuizEach || !right) return false;
  const int l = q / kQuizEach;
  const uint16_t bit = uint16_t(1u << (q % kQuizEach));
  did(Mission::Learn);
  if (s_.right[l] & bit) return false;
  s_.right[l] = uint16_t(s_.right[l] | bit);
  gain(1 + l);
  touch();
  if (l != s_.quiz || quizRight(l) < kQuizPass) return false;
  s_.quiz++;
  gain(5 * (l + 1));
  return true;
}

void Pet::broke(int what) { s_.upset = 120; s_.broken = uint8_t(what); add(Need::Happy, -1200); }
void Pet::sleep(bool on) { s_.asleep = on && !s_.cross; touch(); }
void Pet::stroke() {
  uint32_t t = minuteAt_ | 1;
  if (t != strokeAt_) { strokeAt_ = t; add(Need::Happy, 60); did(Mission::Pet); }
}

uint32_t Pet::scanMs(bool b) const { return 20000u - uint32_t(s_.level[b] - 1) * 2000u; }  // 20 seconds, down to 2
int Pet::levelPercent(bool b) const { return s_.level[b] >= kLevels ? 100 : s_.runs[b] * 100 / (1 + s_.level[b]); }
bool Pet::train(bool b) {
  add(Need::Energy, -700);
  add(Need::Food, -100);
  gain(2);
  did(b ? Mission::TrainBluetooth : Mission::TrainWifi);
  if (s_.level[b] >= kLevels) return false;
  if (++s_.runs[b] <= s_.level[b]) return false;
  s_.runs[b] = 0;
  s_.level[b]++;
  gain(3);
  return true;
}

int Pet::stageAt(uint32_t xp) { int s = 0; while (s + 1 < kStages && xp >= kGrowAt[s + 1]) s++; return s; }
const char* Pet::stageName(int s) { static const char* const n[] = {CAT_DOG("Kitten", "Puppy"), "Young " PET, "Grown " PET, "Legendary " PET}; return n[std::clamp(s, 0, 3)]; }
uint32_t Pet::nextAt() const { int s = stage(); return s + 1 < kStages ? kGrowAt[s + 1] : 0; }
int Pet::growth() const { int s = stage(); return s + 1 < kStages ? int((s_.xp - kGrowAt[s]) * 100 / (kGrowAt[s + 1] - kGrowAt[s])) : 100; }
bool Pet::gain(int xp) {
  if (!s_.born || xp <= 0) return false;
  int before = stage();
  s_.xp += uint32_t(xp);
  touch();
  if (stage() == before) return false;
  grew_ = true;
  return true;
}

void Pet::fought(uint32_t clock) {
  add(Need::Energy, -1500);
  s_.fights++;
  uint32_t day = clock ? clock / 86400 : s_.minutes / 1440 + 1;
  if (day != s_.fightDay) { s_.fightDay = day; gain(4); }
}

static constexpr uint8_t kWanted[] = {2, 1, 3, 2, 2, 1, 1, 1, 1, 1, 3, 1};
static constexpr const char* kMissionText[] = {"Give two meals", "Have a wash", "Play with toys 3 times", "Scan WiFi twice", "Scan Bluetooth twice", "Go on a hunt", "Answer a question",
                                               "Win a game", "Do a full sweep", "Try on an outfit", "Stroke your " PET, "Have a dance"};
static_assert(sizeof(kWanted) == size_t(Mission::Count) && sizeof(kMissionText) / sizeof(kMissionText[0]) == size_t(Mission::Count), "one for each");
int Pet::wanted(int i) const { return kWanted[s_.mission[i] % uint8_t(Mission::Count)]; }
const char* Pet::missionText(Mission m) { return m < Mission::Count ? kMissionText[int(m)] : ""; }
void Pet::did(Mission m) {
  for (int i = 0; i < kMissions; i++) {
    if (Mission(s_.mission[i]) != m || finished(i)) continue;
    s_.count[i]++;
    touch();
    if (finished(i) && !(s_.rewarded >> i & 1)) { s_.rewarded = uint8_t(s_.rewarded | 1 << i); fresh_ = i; gain(s_.rewarded == 7 ? 10 : 5); }
  }
}

bool Pet::meet(uint32_t id) {
  for (uint32_t m : s_.met) if (m == id) return false;
  memmove(s_.met + 1, s_.met, sizeof(s_.met) - sizeof(s_.met[0]));
  s_.met[0] = id;
  s_.friends++;
  gain(5);
  return true;
}

bool Pet::load(const void* data, size_t len) {
  if (len != sizeof(s_)) return false;
  Saved t;
  memcpy(static_cast<void*>(&t), data, len);
  if (t.version != 1) return false;
  s_ = t;
  for (int16_t& n : s_.need) n = int16_t(std::clamp<int>(n, 0, kTop));
  for (uint8_t& l : s_.level) l = uint8_t(std::clamp<int>(l, 1, kLevels));
  if (s_.name >= kNameCount) s_.name = 0;
  if (s_.quiz > kQuizLevels) s_.quiz = kQuizLevels;
  return true;
}

}  // namespace mc
