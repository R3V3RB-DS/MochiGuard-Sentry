#include "yoru.h"

#include <Arduino.h>
#include <esp_random.h>

#include "app.h"
#include "around.h"
#include "bt.h"
#include "core/art.h"
#include "core/clock.h"
#include "core/fun.h"
#include "core/names.h"
#include "core/talk.h"
#include "core/words.h"
#include "card.h"
#include "friends.h"
#include "library.h"
#include "player.h"
#include "radio.h"
#include "sound.h"
#include "ui.h"

namespace yoru {

using namespace mc;
using Lines = mc::words::Group;
using cast::Act;
using cast::Fx;
using type::Icon;

mc::Pet pet;

static Scr scr = Scr::Home;
static bool shown = false;       // its screen is up
static uint32_t enteredAt = 0, touchedAt = 0, savedAt = 0;
static int choice = 0;           // what a picker shows
static int themeNow = 0;
static bool knobsStale = false;

static uint32_t rnd(uint32_t n) { return esp_random() % n; }
static uint32_t clockNow() { time_t t = time(nullptr); return t > 1700000000 ? uint32_t(t) : 0; }
static int hour() { return localHour(clockNow(), app.settings.v4.tzMinutes); }
static const char* you() { return app.settings.v25.owner[0] ? app.settings.v25.owner : "human"; }
static bool all() { return app.settings.v4.sound && app.settings.v18.cat; }
static void voice(sound::Tune t) { if (all() && !(app.settings.v4.quiet && inHours(hour(), app.settings.v4.quietFrom, app.settings.v4.quietTo))) sound::play(t, app.settings.v4.loud); }

// ---- what is in the picture ----

struct Look {
  uint32_t place = 0;            // 0: the theme
  Act act = Act::Idle;
  int8_t front = -1, sign = -1, over = -1;  // Fx, or -1
  int8_t dx = 0, signDx = 0, signDy = 0;
  bool once = false;
  bool operator==(const Look& o) const { return place == o.place && act == o.act && front == o.front && sign == o.sign && over == o.over && dx == o.dx && signDx == o.signDx && signDy == o.signDy && once == o.once; }
};
static uint32_t fxId(int f, int stage) { return f < 0 ? 0 : cast::fx(Fx(f), Fx(f) >= Fx::SignFood && Fx(f) < Fx::BrokeGuitar ? 0 : stage); }
static int coatNow() { return scr == Scr::Cats && choice < cast::kCoats ? choice : pet.coat() < cast::kCoats ? pet.coat() : 0; }
static int themeFor(int t) {
  if (t < cast::kThemes) return t;
  int day, month = localMonth(clockNow(), app.settings.v4.tzMinutes, day);
  return seasonTheme(month, day, hour());
}
static int placeNow() { return themeFor(pet.theme()); }
static int fitFor(int f) {
  f = fitForStage(f, pet.stage(), themeNow);
  return f > 1 && !player::hasFit(f) ? 1 : f;
}
static int fitAt(int i);
static int fitNow() { return fitFor(scr == Scr::Fits && choice ? fitAt(choice) : scr == Scr::Fits ? int(Pet::kAuto) : pet.fit()); }

int wears() { return fitFor(pet.fit()); }

static Look looks;
static void put(const Look& l) {
  looks = l;
  const bool legend = pet.stage() == 3;   // it has galaxy tails, and a glow of its own behind it
  // The props are drawn in three sizes. What a legend has in common with a grown cat is the same picture, see cast::cat.
  const int stage = std::min(2, pet.stage());
  auto part = [](uint32_t id, int coatOf = 0, int dx = 0, bool once = false, int dy = 0) { player::Part p; p.id = id; p.coat = coatOf; p.dx = dx; p.once = once; p.dy = dy; return p; };
  const bool meal = l.front >= int(Fx::FoodFish) && l.front <= int(Fx::FoodDonut);  // the bottom of the picture is cut off on a sideways screen
  player::set(player::Place, part(l.place ? l.place : cast::place(themeNow)));
  player::set(player::Over, part(l.place ? l.over >= 0 ? fxId(l.over, stage) : 0 : l.over >= 0 ? fxId(l.over, stage) : cast::kTheme[themeNow].over ? cast::over(themeNow) : 0, 0, 0));
  bool still = l.act == Act::Bath || l.act == Act::Jab || l.act == Act::Sleep;
  player::set(player::Back, part(legend && !still ? cast::fx(Fx::Legend, stage) : 0, 0, l.dx));
  player::Part it = player::mine(coatNow(), fitNow(), pet.stage(), l.act);
  it.dx = l.dx; it.once = l.once;
  player::set(player::Cat, it);
  player::set(player::Front, part(fxId(l.front, stage), 0, l.front >= int(Fx::FoeBug) ? 0 : l.dx, false, l.front >= int(Fx::BrokeGuitar) ? -8 : meal ? stage ? -4 : -14 : 0));
  player::set(player::Sign, part(fxId(l.sign, stage), 0, l.signDx, false, l.signDy));
}

static void shade() {
  Tint t;
  if (looks.place == 0 && darkHour(hour())) { t.r = 25; t.g = 25; t.b = 30; }
  if (!pet.guarding() && !looks.place) { t.r = 30; t.g = 22; t.b = 24; }
  player::tint(t);
}

// ---- words on top of the picture ----

enum class Top : uint8_t { None, Caption, Needs, Score };
struct Words { Top top = Top::None; char head[40] = "", line[56] = ""; uint32_t hue = 0; int8_t percent = -1; int8_t a = 0, b = 0; char say[84] = ""; bool low = false; };
static Words now_, drawn_;
static bool wordsStale = true;
static char said[84] = "";
static uint32_t saidUntil = 0;

static void words(const Words& w);
ui::Frame around();
// On its own screens the words stand beside the picture, only what it says is on top of it.
static void frameWords(const Words& w) {
  auto& g = app.screen.gfx();
  if (around() == ui::Frame::Talk) {
    if (wordsStale || strcmp(w.say, drawn_.say)) ui::frameTalk(g, w.say, player::ready());
    player::hole(0, 0, 0, 0, 0, 0); player::hole(1, 0, 0, 0, 0, 0);
    drawn_ = w;
    wordsStale = false;
    return;
  }
  if (around() == ui::Frame::Den) {
    const bool same = !wordsStale && !w.say[0] && !drawn_.say[0] && !strcmp(w.head, drawn_.head) && !strcmp(w.line, drawn_.line) && w.hue == drawn_.hue && (w.percent < 0) == (drawn_.percent < 0);
    if (w.say[0]) { if (wordsStale || strcmp(w.say, drawn_.say)) ui::frameTalk(g, w.say, player::ready()); }
    else if (!same || w.percent != drawn_.percent) ui::frameNote(g, w.head, w.line, w.hue, w.percent, same, player::ready());
    player::hole(0, 0, 0, 0, 0, 0); player::hole(1, 0, 0, 0, 0, 0);
    drawn_ = w;
    wordsStale = false;
    return;
  }
  static int cells[4];
  int now[4];
  for (int i = 0; i < 4; i++) now[i] = pet.need(Need(i));
  if (around() == ui::Frame::Around) { if (wordsStale || memcmp(now, cells, sizeof(now))) { memcpy(cells, now, sizeof(now)); ui::frameNeeds(g, cells, pet.stage() >= Pet::kStages - 1 ? -1 : pet.growth()); } }
  else if (w.top == Top::Caption && (wordsStale || strcmp(w.head, drawn_.head) || strcmp(w.line, drawn_.line) || w.hue != drawn_.hue)) ui::frameCaption(g, w.head, w.line, w.hue);
  player::hole(0, 0, 0, 0, 0, 0);
  ui::Box t;
  if (w.say[0]) t = ui::bubbleBox(g, w.say, false);
  player::hole(1, t.x, t.y, t.w, t.h, t.r);
  if (w.say[0] && (wordsStale || strcmp(w.say, drawn_.say))) ui::bubble(g, t, w.say);
  Words keep = w;
  if (w.top != Top::Caption) { memcpy(keep.head, drawn_.head, sizeof(keep.head)); memcpy(keep.line, drawn_.line, sizeof(keep.line)); keep.hue = drawn_.hue; }
  drawn_ = keep;
  wordsStale = false;
}

static void words(const Words& w) {
  if (around() != ui::Frame::None) return frameWords(w);
  bool top = w.top != drawn_.top || strcmp(w.head, drawn_.head) || strcmp(w.line, drawn_.line) || w.percent != drawn_.percent || w.hue != drawn_.hue || w.a != drawn_.a || w.b != drawn_.b;
  bool talk = strcmp(w.say, drawn_.say) || w.low != drawn_.low;
  if (!top && !talk && !wordsStale) return;
  auto& g = app.screen.gfx();
  static int cells[4], old[4];
  ui::Box b;
  if (w.top == Top::Caption) b = ui::captionBox(w.line[0], false);
  else if (w.top == Top::Score) b = ui::captionBox(true, false);
  else if (w.top == Top::Needs) b = ui::needsBox();
  bool gone = (drawn_.top != Top::None && w.top == Top::None) || (drawn_.say[0] && !w.say[0]);
  player::hole(0, b.x, b.y, b.w, b.h, b.r);
  ui::Box t;
  if (w.say[0]) t = ui::bubbleBox(g, w.say, w.low);
  player::hole(1, t.x, t.y, t.w, t.h, t.r);
  if (top || wordsStale) {
    if (w.top == Top::Caption) ui::caption(g, b, w.head, w.line, w.hue, w.percent);
    else if (w.top == Top::Score) ui::score(g, b, pet.name(), w.head, w.a, w.b, Duel::kHearts, w.line);
    else if (w.top == Top::Needs) { for (int i = 0; i < 4; i++) cells[i] = pet.need(Need(i)); ui::needs(g, b, cells); memcpy(old, cells, sizeof(old)); }
  }
  if (w.say[0] && (talk || wordsStale)) ui::bubble(g, t, w.say);
  drawn_ = w;
  wordsStale = false;
  // Without a card nothing paints over old words, so the still picture is drawn again.
  if (gone && !player::ready()) knobsStale = true;
}

void say(const char* text, uint32_t ms) { snprintf(said, sizeof(said), "%s", text); saidUntil = (millis() + ms) | 1; }

// ---- scenes: a few moments, one after another. A tap ends them ----

struct Beat { Look look; uint16_t ms = 0; const char* head = ""; const char* line = ""; const char* say = ""; uint32_t hue = 0; sound::Tune tune = sound::Tune::None; };
static constexpr int kBeats = 6;
static Beat beat[kBeats];
static int beats = 0, beatAt = 0;
static uint32_t beatUntil = 0;
static char headText[40], lineText[56];

static bool poking = false;       // the scene is only an answer to a poke, so the next poke may follow at once
static void clearShow() { beats = beatAt = 0; poking = false; }
static Beat& add(Act act, uint16_t ms, uint32_t place = 0, int front = -1, int sign = -1) {
  Beat& b = beat[beats < kBeats ? beats++ : kBeats - 1];
  b = Beat();
  b.look.place = place; b.look.act = act; b.look.front = int8_t(front); b.look.sign = int8_t(sign); b.ms = ms;
  return b;
}
static void play() { beatAt = 0; beatUntil = 0; }
bool busy() { return beats > 0; }

struct Waiting { uint8_t kind = 0; int a = 0; bool b = false; };
static Waiting queue_[4];
static int queued = 0;
enum : uint8_t { QGrew = 1, QLevel, QMission, QFoe, QFight, QFound, QFriend, QBroke, QWarn, QCross, QBack };
static void later(uint8_t kind, int a, bool b = false) {
  for (int i = 0; i < queued; i++) if (queue_[i].kind == kind && queue_[i].a == a) return;
  if (queued < 4) queue_[queued++] = {kind, a, b};
}

// What can break while it plays with it. Kept by number in the save, so only add to the end.
struct Breaks { Act act; Fx with; const char *head, *line, *thing; };
static constexpr Breaks kBreaks[] = {
  {Act::Idle, Fx::Guitar, "Twang!", "The guitar broke", "that guitar"}, {Act::Play, Fx::ToyBall, "Crash!", "There goes the window", "that window"},
  {Act::Idle, Fx::Gamepad, "Crack!", "The gamepad broke", "that gamepad"}, {Act::Idle, Fx::Laptop, "Bzzt!", "The laptop died", "that laptop"},
  {Act::Idle, Fx::Balloon, "Bang!", "The balloon popped", "that balloon"}, {Act::Idle, Fx::Camera, "Crunch!", "The camera broke", "that camera"},
  {Act::Idle, Fx::Umbrella, "Snap!", "The umbrella broke", "that umbrella"}, {Act::Look, Fx::Cupfall, "Smash!", "The cup is in bits", "that cup"},
  {Act::Play, Fx::ToyYarn, CAT_DOG("Oh no!", "Floof!"), CAT_DOG("The yarn is one big knot", "The pillow exploded"), CAT_DOG("that yarn", "that pillow")}};
static constexpr int kBreakables = sizeof(kBreaks) / sizeof(kBreaks[0]);
static const char* brokenThing() { return kBreaks[pet.broken() < kBreakables ? pet.broken() : 0].thing; }

static int brokenFx(int i) { return int(Fx::BrokeGuitar) + (i < kBreakables ? i : 0); }  // drawn in the same order
static_assert(int(Fx::BrokeYarn) - int(Fx::BrokeGuitar) + 1 == kBreakables);

static void startWaiting() {
  if (!queued || busy()) return;
  Waiting w = queue_[0];
  memmove(queue_, queue_ + 1, sizeof(queue_) - sizeof(queue_[0]));
  queued--;
  clearShow();
  switch (w.kind) {
    case QGrew: {
      snprintf(headText, sizeof(headText), "%s grew up!", pet.name());
      snprintf(lineText, sizeof(lineText), "Now a %s", w.a == 1 ? "young " PET : w.a == 2 ? CAT_DOG("grown cat with cat's eyes", "grown dog with a super nose") : "legend, with golden gear");
      Beat& a = add(Act::Spin, 2400, cast::set(cast::Set::BurstGold), int(Fx::Sparkle)); a.head = "Something is happening"; a.hue = 0xF2AE45u; a.tune = sound::Tune::Happy;
      Beat& b = add(Act::Cheer, 4500, cast::set(cast::Set::BurstGold), int(Fx::Confetti)); b.head = headText; b.line = lineText; b.hue = 0xF2AE45u; b.tune = sound::Tune::Win;
      Beat& c = add(Act::Flip, 3000, cast::set(cast::Set::BurstGold), int(Fx::Stars)); c.head = "New outfits!"; c.line = w.a == 2 ? "All of them. Look under Style" : "My own ones. Look under Style"; c.hue = 0xF2AE45u;
      break;
    }
    case QLevel: {
      snprintf(headText, sizeof(headText), "%s level %d!", w.a >= 100 ? "Bluetooth" : "WiFi", w.a % 100);
      Beat& b = add(Act::Cheer, 3500, cast::set(cast::Set::BurstBlue), int(Fx::Stars)); b.head = headText; b.line = w.a % 100 >= Pet::kLevels ? "As fast as it gets" : "The scan is faster now"; b.hue = 0x5AB4FFu; b.tune = sound::Tune::Win;
      break;
    }
    case QMission: {
      snprintf(lineText, sizeof(lineText), "%s", Pet::missionText(pet.mission(w.a)));
      Beat& b = add(Act::Dance, 3500, cast::set(cast::Set::BurstGreen), int(Fx::Notes)); b.head = "Mission done!"; b.line = lineText; b.hue = 0x3DD68Cu; b.tune = sound::Tune::Win;
      break;
    }
    case QFoe: {
      snprintf(headText, sizeof(headText), "%s", cast::kFoe[w.a]);
      Beat& b = add(Act::Hunt, 4000, cast::set(cast::Set::BurstViolet), int(cast::foe(w.a))); b.look.dx = -50; b.head = headText; b.line = "New in your list of foes"; b.hue = 0xA86BFFu; b.tune = sound::Tune::Meow;
      break;
    }
    case QFight: {
      uint32_t arena = cast::set(cast::Set::Arena);
      Beat& a = add(Act::Alert, 1400, arena, -1, int(Fx::SignBang)); a.head = "An attack!"; a.hue = 0xFF6B5Eu; a.tune = sound::Tune::Hiss;
      Beat& b = add(Act::Fight, 3200, arena, int(cast::foe(w.a))); b.look.dx = -50; b.head = cast::kFoe[w.a]; b.hue = 0xFF6B5Eu;
      snprintf(lineText, sizeof(lineText), "%s fights it off", pet.name()); b.line = lineText;
      Beat& s = add(Act::Fight, 1600, arena, int(cast::foe(w.a))); s.look.dx = -50; s.look.sign = int8_t(Fx::Slashes); s.look.signDx = 34; s.head = b.head; s.line = lineText; s.hue = b.hue; s.tune = sound::Tune::Hiss;
      Beat& c = add(Act::Dizzy, 2200, arena, int(cast::beaten(w.a)), -1); c.look.dx = -50; c.head = "Got it!"; c.hue = 0xF2AE45u;
      Beat& d = add(Act::Kungfu, 2600, arena, int(Fx::Confetti)); d.head = "Still standing"; d.line = w.b ? "New in my list of foes!" : "Let me rest a bit after this"; d.hue = 0x3DD68Cu; d.tune = sound::Tune::Win;
      break;
    }
    case QFound: {
      static constexpr struct { const char *head, *line; Fx sign; cast::Set set; uint32_t hue; } kFound[] = {
        {"A tracking tag", "I'm watching if it follows you", Fx::SignTag, cast::Set::BurstRed, 0xFF6B5Eu}, {"A camera nearby", "Tap the camera counter to see it", Fx::SignCam, cast::Set::BurstBlue, 0x5AB4FFu},
        {"A Flipper Zero", "Owning one isn't an attack", Fx::SignHack, cast::Set::BurstViolet, 0xA86BFFu}, {"A skimmer part", "Look closely at cash machines", Fx::SignBang, cast::Set::BurstRed, 0xFF6B5Eu},
        {"A hacker's gadget", "I'm keeping an eye on it", Fx::SignHack, cast::Set::BurstViolet, 0xA86BFFu}};
      auto& f = kFound[w.a];
      Beat& b = add(w.a == 0 || w.a == 3 ? Act::Alert : Act::Look, 2600, cast::set(f.set), w.a == 1 ? int(Fx::Magnify) : -1, int(f.sign)); b.head = f.head; b.line = f.line; b.hue = f.hue; b.tune = sound::Tune::Meow;
      break;
    }
    case QBroke: {
      auto& k = kBreaks[w.a];
      add(k.act, 1600, 0, int(k.with));
      Beat& b = add(Act::Scared, 2200, 0, brokenFx(w.a), int(Fx::SignBang)); b.head = k.head; b.line = k.line; b.hue = 0xE8A33Du; b.tune = sound::Tune::Hiss;
      Beat& c = add(Act::Cry, 3200, 0, brokenFx(w.a)); c.head = k.line; c.line = "Play with me to cheer me up"; c.hue = 0xE8A33Du;
      break;
    }
    case QWarn: { Beat& b = add(Act::Sad, 5000, 0, int(Fx::Sweat)); b.head = "Don't forget me!"; b.line = "Soon I'll stop guarding"; b.hue = 0xE8A33Du; b.tune = sound::Tune::Meow; break; }
    case QCross: { Beat& b = add(Act::Angry, 7000, 0, int(Fx::Puffs)); b.head = "I'm off duty!"; b.line = "Feed, wash and play with me"; b.hue = 0xFF6B5Eu; b.tune = sound::Tune::Hiss; break; }
    case QBack: { Beat& b = add(Act::Cheer, 4000, 0, int(Fx::Confetti)); b.head = "Back on guard!"; b.line = "Thank you for looking after me"; b.hue = 0x3DD68Cu; b.tune = sound::Tune::Win; break; }
    case QFriend: {
      Beat& b = add(Act::Wave, 3500, cast::set(cast::Set::BurstGold), int(Fx::Hearts), int(Fx::SignFriends)); b.head = "Someone new!"; snprintf(lineText, sizeof(lineText), "%s says hello", petName(w.a, w.b)); b.line = lineText; b.hue = 0xFF7BB0u; b.tune = sound::Tune::Happy;
      break;
    }
  }
  play();
}

// ---- what it does by itself, and what it says ----

struct Idle { Act act; int8_t front; uint8_t on; };  // on: something is going on. Which stages do it, a bit each: 1 kitten, 2 young, 4 grown, 8 legendary
static constexpr Idle kIdle[] = {
  {Act::Look, -1, 15}, {Act::Groom, -1, 15}, {Act::Yawn, -1, 15}, {Act::Happy, int8_t(Fx::Hearts), 15}, {Act::Dance, int8_t(Fx::Notes), 15},
  {Act::Idle, int8_t(Fx::Butterfly), 15}, {Act::Sneeze, -1, 15}, {Act::Look, int8_t(Fx::Magnify), 15}, {Act::Scan, int8_t(Fx::Waves), 15},
  {Act::Idle, int8_t(Fx::Laptop), 14}, {Act::Idle, int8_t(Fx::Book), 15}, {Act::Idle, int8_t(Fx::Gamepad), 15}, {Act::Idle, int8_t(Fx::Guitar), 14},
  {Act::Idle, int8_t(Fx::Dumbbell), 14}, {Act::Idle, int8_t(Fx::Camera), 14}, {Act::Idle, int8_t(Fx::Balloon), 15}, {Act::Look, int8_t(Fx::Cupfall), 15},
  {Act::Idle, int8_t(Fx::Box), 15}, {Act::Idle, int8_t(Fx::Umbrella), 15}, {Act::Idle, int8_t(Fx::Stars), 15}, {Act::Hunt, -1, 15}, {Act::Wave, -1, 15},
  {Act::Idle, int8_t(Fx::Gem), 15}, {Act::Cheer, -1, 15}, {Act::Play, int8_t(Fx::ToyYarn), 15}, {Act::Play, int8_t(Fx::ToyBall), 15},
  {Act::Play, int8_t(Fx::ToyMouse), 15}, {Act::Play, int8_t(Fx::ToyStar), 15}, {Act::Play, int8_t(Fx::ToyFishy), 15},
  {Act::Eat, int8_t(Fx::FoodFish), 15}, {Act::Eat, int8_t(Fx::FoodRamen), 15}, {Act::Eat, int8_t(Fx::FoodSushi), 15},
  {Act::Eat, int8_t(Fx::FoodMilk), 15}, {Act::Eat, int8_t(Fx::FoodBoba), 15}, {Act::Eat, int8_t(Fx::FoodPizza), 15},
  {Act::Eat, int8_t(Fx::FoodDonut), 15}, {Act::Eat, int8_t(Fx::FoodMelon), 15}, {Act::Hunt, int8_t(Fx::Butterfly), 15},
  {Act::Hunt, int8_t(Fx::ToyMouse), 15}, {Act::Look, int8_t(Fx::Coinflip), 15}, {Act::Look, int8_t(Fx::Qmarks), 15}, {Act::Alert, int8_t(Fx::Bangs), 15},
  {Act::Happy, int8_t(Fx::Sparkle), 15}, {Act::Cheer, int8_t(Fx::Confetti), 15}, {Act::Dance, int8_t(Fx::Stars), 15},
  {Act::Dance, int8_t(Fx::Confetti), 15}, {Act::Groom, int8_t(Fx::Sparkle), 15}, {Act::Look, int8_t(Fx::Gem), 15}, {Act::Wave, int8_t(Fx::Hearts), 15},
  {Act::Dizzy, int8_t(Fx::Dizzystars), 15}, {Act::Scan, int8_t(Fx::Magnify), 15},
  // for everyone
  {Act::Stretch, -1, 15}, {Act::Roll, -1, 15}, {Act::Peek, -1, 15}, {Act::Knead, int8_t(Fx::Hearts), 15}, {Act::Blep, -1, 15}, {Act::Shake, -1, 15},
  {Act::Spin, int8_t(Fx::Sparkle), 15}, {Act::Jump, -1, 15}, {Act::Clap, -1, 15}, {Act::Laugh, -1, 15}, {Act::Shy, -1, 15}, {Act::Love, int8_t(Fx::Hearts), 15},
  {Act::Think, -1, 15}, {Act::Idea, -1, 15}, {Act::Snooze, int8_t(Fx::Zzz), 15}, {Act::Bubble, -1, 15}, {Act::Sniff, -1, 15}, {Act::Point, int8_t(Fx::Butterfly), 15}, {Act::Pounce, int8_t(Fx::ToyMouse), 15},
  // a baby kitten is all legs, and falls over them
  {Act::Tumble, -1, 1}, {Act::Tumble, int8_t(Fx::Dizzystars), 1}, {Act::Tumble, int8_t(Fx::ToyBall), 1}, {Act::Chase, -1, 3}, {Act::Chase, int8_t(Fx::Dizzystars), 1}, {Act::Zoom, -1, 3}, {Act::Hiccup, -1, 1},
  {Act::Pounce, int8_t(Fx::ToyBall), 1}, {Act::Pounce, int8_t(Fx::Butterfly), 1}, {Act::Pounce, int8_t(Fx::ToyYarn), 1}, {Act::Roll, int8_t(Fx::ToyYarn), 3}, {Act::Peek, int8_t(Fx::Box), 1}, {Act::Scared, int8_t(Fx::Butterfly), 1},
  {Act::Jump, int8_t(Fx::Butterfly), 1}, {Act::Sniff, int8_t(Fx::Cupfall), 1}, {Act::Knead, -1, 1}, {Act::Snooze, -1, 1}, {Act::Blep, int8_t(Fx::FoodMilk), 1}, {Act::Hiccup, int8_t(Fx::FoodMilk), 1},
  {Act::Shy, int8_t(Fx::Hearts), 1}, {Act::Stretch, int8_t(Fx::Zzz), 1}, {Act::Clap, int8_t(Fx::Stars), 1}, {Act::Laugh, int8_t(Fx::Balloon), 1},
  // a young cat shows off
  {Act::Skate, -1, 14}, {Act::Rock, int8_t(Fx::Notes), 14}, {Act::Flip, -1, 14}, {Act::Shrug, -1, 14}, {Act::Facepalm, -1, 14}, {Act::Pushup, -1, 14}, {Act::Juggle, -1, 14}, {Act::Sneak, -1, 14}, {Act::Skate, int8_t(Fx::Stars), 2}, {Act::Think, int8_t(Fx::Book), 2},
  // a grown one is a guard
  {Act::Kungfu, -1, 12}, {Act::Salute, -1, 12}, {Act::Bow, -1, 12}, {Act::Magic, -1, 12}, {Act::Sneak, int8_t(Fx::Magnify), 12}, {Act::Kungfu, int8_t(Fx::Stars), 12},
  // and a legend does what nobody else can
  {Act::Float, -1, 8}, {Act::Float, int8_t(Fx::Stars), 8}, {Act::Magic, int8_t(Fx::Sparkle), 8}, {Act::Spin, int8_t(Fx::Confetti), 8}, {Act::Bow, int8_t(Fx::Confetti), 8}};
static constexpr int kIdles = sizeof(kIdle) / sizeof(kIdle[0]);
static uint32_t seen[(kIdles + 31) / 32];  // which of them it did already: every one comes by before any comes back
static const Idle& nextIdle(int stage) {
  for (;;) {
    for (int k = int(rnd(kIdles)), i = 0; i < kIdles; i++, k = (k + 1) % kIdles) {
      if (seen[k / 32] >> k % 32 & 1 || !(kIdle[k].on >> stage & 1)) continue;
      seen[k / 32] |= uint32_t(1) << k % 32;
      return kIdle[k];
    }
    memset(seen, 0, sizeof(seen));
  }
}
static Idle doing = {Act::Idle, -1, 0};
static uint32_t breakAt = 0;      // from then on, the next thing it plays with that can break does
static uint32_t doneAt = 0, talkAt = 20000;

// Something of this kind to say, from the memory card or, without it, the few in the program.
static const char* any(Lines g) {
  static char t[80];
  const int n = mc::words::count(g);
  if (n) mc::words::get(g, int(rnd(uint32_t(n))), t, sizeof(t)); else t[0] = 0;
  return t;
}
template <typename T, size_t N> static T any(const T (&l)[N]) { return l[rnd(N)]; }

static void chat() {
  static char t[80];
  switch (pet.feeling()) {
    case Feeling::Cross: say(any(Lines::Cross)); return;
    case Feeling::Ill: say(any(Lines::Ill)); return;
    case Feeling::Asleep: return;
    case Feeling::Hungry: say(any(Lines::Hungry)); return;
    case Feeling::Dirty: say(any(Lines::Dirty)); return;
    case Feeling::Lonely: say(any(Lines::Lonely)); return;
    case Feeling::Tired: say(any(Lines::Tired)); return;
    case Feeling::Upset: snprintf(t, sizeof(t), rnd(2) ? "I'm still cross about %s." : "I don't want to talk about %s. Play with me?", brokenThing()); say(t); return;
    default: break;
  }
  if (pet.warned()) { say("I feel forgotten. Soon I'll stop guarding."); return; }
  int h = hour(), b, n;
  switch (rnd(9)) {
    case 0: say(cast::kTheme[themeNow].line); return;
    case 4: case 5: say(any(Lines(int(Lines::Cheeky) + int(pet.trait())))); return;
    case 6:
      if (!app.settings.v25.owner[0]) break;
      snprintf(t, sizeof(t), rnd(2) ? "I'm glad you're my human, %s." : "Psst, %s. Want to play?", you());
      say(t); return;
    case 1:
      around::steady(b, n);
      if (b > 3) snprintf(t, sizeof(t), "%d Bluetooth gadgets around us.", b); else if (n > 2) snprintf(t, sizeof(t), "%d WiFi networks. All noted.", n); else break;
      say(t); return;
    case 2:
      if (h < 0) break;
      say(h < 5 ? "It's very late. Sleep well, I'll keep watch." : h < 11 ? "Good morning! All safe." : h < 17 ? CAT_DOG("Nice afternoon for a nap.", "Nice afternoon for a walk.") : h < 21 ? "Cosy evening. How was your day?" : "Bedtime soon? I've got the night shift."); return;
    case 3:
      for (int i = 0; i < Pet::kMissions; i++) if (!pet.finished(i)) { snprintf(t, sizeof(t), "Today's mission: %s", Pet::missionText(pet.mission(i))); say(t, 7000); return; }
      break;
    default: break;
  }
  say(any(Lines::Chat));
}

// Now and then it asks for something small. A tap on the cat is the answer. Nothing happens when nobody answers.
struct Wish { Act act; int8_t front; const char* ask; Act then; int8_t with; const char* thanks; };
static constexpr Wish kWish[] = {
  {Act::Wave, -1, "High five? Tap me!", Act::Cheer, int8_t(Fx::Stars), "Smack! Best paw in town."},
  {Act::Play, int8_t(Fx::ToyBall), "Throw it! Tap me!", Act::Play, int8_t(Fx::ToyBall), "Got it! Again some time?"},
  {Act::Dance, int8_t(Fx::Notes), "Dance with me? Tap me!", Act::Dance, int8_t(Fx::Confetti), "We've got the moves!"},
  {Act::Look, int8_t(Fx::Qmarks), "Guess what I'm thinking? Tap me!", Act::Eat, int8_t(Fx::FoodPizza), "It was pizza. It's always pizza."},
  {Act::Look, int8_t(Fx::Coinflip), "Heads or tails? Tap me!", Act::Cheer, int8_t(Fx::Sparkle), "Your side! You win."},
  {Act::Look, int8_t(Fx::Box), "Peekaboo! Tap me!", Act::Happy, int8_t(Fx::Hearts), "You found me!"},
  {Act::Hunt, int8_t(Fx::Butterfly), "Shh. Help me catch it? Tap!", Act::Look, int8_t(Fx::Butterfly), "It got away. It's pretty, though."},
  {Act::Yawn, -1, "Wake me up a bit? Tap me!", Act::Cheer, -1, "I'm awake! I'm awake!"},
  {Act::Idle, int8_t(Fx::Dumbbell), "Count with me? Tap me!", Act::Cheer, int8_t(Fx::Dumbbell), "Ninety nine... one hundred!"},
  {Act::Happy, -1, CAT_DOG("Tell me I'm fluffy? Tap me!", "Am I a good dog? Tap me!"), Act::Happy, int8_t(Fx::Hearts), "I knew it."},
  {Act::Juggle, -1, "How many can I juggle? Tap me!", Act::Laugh, -1, "Three! Don't ask for four."}, {Act::Magic, -1, "Want to see a trick? Tap me!", Act::Magic, int8_t(Fx::Stars), "Ta-da! No questions, please."},
  {Act::Shy, -1, "Can I tell you a secret? Tap me!", Act::Love, int8_t(Fx::Hearts), "You're my favourite."}, {Act::Think, -1, "What's one and one? Tap me!", Act::Idea, -1, "Two! Two " PET "s is best."},
  {Act::Peek, -1, "Where am I? Tap me!", Act::Jump, int8_t(Fx::Stars), "Here I am! Did I scare you?"}, {Act::Rock, int8_t(Fx::Notes), "Sing with me? Tap me!", Act::Rock, int8_t(Fx::Confetti), "Thank you! We're on tour!"},
  {Act::Salute, -1, "Sentry reporting! Tap me!", Act::Salute, int8_t(Fx::Stars), "All clear, captain!"}};
static constexpr int kWishes = sizeof(kWish) / sizeof(kWish[0]);
static int wish = -1, lastWish = -1;
enum class From : uint8_t { Start, Feel, About };  // where a talk begins
static From talkFrom = From::Start;
static uint32_t wishUntil = 0, wishAt = 0;
// Once a day, for someone who keeps a diary: how are you? A tap on the cat starts the talk.
static constexpr Wish kDaily = {Act::Wave, int8_t(Fx::Hearts), "", Act::Happy, -1, ""};
static const Wish& wishOf(int i) { return i < kWishes ? kWish[i] : kDaily; }
static int dayAsks = 0;
static bool toAsk() {
  static uint16_t day = 0;
  const uint32_t clock = clockNow();
  const uint16_t today = clock ? uint16_t((int64_t(clock) + app.settings.v4.tzMinutes * 60) / 86400) : 0;
  if (today != day) { day = today; dayAsks = 0; }
  if (app.settings.v27.diary != 1 || dayAsks >= 3 || (today && app.settings.v27.day == today) || (clock && hour() < 7)) return false;
  dayAsks++;  // three times a day at most, and nothing happens when nobody answers
  return true;
}
static void askedToday() {
  dayAsks = 3;
  if (uint32_t clock = clockNow()) { app.settings.v27.day = uint16_t((int64_t(clock) + app.settings.v4.tzMinutes * 60) / 86400); store::saveSettings(app.settings); }
}
static bool quietHours() { return app.settings.v4.quiet && inHours(hour(), app.settings.v4.quietFrom, app.settings.v4.quietTo); }
static void wishes(uint32_t now) {
  if (!wishAt) wishAt = (now + 120000) | 1;
  if (wish >= 0) { if (int32_t(now - wishUntil) >= 0) wish = -1; return; }
  if (int32_t(now - wishAt) < 0) return;
  wishAt = (now + 240000 + rnd(240000)) | 1;
  const Feeling f = pet.feeling();
  if (quietHours() || friends::near() || (f != Feeling::Fine && f != Feeling::Glad)) return;
  const bool daily = toAsk();
  static char how[48];
  wish = daily ? kWishes : int(rnd(kWishes));
  if (wish == lastWish) wish = (wish + 1) % kWishes;
  if (!daily) lastWish = wish;
  const uint32_t ms = daily ? 40000 : 15000;
  wishUntil = now + ms;
  talkAt = std::max(talkAt, now + 60000);
  if (daily) snprintf(how, sizeof(how), "How are you today, %s? Tap me!", you());
  say(daily ? how : kWish[wish].ask, ms);
  voice(sound::Tune::Meow);
}
bool answer() {
  if (wish < 0 || scr != Scr::Home || busy() || int32_t(millis() - wishUntil) >= 0) return false;
  const Wish& k = wishOf(wish);
  const bool daily = wish == kWishes;
  wish = -1; saidUntil = 0;
  if (daily) { talkFrom = From::Feel; enter(Scr::Talk); return true; }
  pet.treat();
  clearShow();
  Beat& b = add(k.then, 3200, 0, k.with); b.say = k.thanks; b.tune = sound::Tune::Happy;
  play();
  return true;
}

static uint32_t seenAt = 0;
static int attacks = 0;
void attackSeen() { attacks++; }
void here() {
  const uint32_t now = millis();
  const bool back = seenAt && now - seenAt > 30 * 60000u;
  seenAt = now | 1;
  if (back && pet.guarding() && !pet.asleep()) {
    static char t[84];
    const int h = hour();
    const char* hello = h >= 5 && h < 11 ? "Good morning" : "You're back";
    if (attacks) snprintf(t, sizeof(t), "%s, %s! I saw %d attack%s. Look in the log.", hello, you(), attacks, attacks == 1 ? "" : "s");
    else snprintf(t, sizeof(t), "%s, %s! All quiet while you were gone.", hello, you());
    say(t, 9000);
    talkAt = std::max(talkAt, now + 60000);
  }
  if (back || seenAt) attacks = 0;
}

static Look idleLook(uint32_t now) {
  Look l;
  Feeling f = pet.feeling();
  static constexpr int8_t kSign[] = {-1, -1, int8_t(Fx::SignFood), int8_t(Fx::SignWash), int8_t(Fx::SignPlay), int8_t(Fx::SignZzz), -1, int8_t(Fx::SignIll), int8_t(Fx::SignAngry), int8_t(Fx::SignPlay)};
  l.sign = kSign[int(f)];
  bool turn = now / 9000 % 3 == 0;
  switch (f) {
    case Feeling::Asleep: l.act = Act::Sleep; l.front = int8_t(Fx::Zzz); return l;
    case Feeling::Ill: l.act = Act::Poorly; return l;
    case Feeling::Cross: l.act = turn ? Act::Angry : Act::Sulk; return l;
    case Feeling::Upset: l.act = turn ? Act::Cry : now / 9000 % 3 == 1 ? Act::Sad : Act::Angry; l.front = int8_t(brokenFx(pet.broken())); return l;
    case Feeling::Dirty: l.act = Act::Dirty; return l;
    case Feeling::Tired: l.act = turn ? Act::Yawn : Act::Tired; return l;
    case Feeling::Hungry: case Feeling::Lonely: if (turn || pet.percent(f == Feeling::Hungry ? Need::Food : Need::Happy) < 20) { l.act = Act::Sad; return l; } break;
    default: break;
  }
  if (wish >= 0) { l.act = wishOf(wish).act; l.front = wishOf(wish).front; l.sign = -1; return l; }
  if (!doneAt) doneAt = (now + 9000) | 1;
  if (!breakAt) breakAt = (now + 15 * 60000u) | 1;
  if (int32_t(now - doneAt) >= 0) {
    if (doing.on && int32_t(now - breakAt) >= 0) {
      for (int i = 0; i < kBreakables; i++) if (int(kBreaks[i].with) == doing.front && kBreaks[i].act == doing.act) {
        // Kittens are the clumsiest: about every two hours, and less often with every stage.
        breakAt = (now + uint32_t(90 + rnd(60)) * 60000u * uint32_t(1 + pet.stage())) | 1;
        pet.broke(i);
        later(QBroke, i);
        break;
      }
    }
    if (doing.on) { doing = {Act::Idle, -1, 0}; doneAt = (now + 3000 + rnd(4000)) | 1; }
    else {
      doing = nextIdle(pet.stage());
      doneAt = (now + 5000 + rnd(5000)) | 1;
      if (doing.act == Act::Happy) voice(sound::Tune::Purr); else if (doing.act == Act::Hunt) voice(sound::Tune::Meow);
    }
  }
  l.act = doing.act; l.front = doing.front;
  if (friends::near() && l.sign < 0) l.sign = int8_t(Fx::SignFriends);
  return l;
}

// ---- care ----

static void bounce(const char* why, Act act = Act::Groom, int sign = -1) { clearShow(); Beat& b = add(act, 2600, 0, -1, sign); b.say = why; play(); }
static bool refused(Care c) {
  if (c == Care::Done) return false;
  if (c == Care::Asleep) bounce("Zzz... wake me first...", Act::Sleep);
  else if (c == Care::Ill) bounce("I feel too poorly to play.", Act::Poorly, int(Fx::SignIll));
  else bounce(scr == Scr::Food ? "No more. I'm stuffed!" : scr == Scr::Toys ? "Too tired to play..." : "I'm already sparkling!", scr == Scr::Toys ? Act::Tired : Act::Groom);
  return true;
}
static void feed(int food) {
  bool fresh = !pet.tasted(food), sour = !pet.guarding();
  if (refused(pet.feed(food))) return;
  clearShow();
  Beat& a = add(Act::Eat, 4200, 0, int(cast::food(food))); a.tune = sound::Tune::Crunch;
  if (food == pet.cantStand() && pet.guarding()) {
    Beat& y = add(Act::Sad, 2600, 0, int(Fx::Sweat)); y.say = fresh ? "Bleh! Who eats this?" : "You know I can't stand this."; y.tune = sound::Tune::Hiss;
    play();
    return;
  }
  Beat& b = add(sour && !pet.guarding() ? Act::Sulk : Act::Happy, 2400, 0, sour && !pet.guarding() ? -1 : int(Fx::Hearts));
  b.say = sour && !pet.guarding() ? "Hmph. More, please." : food == pet.favourite() ? "My favourite! How did you know?" : fresh ? "Ooh, I've never had that!" : any((const char* const[]){"Yum!", "That hit the spot.", "Crumbs? What crumbs?"});
  b.tune = sound::Tune::Purr;
  play();
}
static void playWith(int toy) {
  const bool upset = pet.upset(), fresh = !pet.triedToy(toy);
  if (refused(pet.play(toy))) return;
  clearShow();
  Beat& a = add(Act::Play, 5200, 0, int(cast::toy(toy))); a.tune = sound::Tune::Happy;
  Beat& b = add(Act::Cheer, 2200, 0, int(Fx::Stars)); b.say = any((const char* const[]){"Again! Again!", "I win. As always.", "Best human ever."}); if (upset) b.say = "Okay. All is forgiven."; else if (toy == pet.favouriteToy() && fresh) b.say = "This one! This is my favourite toy!"; b.tune = sound::Tune::Meow;
  play();
}
static void wash() {
  if (refused(pet.wash())) return;
  clearShow();
  uint32_t room = cast::set(cast::Set::Bathroom);
  Beat& a = add(Act::Bath, 6500, room); a.look.over = -1; a.say = "Not the ears! ...Okay, the ears."; a.tune = sound::Tune::Bubbles;
  Beat& b = add(Act::Happy, 2600, 0, int(Fx::Sparkle)); b.say = "Fluffy again!"; b.tune = sound::Tune::Purr;
  play();
}
static void heal() {
  if (pet.medicine() != Care::Done) { bounce("I'm fine! No needles today."); return; }
  clearShow();
  uint32_t room = cast::set(cast::Set::Clinic);
  Beat& a = add(Act::Poorly, 2000, room, -1, int(Fx::SignIll)); a.say = "Will it hurt?";
  Beat& b = add(Act::Jab, 4200, room, -1, int(Fx::SignJab)); b.say = "Eep!"; b.tune = sound::Tune::Meow;
  Beat& c = add(Act::Happy, 3000, 0, int(Fx::Healing)); c.say = "Better already. Now a nap."; c.tune = sound::Tune::Purr;
  play();
}
// Once a day it has something for whoever comes to see it.
static void present() {
  const int days = pet.gift();
  if (!days) return;
  static constexpr struct { Fx fx; const char* what; } kGift[] = {
    {Fx::Gem, "A shiny gem!"}, {Fx::ToyMouse, CAT_DOG("A mouse! A toy one", "A bird! A squeaky one")}, {Fx::Butterfly, "A new butterfly friend"}, {Fx::Balloon, "A balloon!"}, {Fx::FoodDonut, "A doughnut. One bite is gone"},
    {Fx::ToyStar, CAT_DOG("A star I caught", "My frisbee. Throw it?")}, {Fx::Umbrella, "An umbrella, just in case"}, {Fx::Book, "My favourite book"}, {Fx::ToyFishy, CAT_DOG("A fish that squeaks", "The best stick ever")}, {Fx::FoodMelon, "A slice of summer"}};
  auto& k = kGift[rnd(sizeof(kGift) / sizeof(kGift[0]))];
  const uint32_t gold = cast::set(cast::Set::BurstGold);
  if (app.settings.v25.owner[0]) snprintf(headText, sizeof(headText), "For you, %s!", you()); else snprintf(headText, sizeof(headText), "I've got a present!");
  if (days > 1) snprintf(lineText, sizeof(lineText), "%d days in a row together", days); else snprintf(lineText, sizeof(lineText), "Come back tomorrow for another");
  Beat& a = add(Act::Look, 2200, gold, int(Fx::Box)); a.head = headText; a.line = "What could it be?"; a.hue = 0xF2AE45u; a.tune = sound::Tune::Meow;
  Beat& b = add(Act::Cheer, 3600, gold, int(k.fx)); b.head = k.what; b.line = lineText; b.hue = 0xF2AE45u; b.tune = sound::Tune::Win;
  play();
}

// ---- touching it ----

enum Spot : uint8_t { Ears, Nose, Tummy, Tail, Paws };
struct Touched { Act act; int8_t front, sign; const char* say; sound::Tune tune; };
static constexpr int8_t kNo = -1;
static constexpr Touched kTouched[][5] = {
  {{Act::Happy, kNo, int8_t(Fx::SignHeart), "Behind the ears. Yes. There.", sound::Tune::Purr}, {Act::Look, int8_t(Fx::Waves), kNo, "Careful! That's my antenna.", sound::Tune::Meow}, {Act::Groom, kNo, kNo, "Now I have to comb it again.", sound::Tune::Meow}, {Act::Shake, kNo, kNo, "Brrr! Ear wiggle!", sound::Tune::Meow}, {Act::Love, int8_t(Fx::Hearts), kNo, "I love ear scratches.", sound::Tune::Purr}},
  {{Act::Sneeze, kNo, kNo, "Ah... ah... choo!", sound::Tune::Meow}, {Act::Alert, kNo, kNo, "Boop! You got me.", sound::Tune::Tick}, {Act::Look, int8_t(Fx::Qmarks), kNo, "Is there something on my nose?", sound::Tune::Meow}, {Act::Blep, kNo, kNo, "Blep.", sound::Tune::Meow}, {Act::Shy, kNo, kNo, "Oh! Hello. You're very close.", sound::Tune::Meow}},
  {{Act::Happy, int8_t(Fx::Hearts), kNo, "Hee hee! That tickles!", sound::Tune::Happy}, {Act::Cheer, kNo, kNo, CAT_DOG("Not the tummy! Okay, the tummy.", "Belly rub! Belly rub!"), sound::Tune::Happy}, {Act::Happy, kNo, int8_t(Fx::SignHeart), CAT_DOG("Purrrrr.", "My leg kicks by itself!"), sound::Tune::Purr}, {Act::Laugh, kNo, kNo, "Ha ha! Stop! Ha ha! Don't stop!", sound::Tune::Happy}, {Act::Roll, kNo, kNo, "Tummy time!", sound::Tune::Purr}},
  {{Act::Angry, kNo, kNo, "Hey! The tail is not a toy.", sound::Tune::Hiss}, {Act::Alert, int8_t(Fx::Bangs), kNo, "Eek! Who's there?", sound::Tune::Meow}, {Act::Dance, kNo, kNo, "Swish! Can't catch it.", sound::Tune::Meow}, {Act::Chase, kNo, kNo, "I nearly had it!", sound::Tune::Meow}, {Act::Jump, int8_t(Fx::Bangs), kNo, "Whoa! Warn me first!", sound::Tune::Meow}},
  {{Act::Wave, int8_t(Fx::Stars), kNo, "High five!", sound::Tune::Happy}, {Act::Wave, kNo, kNo, "Pleased to meet you.", sound::Tune::Meow}, {Act::Groom, kNo, kNo, "I just washed those!", sound::Tune::Meow}, {Act::Knead, int8_t(Fx::Hearts), kNo, CAT_DOG("Making biscuits. Want one?", "Dig, dig, dig! Any treasure?"), sound::Tune::Purr}, {Act::Clap, kNo, kNo, "Clap, clap, clap!", sound::Tune::Happy}}};
struct Secret { int8_t at; Touched t; };
static constexpr Secret kSecret[] = {  // for those who keep going
  {7, {Act::Dizzy, int8_t(Fx::Dizzystars), kNo, "Whoa. Everything is spinning.", sound::Tune::Lose}}, {12, {Act::Dance, int8_t(Fx::Notes), kNo, "You found my dance button!", sound::Tune::Happy}},
  {18, {Act::Tired, kNo, kNo, "Low battery. Please poke gently.", sound::Tune::Lose}}, {25, {Act::Cheer, int8_t(Fx::Confetti), kNo, "Poke champion of the world!", sound::Tune::Win}}};
static int pokes = 0;
static uint32_t pokedAt = 0;
static void react(const Touched& t) {
  clearShow();
  Beat& b = add(t.act, 2200, 0, t.front, t.sign); b.say = t.say; b.tune = t.tune;
  play();
  poking = true;
}
static bool gentle() {  // nothing fancy while something is wrong
  switch (pet.feeling()) {
    case Feeling::Asleep: react({Act::Sleep, int8_t(Fx::Zzz), kNo, CAT_DOG("Mrrp... five more minutes...", "Wuff... five more minutes..."), sound::Tune::Purr}); return true;
    case Feeling::Ill: react({Act::Poorly, kNo, int8_t(Fx::SignIll), "Gently, please. I'm poorly.", sound::Tune::Meow}); return true;
    case Feeling::Cross: react({Act::Sulk, kNo, kNo, "Hmph.", sound::Tune::Hiss}); return true;
    case Feeling::Upset: react({Act::Angry, kNo, int8_t(Fx::SignPlay), "Not now. Play with me first.", sound::Tune::Hiss}); return true;
    default: return false;
  }
}
static bool within(int x, int y, int& rx, int& ry);
static void poke(int x, int y) {
  int rx = 0, ry = 20;
  within(x, y, rx, ry);
  if (gentle()) return;
  stroke();
  const uint32_t now = millis();
  pokes = pokes && int32_t(now - pokedAt) < 5000 ? pokes + 1 : 1;
  pokedAt = now;
  for (auto& k : kSecret) if (k.at == pokes) { if (k.at == 25) pokes = 0; react(k.t); return; }
  const Spot s = rx > 50 && ry < 45 ? Tail : ry < 10 ? Paws : ry < 28 ? Tummy : ry < 52 && abs(rx) < 30 ? Nose : Ears;
  static uint8_t turn[5];
  react(kTouched[s][turn[s]]);
  turn[s] = uint8_t((turn[s] + 1) % 5);
}
void rub(int x, int y) {
  if (scr != Scr::Care || !onCat(x, y) || (busy() && !poking)) return;
  if (gentle()) return;
  stroke();
  static uint32_t last = 0;
  static int rubs = 0;
  const uint32_t now = millis();
  rubs = int32_t(now - last) < 4000 ? rubs + 1 : 0;
  last = now;
  static constexpr Touched kRub[] = {{Act::Happy, kNo, int8_t(Fx::SignHeart), "Mmm. Don't stop.", sound::Tune::Purr}, {Act::Happy, int8_t(Fx::Hearts), kNo, CAT_DOG("Purrrrrrrr.", "Ooh. Right there. Yes."), sound::Tune::Purr},
                                     {Act::Happy, int8_t(Fx::Sparkle), kNo, "You're my favourite human.", sound::Tune::Purr}};
  const Touched& t = kRub[rubs < 2 ? 0 : rubs < 6 ? 1 : 2];
  if (poking && beatUntil && beats && beat[0].say == t.say) { beatUntil = (now + 2200) | 1; return; }  // it simply goes on
  react(t);
}

void sleepNow(bool on) { pet.sleep(on); if (on) voice(sound::Tune::Purr); else { clearShow(); Beat& b = add(Act::Yawn, 2600); b.say = "Good morning!"; play(); } knobsStale = true; }

void stroke() {
  touchedAt = millis();
  if (pet.asleep()) return;
  pet.stroke();
}

// ---- training ----

static int training = -1;        // 0 WiFi, 1 Bluetooth
static uint32_t trainFrom = 0, trainMs = 1;
static void train(int what) {
  if (pet.asleep()) { bounce("Zzz... wake me first...", Act::Sleep); return; }
  if (!pet.canTrain()) { bounce(pet.ill() ? "I feel too poorly to train." : "I need a nap before I train.", pet.ill() ? Act::Poorly : Act::Tired); return; }
  training = what; trainFrom = millis(); trainMs = pet.scanMs(what);
  if (what) app.startBluetoothScan(); else radio::scan();
  voice(sound::Tune::Meow);
}
static int heardNow(bool bluetooth) { int n[around::GroupCount], far[around::GroupCount]; around::count(n, far); int s = 0; if (!bluetooth) return n[around::Networks] + far[around::Networks]; for (int i = 0; i <= around::OtherBluetooth; i++) s += n[i] + far[i]; return s; }

// ---- games ----

static Duel duel;
static CopyCat copy;
static uint32_t gameAt = 0, gameUntil = 0;
static int gameStep = 0, gameWon = 0, boxWith = 0, lastTry = 0;
static bool waitTap = false;
static const char* gameLine = "";
static char gameText[56];
static const char* const kMoveName[] = {"a wall", "a bug", "a trick"};
static const char* const kHint[] = {"Stacking bricks?", "Hatching a bug?", "Hiding something?"};
static constexpr Act kDance[] = {Act::Wave, Act::Happy, Act::Dance, Act::Cheer};
static int foeNow = 0;

static void finish(bool won, const char* text) {
  pet.result(won);
  clearShow();
  Beat& b = add(won ? any((const Act[]){Act::Cheer, Act::Jump, Act::Flip}) : any((const Act[]){Act::Sad, Act::Facepalm, Act::Shrug}), 3400, won ? cast::set(cast::Set::BurstGold) : 0, won ? int(Fx::Confetti) : -1);
  b.head = won ? "You won!" : "Good try!"; b.line = text; b.hue = won ? 0xF2AE45u : 0x5AB4FFu; b.tune = won ? sound::Tune::Win : sound::Tune::Lose;
  play();
}
static void startGame() {
  gameWon = gameStep = lastTry = 0;
  gameAt = millis(); gameUntil = 0; waitTap = false; gameLine = "";
  if (scr == Scr::Duel) { duel.start(esp_random()); foeNow = int(rnd(cast::kFoes)); }
  if (scr == Scr::Copy) { copy.start(esp_random()); gameAt = millis() + 1200; gameLine = "Watch my moves"; }
  if (scr == Scr::Pounce) gameUntil = millis() + 2500 + rnd(3000);
  if (scr == Scr::Boxes) boxWith = int(rnd(3));
}
static void duelMove(Move m) {
  Move other = duel.plan();
  int r = duel.play(m);
  snprintf(lineText, sizeof(lineText), "%s used %s", cast::kFoe[foeNow], kMoveName[int(other)]);
  clearShow();
  uint32_t arena = cast::set(cast::Set::Arena);
  Beat& b = add(r > 0 ? Act::Fight : r < 0 ? Act::Dizzy : Act::Look, 1900, arena, int(r > 0 ? cast::beaten(foeNow) : cast::foe(foeNow)));
  b.look.dx = -50; b.head = r > 0 ? "Hit!" : r < 0 ? "Ouch!" : "Same move"; b.line = lineText; b.hue = r > 0 ? 0x3DD68Cu : r < 0 ? 0xFF6B5Eu : 0x5AB4FFu;
  b.tune = r > 0 ? sound::Tune::Happy : r < 0 ? sound::Tune::Hiss : sound::Tune::Tick;
  play();
}

// ---- talking: a friend to turn to, see core/talk.h. The diary is written here, and only here ----

static std::unique_ptr<Talk> talkNow;   // only there while it talks: 800 bytes is a lot here
static int lineAt = 0;            // which of its lines is up. The answers come with the last one
static bool written = false, breathing = false, rough = false;  // rough: the last talk was about something hard. Never saved
static uint32_t breathFrom = 0;
// More things that can come next, besides those of Talk.
enum : uint16_t { NextStart = Talk::FirstDeed - 1, NextTip = Talk::FirstDeed - 2, NextFeel = Talk::FirstDeed - 3 };

static Age age() { return Age(std::min<uint8_t>(app.settings.v27.age, 3)); }
static bool diaryOn() { return app.settings.v27.diary == 1 && mc::words::open(); }
static bool note(bool all) {  // one line in the diary. Not all: someone stopped halfway, so only the feeling goes in
  std::unique_ptr<char[]> l(new (std::nothrow) char[320]);
  if (!l) return false;
  const size_t n = diaryLine(clockNow(), millis() / 1000, app.settings.v4.tzMinutes, talkNow->feeling, all ? talkNow->why : "", all ? talkNow->more : "", l.get(), 320);
  written = true;
  return card::diary(l.get(), uint32_t(n));
}
static void endTalk() { if (!talkNow) return; if (diaryOn() && !written && talkNow->worth()) note(false); talkNow->fresh(); written = breathing = false; }

static void own(const char* text, Act act, int prop) {  // a step that isn't on the card
  talkNow->lines = talkNow->buttons = lineAt = 0;
  Talk::Line& l = talkNow->line[talkNow->lines++];
  snprintf(l.text, sizeof(l.text), "%s", text);
  l.act = uint8_t(act); l.prop = int8_t(prop);
  knobsStale = true;
}
static void reply(Icon i, const char* label, uint16_t next) {
  Talk::Button& b = talkNow->button[talkNow->buttons++];
  b.icon = uint8_t(i); b.next = next;
  snprintf(b.label, sizeof(b.label), "%s", label);
}
static bool step(uint16_t s) {
  const uint32_t r = esp_random();
  const bool on = diaryOn();
  if (!talkNow->go(s, age(), on, you(), r)) return false;
  // Only say that it is in the diary when it is.
  if (on && talkNow->write() && talkNow->worth() && !written && !note(true)) talkNow->go(s, age(), false, you(), r);
  lineAt = 0; knobsStale = true;
  return true;
}
static void topics() {
  char t[84];
  endTalk();
  snprintf(t, sizeof(t), "I'm all ears, %s. What shall we do?", you());
  own(t, Act::Idle, -1);
  reply(Icon::Heart, "How I feel", NextFeel); reply(Icon::Moon, "Calm", Talk::Breathe); reply(Icon::Smile, "Joke", Talk::Joke); reply(Icon::Shield, "Tip", NextTip);
}
static void follow(uint16_t next) {
  switch (next) {
    case Talk::Done: enter(Scr::Home); return;
    case NextStart: topics(); return;
    case NextFeel: {
      endTalk();
      if (app.settings.v27.diary == 1) askedToday();
      if (!mc::words::open()) { if (!step(mc::words::BasicStep)) topics(); return; }
      if (!step(rough ? mc::words::AgainStep : mc::words::FeelStep)) topics();
      return;
    }
    case Talk::Breathe: breathing = true; breathFrom = millis(); knobsStale = true; return;
    case Talk::Joke: {
      static uint32_t at = rnd(100);
      char b[160];
      const char* f[2];
      const int n = mc::words::count(Lines::Joke);
      if (!n || !mc::words::fields(Lines::Joke, int(at++ % uint32_t(n)), b, sizeof(b), f, 2)) { topics(); return; }
      own(f[0], Act::Think, -1);
      Talk::Line& l = talkNow->line[talkNow->lines++];
      snprintf(l.text, sizeof(l.text), "%s", f[1]); l.act = uint8_t(Act::Laugh); l.prop = -1;
      reply(Icon::Smile, "Another", Talk::Joke); reply(Icon::Back, "Back", NextStart);
      return;
    }
    case NextTip: {
      static uint32_t at = rnd(100);
      const int n = mc::words::count(Lines::Tip), grown = age() == Age::Adult ? mc::words::count(Lines::AdultTip) : 0;
      char b[84];
      const int i = int((at += 7) % uint32_t(std::max(1, n + grown)));
      mc::words::get(i < n ? Lines::Tip : Lines::AdultTip, i < n ? i : i - n, b, sizeof(b));
      own(b, Act::Idea, -1);
      reply(Icon::Shield, "Another", NextTip); reply(Icon::Back, "Back", NextStart);
      return;
    }
    case Talk::AgeChild: case Talk::AgeTeen: case Talk::AgeAdult:
      app.settings.v27.age = uint8_t(next == Talk::AgeChild ? Age::Child : next == Talk::AgeTeen ? Age::Teen : Age::Adult);
      store::saveSettings(app.settings);
      if (app.settings.v27.diary || !mc::words::open() || !step(mc::words::DiaryStep)) topics();
      return;
    case Talk::DiaryYes: case Talk::DiaryNo:
      app.settings.v27.diary = next == Talk::DiaryYes ? 1 : 2;
      store::saveSettings(app.settings);
      if (next == Talk::DiaryYes) follow(NextFeel); else topics();
      return;
    default: if (!step(next)) topics();
  }
}
static void beginTalk() {
  const From from = talkFrom;
  talkFrom = From::Start;
  if (!talkNow) talkNow.reset(new (std::nothrow) Talk);
  if (!talkNow) { scr = Scr::Home; return; }  // no room for it now
  library::again();
  if (pet.asleep()) pet.sleep(false);
  talkNow->fresh(); written = breathing = false;
  const auto& v = app.settings.v27;
  if (!v.age && step(mc::words::AgeStep)) return;
  if (!v.diary && mc::words::open() && step(mc::words::DiaryStep)) return;
  if (from == From::Feel) follow(NextFeel); else topics();
}
void about() { talkFrom = From::About; enter(Scr::Talk); }

static void talkTap(int hit) {  // -1: somewhere beside the buttons
  if (breathing) { if (hit == 0) { breathing = false; topics(); } return; }
  const bool more = lineAt + 1 < talkNow->lines;
  if (hit == (more ? 1 : talkNow->buttons)) { follow(Talk::Done); return; }
  if (more) { lineAt++; knobsStale = true; return; }  // a tap anywhere turns the page
  if (hit < 0) return;
  voice(sound::Tune::Tick);
  stroke();
  const uint16_t next = talkNow->choose(hit);
  if (next == Talk::Done || next < NextFeel) {
    static const char* const hard[] = {"Sad", "Angry", "Worried"};
    if (talkNow->feeling[0]) { rough = talkNow->secret(); for (const char* h : hard) rough = rough || !strcmp(h, talkNow->feeling); }
  }
  follow(next);
}
static void talk(uint32_t now, Look& l, Words& w) {
  if (!breathing) {
    const Talk::Line& t = talkNow->line[lineAt];
    l.act = Act(t.act); l.front = t.prop;
    snprintf(w.say, sizeof(w.say), "%s", t.text);
    return;
  }
  // In for four seconds, hold for two, out for six, five times: a minute.
  const uint32_t gone = now - breathFrom, in = gone % 12000, turn = gone / 12000;
  touchedAt = now;
  if (turn >= 5) {
    breathing = false;
    stroke();
    own("Well done. I feel calmer too.", Act::Happy, int(Fx::Sparkle));
    voice(sound::Tune::Purr);
    reply(Icon::Moon, "Again", Talk::Breathe); reply(Icon::Message, "Talk", NextStart); reply(Icon::Check, "Done", Talk::Done);
    l.act = Act::Happy;
    return;
  }
  l.act = in < 6000 ? Act::Idle : Act::Happy;
  w.top = Top::Caption; w.hue = 0x5AB4FFu;
  snprintf(w.head, sizeof(w.head), "%s", in < 4000 ? "Breathe in..." : in < 6000 ? "Hold it..." : "And slowly out...");
  snprintf(w.line, sizeof(w.line), "Breath %u of 5", unsigned(turn + 1));
  w.percent = int8_t((in < 4000 ? in / 400 : in < 6000 ? 10 : (12000 - in) / 600) * 10);
}

// ---- the screens ----

static int options() {
  switch (scr) {
    case Scr::Food: return cast::kFoods;
    case Scr::Toys: return cast::kToys;
    case Scr::Cats: return cast::kCoats;
    case Scr::Fits: return cast::kFits + CAT_DOG(0, cast::kCollars);  // see fitAt
    case Scr::Themes: return cast::kThemes + 1;  // 0 is the season's own
    case Scr::Names: return kNameCount;
    case Scr::Dex: return cast::kFoes;
    default: return 0;
  }
}
// What the outfit chooser shows: 0 is "match the theme" and 1 no outfit, so the bare one is not shown. Dogs see their collars next.
static constexpr int kMore = CAT_DOG(0, cast::kCollars);
static int fitAt(int i) { return i < 2 ? i : i < 2 + kMore ? cast::kCollarAt + i - 2 : i - kMore; }
static int placeOf(int fit) { return fit < 2 ? fit : isCollar(fit) ? fit - cast::kCollarAt + 2 : fit + kMore; }
static const char* fitName(int i) {
  static char t[24];
  const int f = fitAt(i);
  if (!isCollar(f)) return cast::kFit[f];
  snprintf(t, sizeof(t), "%s collar", cast::kCollar[f - cast::kCollarAt].name);
  return t;
}
static bool wearable(int i) { const int f = fitAt(i); return i <= 1 || (fitsStage(f, pet.stage()) && player::hasFit(f)); }  // its own size, and on the card
// Where the outfit on show stands among those it can wear.
static int wardrobe(int upTo) { int n = 0; for (int i = 0; i <= upTo && i < cast::kFits + kMore; i++) n += wearable(i); return n; }

void enter(Scr s) {
  if (training >= 0 && s != Scr::Train) training = -1;
  if (scr == Scr::Friends && s != Scr::Friends) friends::leave();
  Scr before = scr;
  if (before == Scr::Talk) { endTalk(); if (s != Scr::Talk) talkNow.reset(); }
  scr = s;
  enteredAt = touchedAt = millis();
  knobsStale = true;
  saidUntil = 0;
  clearShow();
  choice = 0;
  if (s == Scr::Cats) choice = pet.coat();
  if (s == Scr::Fits) choice = (pet.fit() < cast::kFits || isCollar(pet.fit())) && wearable(placeOf(pet.fit())) ? placeOf(pet.fit()) : 0;
  if (s == Scr::Themes) choice = pet.theme() < cast::kThemes ? pet.theme() + 1 : 0;
  if (s == Scr::Names) choice = pet.nameIndex();
  if (s == Scr::Food && pet.tasted(pet.favourite())) choice = pet.favourite();
  if (s == Scr::Care && before == Scr::Home) present();
  if (s == Scr::Talk) beginTalk();
  if (s == Scr::Friends) friends::enter();
  if (s >= Scr::Duel && s <= Scr::Boxes) startGame();
  if (before == Scr::Themes) paint();
}
Scr at() { return scr; }

void paint() { themeNow = scr == Scr::Themes ? themeFor(choice ? choice - 1 : Pet::kAuto) : placeNow(); ui::paint(cast::kTheme[themeNow].colour); }

struct Panel { const char* head; Icon icon; ui::Knob k[7]; int n; };
static void knobs(Panel& p) {
  auto put = [&](Icon i, const char* l, bool hot = false, bool off = false) { p.k[p.n].icon = i; p.k[p.n].label = l; p.k[p.n].hot = hot; p.k[p.n].off = off; p.k[p.n].tall = false; p.n++; };
  p.n = 0;
  switch (scr) {
    case Scr::Care: {
      p.head = "Care"; p.icon = Icon::Heart;
      Feeling f = pet.feeling();
      put(Icon::Food, "Food", f == Feeling::Hungry || (f == Feeling::Cross && pet.need(Need::Food) < 5)); put(Icon::Shower, "Wash", f == Feeling::Dirty || (f == Feeling::Cross && pet.need(Need::Clean) < 5));
      put(Icon::Paw, "Play", f == Feeling::Lonely || f == Feeling::Upset); put(pet.asleep() ? Icon::Sun : Icon::Moon, pet.asleep() ? "Wake" : "Sleep", f == Feeling::Tired);
      put(Icon::Syringe, "Heal", pet.ill(), !pet.ill()); put(Icon::Shirt, "Style"); put(Icon::Close, "Close");
      break;
    }
    case Scr::Style: p.head = "Style"; p.icon = Icon::Sparkles; put(CAT_DOG(Icon::Cat, Icon::Paw), CAT_DOG("Cat", "Breed")); put(Icon::Shirt, "Outfit"); put(Icon::Palette, "Theme"); put(Icon::Name, "Name"); put(Icon::Back, "Back"); break;
    case Scr::Food: case Scr::Toys: case Scr::Cats: case Scr::Fits: case Scr::Themes: case Scr::Names: case Scr::Dex: {
      static const char* const heads[] = {"Food", "Toys", "", CAT_DOG("Cats", "Breeds"), "Outfits", "Themes", "Names"};
      p.head = scr == Scr::Dex ? "Foes" : heads[int(scr) - int(Scr::Food)];
      p.icon = scr == Scr::Food ? Icon::Food : scr == Scr::Toys ? Icon::Paw : scr == Scr::Cats ? CAT_DOG(Icon::Cat, Icon::Paw) : scr == Scr::Fits ? Icon::Shirt : scr == Scr::Themes ? Icon::Palette : scr == Scr::Names ? Icon::Name : Icon::Bug;
      if (scr != Scr::Dex) put(Icon::Check, scr == Scr::Food ? "Feed" : scr == Scr::Toys ? "Play" : "Use it", true);
      put(Icon::Next, "Next"); put(Icon::Back, "Prev");
      if (options() > 12) put(Icon::Dice, "Random");
      put(Icon::Close, "Back");
      break;
    }
    case Scr::Train: p.head = "Training"; p.icon = Icon::Timer; put(Icon::Wifi, "WiFi", training == 0, training == 1); put(Icon::Bluetooth, "Blue", training == 1, training == 0); put(Icon::Back, "Back"); break;
    case Scr::Duel: p.head = "Battle"; p.icon = Icon::Swords; put(Icon::Wall, "Wall"); put(Icon::Bug, "Bug"); put(Icon::Trick, "Trick"); put(Icon::Close, "Stop"); break;
    case Scr::Copy: p.head = "Copy me"; p.icon = Icon::Music; put(Icon::Hand, "Wave"); put(Icon::Smile, "Smile"); put(Icon::Music, "Dance"); put(Icon::Star, "Cheer"); put(Icon::Close, "Stop"); break;
    case Scr::Pounce: p.head = "Pounce"; p.icon = Icon::Paw; put(Icon::Close, "Stop"); break;
    case Scr::Boxes: p.head = "Boxes"; p.icon = Icon::Gift; put(Icon::Gift, "Left"); put(Icon::Gift, "Middle"); put(Icon::Gift, "Right"); put(Icon::Close, "Stop"); break;
    case Scr::Talk:
      p.head = "Talk"; p.icon = Icon::Message;
      if (breathing) { put(Icon::Close, "Stop"); break; }
      if (lineAt + 1 < talkNow->lines) put(Icon::Next, "Next", true); else for (int i = 0; i < talkNow->buttons; i++) put(Icon(talkNow->button[i].icon), talkNow->button[i].label);
      put(Icon::Close, "Close");
      break;
    case Scr::Friends: p.head = "Friends"; p.icon = Icon::Friends; p.n = friends::knobs(p.k); break;
    default: break;
  }
}

static bool talking() { return scr == Scr::Talk && !breathing; }
static bool caring() { return (scr >= Scr::Care && scr <= Scr::Names); }
static bool away_() { return busy() && beat[beatAt].look.place; }  // in the bath or at the doctor's: the whole picture, and no buttons
ui::Frame around() { return talking() ? ui::Frame::Talk : scr == Scr::Friends && !busy() ? ui::Frame::Den : !caring() || !player::ready() || away_() ? ui::Frame::None : scr == Scr::Care || scr == Scr::Style ? ui::Frame::Around : ui::Frame::Pick; }
void draw(bool full) {
  static Panel p;
  knobs(p);
  if (scr == Scr::Home) return;
  if (caring() && away_()) p.n = 0;
  ui::knobs(app.screen.gfx(), around() == ui::Frame::Around ? pet.name() : p.head, p.icon, p.k, p.n, full);
  if (around() != ui::Frame::None) wordsStale = true;
}

static void use() {
  char t[72];
  switch (scr) {
    case Scr::Food: feed(choice); return;
    case Scr::Toys: playWith(choice); return;
    case Scr::Cats: pet.dress(choice, pet.fit()); snprintf(t, sizeof(t), CAT_DOG("%s? Purr-fect.", "%s? Paw-some."), cast::kCoat[choice].name); break;
    case Scr::Fits: pet.dress(pet.coat(), choice ? fitAt(choice) : int(Pet::kAuto)); snprintf(t, sizeof(t), "%s", any((const char* const[]){"Looking good!", "It fits! It really fits!", "Do I look dangerous?"})); break;
    case Scr::Themes: pet.decorate(choice ? choice - 1 : int(Pet::kAuto)); paint(); snprintf(t, sizeof(t), "%s", cast::kTheme[themeNow].line); break;
    case Scr::Names: pet.rename(choice); snprintf(t, sizeof(t), "I'm %s! I like it.", pet.name()); break;
    default: return;
  }
  save();
  enter(Scr::Style);
  clearShow();
  Beat& b = add(Act::Cheer, 2600, 0, int(Fx::Stars)); static char keep[72]; memcpy(keep, t, sizeof(keep)); b.say = keep; b.tune = sound::Tune::Meow;
  play();
}

// Where on the cat a point is: across from -100 to 100, and up from its feet in percent of its height, not counting a hat.
// False beside it.
static bool within(int x, int y, int& rx, int& ry) {
  auto& g = app.screen.gfx();
  int l, t, w, h, px, py, crop, rows;
  bool small;
  if (!ui::homeHeroHit(g, x, y)) return false;
  if (!player::ready() || !player::bounds(player::Cat, l, t, w, h)) return true;  // no picture: a tap anywhere looks for the card
  ui::homePicture(g, px, py, crop, rows, small);
  x -= px; y -= py - crop;
  if (small) x = x * 3 / 2, y = y * 3 / 2;
  const int mid = l + w / 2, half = std::min(w / 2, 62) + 3;  // a clip can be wider than the cat, for a swinging tail
  rx = (x - mid) * 100 / half; static constexpr int kTall[] = {130, 160, 165, 180};
  ry = (t + h - y) * 100 / CAT_DOG(kTall[pet.stage() & 3], std::min(h, kTall[pet.stage() & 3]));  // a dog comes without its hat, and some are short
  return x >= mid - half && x < mid + half && y >= t - 4 && y < t + h + 6;
}
bool onCat(int x, int y) { int rx = 0, ry = 0; return within(x, y, rx, ry); }

static bool playMenu = false;
bool wantsPlay() { bool w = playMenu; playMenu = false; return w; }

bool tap(int x, int y) {
  uint32_t now = millis();
  touchedAt = now;
  if (scr == Scr::Pounce && waitTap && !busy()) {  // any tap counts, and it has to be quick
    int ms = int(now - gameUntil);
    waitTap = false;
    bool best = pet.pounced(ms);
    snprintf(gameText, sizeof(gameText), "%d.%02d seconds%s", ms / 1000, ms % 1000 / 10, best ? ", your best" : "");
    if (ms < 450) gameWon++;
    clearShow();
    Beat& b = add(Act::Play, 1800, 0, int(Fx::ToyMouse)); b.head = ms < 450 ? "Caught it!" : "Too slow!"; b.line = gameText; b.hue = ms < 450 ? 0x3DD68Cu : 0xFF6B5Eu; b.tune = ms < 450 ? sound::Tune::Happy : sound::Tune::Lose;
    play();
    gameStep++;
    gameUntil = now + 1800 + 1800 + rnd(3500);
    return true;
  }
  if (busy() && poking && scr == Scr::Care && onCat(x, y) && now - pokedAt > 250) { poke(x, y); return true; }
  if (busy()) { if (beatUntil && beat[beatAt].ms && int32_t(beatUntil - now) > 0) { beatUntil = now; beatAt = beats - 1; } return true; }
  if (scr == Scr::Home) return false;
  Panel p;
  knobs(p);
  int hit = ui::knobHit(app.screen.gfx(), p.n, x, y);
  if (scr == Scr::Friends) { friends::tap(hit); knobsStale = true; return true; }
  if (scr == Scr::Talk) { talkTap(hit); return true; }
  if (hit < 0) {
    if (scr == Scr::Care && around() == ui::Frame::None && ui::homeHeroHit(app.screen.gfx(), x, y) && !onCat(x, y)) { enter(Scr::Home); return true; }  // beside the cat
    if (scr == Scr::Care && onCat(x, y)) poke(x, y);
    return true;
  }
  bool last = hit == p.n - 1;
  voice(sound::Tune::Tick);
  switch (scr) {
    case Scr::Care:
      switch (hit) {
        case 0: enter(Scr::Food); break;
        case 1: wash(); break;
        case 2: playMenu = true; break;
        case 3: sleepNow(!pet.asleep()); break;
        case 4: heal(); break;
        case 5: enter(Scr::Style); break;
        default: enter(Scr::Home); break;
      }
      break;
    case Scr::Style: { static constexpr Scr to[] = {Scr::Cats, Scr::Fits, Scr::Themes, Scr::Names, Scr::Care}; enter(to[hit]); break; }
    case Scr::Food: case Scr::Toys: case Scr::Cats: case Scr::Fits: case Scr::Themes: case Scr::Names: case Scr::Dex: {
      if (last) { bool first = scr == Scr::Names && !pet.named(); if (first) pet.rename(pet.nameIndex()); playMenu = scr == Scr::Toys; enter(first || scr == Scr::Dex ? Scr::Home : scr == Scr::Food || scr == Scr::Toys ? Scr::Care : Scr::Style); break; }
      if (scr == Scr::Dex) hit++;
      if (!hit) { bool first = scr == Scr::Names && !pet.named(); use(); if (first) scr = Scr::Home, knobsStale = true; break; }
      int n = options();
      auto there = [&](int i) { return scr != Scr::Fits || wearable(i); };
      for (int k = 0; k < n; k++) { choice = hit == 1 ? (choice + 1) % n : hit == 2 ? (choice + n - 1) % n : int(rnd(uint32_t(n))); if (there(choice)) break; }
      if (scr == Scr::Themes) { paint(); knobsStale = true; }
      break;
    }
    case Scr::Train: if (last) enter(Scr::Home); else if (training < 0) { train(hit); knobsStale = true; } break;
    case Scr::Duel: if (last) enter(Scr::Home); else duelMove(Move(hit)); break;
    case Scr::Copy:
      if (last) { enter(Scr::Home); break; }
      if (!waitTap) break;
      {
        int r = copy.press(hit);
        clearShow();
        Beat& b = add(kDance[hit], r ? 700 : 900); b.tune = r ? sound::Tune::Tick : sound::Tune::Lose;
        play();
        if (!r) { waitTap = false; int n = copy.length() - 1; bool best = pet.copied(n); snprintf(gameText, sizeof(gameText), "%d moves in a row%s", n, best ? ", your best" : ""); finish(n >= 5, gameText); gameStep = -1; }
        else if (r == 2) { copy.more(); waitTap = false; gameStep = 0; gameAt = millis() + 1500; gameLine = "Right! One more now"; }
      }
      break;
    case Scr::Pounce: enter(Scr::Home); break;
    case Scr::Boxes:
      if (last) { enter(Scr::Home); break; }
      {
        bool won = hit == boxWith;
        clearShow();
        Beat& a = add(Act::Look, 1300, 0, int(Fx::Box)); a.head = "What's in it?"; a.tune = sound::Tune::Tick;
        static const char* const where[] = {"It was in the left one", "It was in the middle one", "It was in the right one"};
        Beat& b = add(won ? Act::Cheer : Act::Sad, 2600, won ? cast::set(cast::Set::BurstGold) : 0, won ? int(cast::toy(int(rnd(cast::kToys)))) : int(Fx::Puffs));
        b.head = won ? "You found the toy!" : "Empty!"; b.line = where[boxWith]; b.hue = won ? 0xF2AE45u : 0x5AB4FFu; b.tune = won ? sound::Tune::Win : sound::Tune::Lose;
        play();
        pet.result(won);
        boxWith = int(rnd(3));
      }
      break;
    default: break;
  }
  return true;
}

// Which picture and which words belong on the screen now.
static void compose(uint32_t now) {
  Words w;
  Look l;
  if (busy()) {
    if (!beatUntil) { beatUntil = (now + beat[0].ms) | 1; voice(beat[0].tune); }
    if (int32_t(now - beatUntil) >= 0) {
      if (++beatAt >= beats) { clearShow(); if (scr == Scr::Food || scr == Scr::Toys) scr = Scr::Care, choice = 0, knobsStale = true;  // on to the next thing
        if (scr == Scr::Copy && gameStep < 0) startGame(); }
      else { beatUntil = (now + beat[beatAt].ms) | 1; voice(beat[beatAt].tune); }
    }
  }
  if (busy()) {
    const Beat& b = beat[beatAt];
    l = b.look;
    if (b.head[0]) { w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "%s", b.head); snprintf(w.line, sizeof(w.line), "%s", b.line); w.hue = b.hue; if (l.sign >= int(Fx::SignFood) && l.sign <= int(Fx::SignRoom) && !l.signDx) { l.signDx = 10; l.signDy = 42; } }  // beside the head, clear of the words
    else if (scr == Scr::Care || scr == Scr::Food || scr == Scr::Toys) w.top = Top::Needs;
    if (b.say[0]) { snprintf(w.say, sizeof(w.say), "%s", b.say); if (w.top == Top::Needs) w.top = Top::None; w.low = w.top != Top::None; }
  } else switch (scr) {
    case Scr::Home:
      l = idleLook(now);
      if (saidUntil && int32_t(now - saidUntil) < 0) { snprintf(w.say, sizeof(w.say), "%s", said); l.sign = -1; }
      break;
    case Scr::Care: l = idleLook(now); l.sign = -1; w.top = Top::Needs; break;
    case Scr::Style: l.act = Act::Look; w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "%s", pet.name()); snprintf(w.line, sizeof(w.line), "%s, %s", cast::kCoat[coatNow()].name, Pet::stageName(pet.stage())); break;
    case Scr::Food: case Scr::Toys: {
      bool food = scr == Scr::Food;
      l.act = Act::Look; l.front = int8_t(food ? cast::food(choice) : cast::toy(choice));
      w.top = Top::Caption;
      snprintf(w.head, sizeof(w.head), "%s", food ? cast::kFood[choice] : cast::kToy[choice]);
      snprintf(w.line, sizeof(w.line), "%s", !food ? "Playing makes it happy" : !pet.tasted(choice) ? "Never tried this" : choice == pet.favourite() ? "The favourite!" : "Tasty");
      break;
    }
    case Scr::Cats: l.act = Act::Idle; w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "%s", cast::kCoat[choice].name); snprintf(w.line, sizeof(w.line), "%s, %d of %d", cast::kCoat[choice].about, choice + 1, cast::kCoats); break;
    case Scr::Fits: l.act = Act::Idle; w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "%s", choice ? fitName(choice) : "Match the theme"); snprintf(w.line, sizeof(w.line), "%d of %d", wardrobe(choice), wardrobe(1000)); break;
    case Scr::Themes: l.act = Act::Idle; w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "%s", choice ? cast::kTheme[choice - 1].name : "The season's own"); snprintf(w.line, sizeof(w.line), "%d of %d", choice + 1, options()); break;
    case Scr::Names: l.act = Act::Wave; w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "%s", petName(choice, CAT_DOG(false, true))); snprintf(w.line, sizeof(w.line), pet.named() ? "%d of %d" : "What is my name? %d of %d", choice + 1, kNameCount); break;
    case Scr::Train:
      w.top = Top::Caption;
      if (training >= 0) {
        uint32_t gone = now - trainFrom;
        l.act = training ? Act::Hunt : Act::Scan; l.front = int8_t(Fx::Waves);
        snprintf(w.head, sizeof(w.head), training ? "Sniffing Bluetooth" : "Listening to WiFi");
        snprintf(w.line, sizeof(w.line), "Heard %d so far", heardNow(training));
        w.percent = int8_t(gone >= trainMs ? 100 : gone * 100 / trainMs);
        if (gone >= trainMs) {
          int level = pet.level(training) + 1;
          bool up = pet.train(training);
          if (up) later(QLevel, training * 100 + level);
          clearShow();
          snprintf(lineText, sizeof(lineText), "%d %s heard", heardNow(training), training ? "gadgets" : "networks");
          Beat& b = add(Act::Cheer, 2600, 0, int(Fx::Stars)); b.head = "Scan done!"; b.line = lineText; b.hue = 0x3DD68Cu; b.tune = sound::Tune::Happy;
          play();
          training = -1; knobsStale = true;
        }
      } else {
        l.act = Act::Look;
        snprintf(w.head, sizeof(w.head), "WiFi %d, Bluetooth %d", pet.level(false), pet.level(true));
        snprintf(w.line, sizeof(w.line), "A scan takes %u and %u seconds", unsigned(pet.scanMs(false) / 1000), unsigned(pet.scanMs(true) / 1000));
      }
      break;
    case Scr::Dex: {
      bool met = pet.spotted(choice);
      l.act = met ? Act::Hunt : Act::Look; l.dx = -50; l.front = int8_t(met ? int(cast::foe(choice)) : int(Fx::SignQ)); if (!met) { l.dx = 0; l.front = int8_t(Fx::Qmarks); }
      w.top = Top::Caption;
      snprintf(w.head, sizeof(w.head), "%s", met ? cast::kFoe[choice] : "Not met yet"); snprintf(w.line, sizeof(w.line), "%d of %d", choice + 1, cast::kFoes);
      if (met) { snprintf(w.say, sizeof(w.say), "%s", foeLine(choice)); w.low = true; }
      break;
    }
    case Scr::Duel:
      if (duel.over()) { finish(duel.mine() > 0, cast::kFoe[foeNow]); if (duel.mine() > 0) pet.spot(foeNow); startGame(); break; }
      l.place = cast::set(cast::Set::Arena); l.act = Act::Idle; l.dx = -50; l.front = int8_t(cast::foe(foeNow));
      w.top = Top::Score; snprintf(w.head, sizeof(w.head), "%s", cast::kFoe[foeNow]); w.a = int8_t(duel.mine()); w.b = int8_t(duel.other()); snprintf(w.line, sizeof(w.line), "%s", kHint[int(duel.hint())]);
      break;
    case Scr::Copy: {
      w.top = Top::Caption;
      snprintf(w.head, sizeof(w.head), waitTap ? "Your turn" : gameStep ? "Watch..." : gameLine);
      snprintf(w.line, sizeof(w.line), "%d %s, best %d", copy.length(), copy.length() == 1 ? "move" : "moves", pet.bestCopy());
      l.act = Act::Idle;
      if (!waitTap && int32_t(now - gameAt) >= 0) {
        int step = int(now - gameAt) / 1100, part = int(now - gameAt) % 1100;
        gameStep = 1;
        if (step >= copy.length()) { waitTap = true; gameStep = 0; }
        else { if (part < 800) l.act = kDance[copy.move(step)]; if (lastTry != step + 1 && part < 200) { lastTry = step + 1; voice(sound::Tune::Tick); } }
      } else if (waitTap) lastTry = 0;
      break;
    }
    case Scr::Pounce:
      if (gameStep >= 3) { snprintf(gameText, sizeof(gameText), "Best ever: %d.%02d seconds", pet.bestMs() / 1000, pet.bestMs() % 1000 / 10); finish(gameWon >= 2, gameText); startGame(); gameUntil += 3400; break; }
      l.act = Act::Hunt;
      w.top = Top::Caption;
      if (int32_t(now - gameUntil) >= 0) {
        if (!waitTap) { waitTap = true; gameUntil = now; }
        l.act = Act::Alert; l.front = int8_t(Fx::ToyMouse);
        snprintf(w.head, sizeof(w.head), "NOW!"); w.hue = 0xFF6B5Eu; snprintf(w.line, sizeof(w.line), "Tap the screen!");
        if (now - gameUntil > 2500) { waitTap = false; gameStep++; gameUntil = now + 1500 + rnd(3500); }
      } else { snprintf(w.head, sizeof(w.head), "Wait for it..."); snprintf(w.line, sizeof(w.line), CAT_DOG("Mouse", "Bird") " %d of 3. Tap when it shows", gameStep + 1); }
      break;
    case Scr::Boxes: l.act = Act::Look; l.front = int8_t(Fx::Qmarks); w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "Pick a box"); snprintf(w.line, sizeof(w.line), "One of them hides a toy"); break;
    case Scr::Talk: talk(now, l, w); break;
    case Scr::Friends: break;
    default: break;
  }
  if (scr == Scr::Friends && !busy()) {
    friends::Scene f;
    friends::scene(now, f);
    looks = Look{};
    for (int i = 0; i < player::Slots; i++) player::set(i, f.part[i]);
    if (f.head[0]) { w.top = Top::Caption; snprintf(w.head, sizeof(w.head), "%s", f.head); snprintf(w.line, sizeof(w.line), "%s", f.line); w.hue = f.hue; w.percent = int8_t(f.percent); }
    if (f.say[0]) { snprintf(w.say, sizeof(w.say), "%s", f.say); w.low = f.head[0]; }
    if (f.stale) knobsStale = true;
  } else put(l);
  shade();
  words(w);
}

// ---- time ----

void begin() {
  store::loadPet(pet);
  if (pet.fresh()) pet.hatch(esp_random());
  paint();
}
void save() { store::savePet(pet); savedAt = millis(); }

void away() { shown = false; if (scr == Scr::Copy || scr == Scr::Pounce) gameAt = gameUntil = millis() + 1500, waitTap = false; }

void tick(uint32_t now) {
  static uint32_t nextTick = 0, points = 0;
  static bool counted = false;
  if (int32_t(now - nextTick) < 0) return;
  nextTick = now + 1000;
  pet.tick(now, clockNow(), app.settings.v4.quiet && inHours(hour(), app.settings.v4.quietFrom, app.settings.v4.quietTo));
  // It grows from what is found and learned, as the heroes did.
  uint32_t p = app.team.points();
  if (counted && p > points) pet.gain(int(std::min<uint32_t>(p - points, 20)));
  points = p; counted = true;
  sound::young(pet.stage() == 0);
  if (pet.grew()) later(QGrew, pet.stage());
  if (int m = pet.justFinished(); m >= 0) later(QMission, m);
  if (int32_t(now - savedAt) > 120000 && pet.changed()) save();
  static bool guards = true, warns = false;
  if (guards != pet.guarding()) { guards = !guards; later(guards ? QBack : QCross, 0); }
  if (warns != pet.warned()) { warns = !warns; if (warns) later(QWarn, 0); }
  static int theme = -1;
  int want = placeNow();
  if (theme != want && scr != Scr::Themes) { theme = want; paint(); knobsStale = true; }
}

void frame(uint32_t now) {
  if (!shown) {
    shown = true;
    wordsStale = true;
    if (!pet.named() && scr == Scr::Home && app.settings.setupDone) {  // the very first time
      enter(Scr::Names);
      Beat& a = add(Act::Idle, 4500, 0, int(Fx::Box)); a.head = CAT_DOG("Someone left a box", "Someone left a kennel"); a.line = CAT_DOG("It's purring...", "It's wagging..."); a.tune = sound::Tune::Meow;
      Beat& b = add(Act::Wave, 3500, 0, int(Fx::Hearts)); b.head = "Hello!"; b.line = "I'm your new sentry"; b.tune = sound::Tune::Happy;
      play();
    }
    talkAt = std::max(talkAt, now + 6000);
  }
  // Once, for a board that was set up before the cat could ask: who am I talking to, and shall I keep a diary?
  if (auto& v = app.settings.v27; !v.asked && (!v.age || !v.diary) && scr == Scr::Home && !busy() && pet.named() && !pet.asleep() && app.settings.setupDone && now > 20000 && mc::words::open()) { v.asked = 1; store::saveSettings(app.settings); about(); }
  if (scr != Scr::Home && scr != Scr::Friends && training < 0 && int32_t(now - touchedAt) > (scr >= Scr::Duel ? 180000 : 90000)) { if (scr == Scr::Names && !pet.named()) pet.rename(pet.nameIndex()); enter(Scr::Home); }
  if (scr == Scr::Home || scr == Scr::Train) startWaiting();
  if (scr == Scr::Home && !busy()) wishes(now); else wish = -1;
  if (scr == Scr::Home && !busy() && int32_t(now - talkAt) >= 0) { chat(); talkAt = now + 150000 + rnd(200000); }
  compose(now);
}
bool stale() { bool s = knobsStale; knobsStale = false; return s; }

// ---- things that happened ----

int foeOf(Threat t) {
  switch (t) {
    case Threat::EvilTwin: case Threat::ClonedAp: case Threat::Karma: case Threat::FakeHotspot: case Threat::RogueDhcp: return 1;
    case Threat::FakeKeyboard: return 2;
    case Threat::Deauth: case Threat::DeauthNearby: return 3;
    case Threat::Skimmer: return 4;
    case Threat::Camera: return 5;
    case Threat::BleSpam: case Threat::BeaconFlood: case Threat::AuthFlood: case Threat::DhcpStarve: return 6;
    case Threat::Tracker: return 7;
    case Threat::PortScan: case Threat::NetSweep: return 8;
    case Threat::Pwnagotchi: case Threat::WifiTheft: return 9;
    case Threat::ArpSpoof: case Threat::NamePoison: case Threat::HackGadget: case Threat::Flipper: return 0;
    default: return -1;
  }
}
const char* foeLine(int i) {
  static const char* const l[] = {"Hides in gadgets and pokes at your network.", "Copies a hotspot's name to trick you in.", "Pretends to be a keyboard and types by itself.", "Cuts your WiFi, again and again.", "Sits in cash machines and copies cards.",
                                  "Films without asking.", "Floods phones with fake pop-ups.", "Tells someone where you go.", "Tries every door of your network.", "Collects WiFi handshakes to crack at home."};
  return l[i % cast::kFoes];
}
void fought(Threat t) {
  int f = foeOf(t);
  if (f < 0) return;
  static Fights fights;
  bool fresh = pet.spot(f);
  if (fights.begin(f, millis())) { later(QFight, f, fresh); pet.fought(clockNow()); }
  else if (fresh) say("Another new one for my list of foes!");
}
void found(int kind, int) {
  static uint32_t last[5] = {0};
  static constexpr int8_t foe[] = {7, 5, 0, 4, 0};
  if (kind < 0 || kind > 4) return;
  if (pet.spot(foe[kind])) later(QFoe, foe[kind]);
  if (last[kind] && millis() - last[kind] < 1800000) return;  // twice an hour at most
  last[kind] = millis() | 1;
  later(QFound, kind);
}
void offline(bool lost) { say(lost ? "I can't hear our WiFi. I'll guard without it." : "We're back on the WiFi!", 7000); }
// Finding something teaches it more than a game does, but the same thing only once.
void caught(const Mac& m) {
  static uint32_t last[8];
  static int at = 0;
  const uint32_t id = fnv1a(m.b, 6) | 1;
  for (uint32_t l : last) if (l == id) return;
  last[at] = id; at = (at + 1) % 8;
  pet.gain(6);
}
void did(Mission m) { pet.did(m); }
void friendMet(uint32_t id, int name, bool dog) { if (pet.meet(id)) later(QFriend, name, dog); }

}  // namespace yoru
