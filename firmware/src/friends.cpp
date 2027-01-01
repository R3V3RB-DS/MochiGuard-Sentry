#include "friends.h"

#include <Arduino.h>
#include <esp_random.h>

#include "app.h"
#include "around.h"
#include "core/art.h"
#include "core/ble_detect.h"
#include "core/fun.h"
#include "core/names.h"
#include "core/pals.h"
#include "core/playdate.h"
#include "radio.h"
#include "sound.h"
#include "yoru.h"

namespace friends {

using namespace mc;
using cast::Act;
using cast::Fx;
using type::Icon;
using Ask = PlayDate::Ask;
using State = PlayDate::State;

static PlayDate date;
static uint32_t lastSay = 0;
enum class Menu : uint8_t { Den, Say, Games, Pals, Sure };
static Menu menu = Menu::Den;
static int sayPage = 0;
static uint8_t moodsSeen[PlayDate::kFriends];
static uint16_t moodsOf[PlayDate::kFriends];
static struct { uint32_t until = 0; uint16_t who = 0; uint8_t mood = 0; } talk[4];   // the last one is mine
static bool wantBugs = false, bugsRun = false;
static uint32_t knobsWere = 0;
static State before = State::None;
static uint16_t raceHash = 0;
static uint16_t agreed = 0;      // the pop-up about this one was answered with yes, so there is no need to ask again
static uint32_t probeAt = 0;
static bool guestsAsked = false, guestsThere = false;  // guests.pak, looked for when the den opens

struct Line { const char* text; Act act; int8_t fx; Icon icon; const char* label; };
static constexpr Line kLines[] = {
  {"Hello!", Act::Wave, -1, Icon::Hand, "Hello"}, {"I love it here!", Act::Happy, int8_t(Fx::Hearts), Icon::Heart, "Love"}, {"Ha ha ha!", Act::Cheer, -1, Icon::Smile, "Haha"}, {"Dance with me!", Act::Dance, int8_t(Fx::Notes), Icon::Music, "Dance"},
  {"Well played!", Act::Cheer, int8_t(Fx::Stars), Icon::Thumb, "Nice!"}, {"Oh no...", Act::Sad, -1, Icon::Moon, "Oh no"}, {"Grrr!", Act::Angry, -1, Icon::Bug, "Grr"}, {"I'm hungry. Snacks?", Act::Sad, int8_t(Fx::Sweat), Icon::Food, "Snack"},
  {"So sleepy...", Act::Yawn, -1, Icon::Timer, "Yawn"}, {"Shall we play?", Act::Look, int8_t(Fx::Qmarks), Icon::Game, "Play?"}, {"Again! Again!", Act::Cheer, int8_t(Fx::Confetti), Icon::Rotate, "Again"}, {"Bye bye!", Act::Wave, int8_t(Fx::Hearts), Icon::Paw, "Bye"}};
static constexpr int kLineCount = int(sizeof(kLines) / sizeof(kLines[0]));

static const char* nameOf(uint8_t n, uint8_t kind) { return n < kNameCount ? petName(n, kind == PlayDate::kDog) : "Another Sentry"; }
// Two cats with the same name get a small number.
static void nameOf(const Buddy& b, char* out, size_t cap) {
  if (b.name == PlayDate::kNameless) { snprintf(out, cap, "%s", nameOf(b.name, b.kind)); return; }
  int same = b.name == uint8_t(yoru::pet.nameIndex()) && b.kind == PlayDate::kMine;
  for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* o = date.mate(i); o && o->id != b.id && o->name == b.name && o->kind == b.kind && o->id < b.id) same++;
  if (same) snprintf(out, cap, "%s %d", nameOf(b.name, b.kind), same + 1); else snprintf(out, cap, "%s", nameOf(b.name, b.kind));
}
static void nameOf(uint16_t id, char* out, size_t cap) {
  if (id == date.me().id) { snprintf(out, cap, "%s", yoru::pet.name()); return; }
  const Buddy* b = date.find(id);
  if (b) nameOf(*b, out, cap); else snprintf(out, cap, "Someone");
}

// Who it is on the air is a number for one visit, or for a quarter of an hour while the den is closed. So nobody can follow a Sentry by it.
static uint16_t visit = 0;
static uint32_t visitAt = 0;
static void newVisit() { visit = uint16_t(std::max<uint32_t>(1, esp_random() & 0xFFFF)); visitAt = millis(); bt::shout(nullptr, false); lastSay = visitAt; }
static void showMe() { const Pet& c = yoru::pet; date.setMe(visit, uint8_t(c.nameIndex()), uint8_t(c.coat()), uint8_t(yoru::wears()), uint8_t(c.stage()), PlayDate::kMine); }

// The list of those it has been together with.
static Pals pals;
static uint32_t palHere[PlayDate::kFriends];   // whose code was noted this time
static struct { uint32_t code = 0, at = 0; } lastPal;
static int palAt = 0;
static bool here(uint32_t code) { for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* b = date.mate(i); b && b->code == code) return true; return false; }
static bool allFriends() { for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* b = date.mate(i)) { const Pal* p = pals.find(b->code); if (!p || !p->friends) return false; } return true; }
static void note(int i, const Buddy& b, uint32_t now) {
  if (!b.code || palHere[i] == b.code) return;
  palHere[i] = b.code;
  Pal p;
  p.code = b.code; p.name = b.name; p.coat = b.coat; p.fit = b.fit; p.stage = b.stage; p.kind = b.kind;
  const time_t t = time(nullptr);
  const bool again = lastPal.code == b.code && now - lastPal.at < 600000;  // it was only gone for a moment
  if (pals.meet(p, t > 1700000000 ? uint16_t(t / 86400) : 0, again)) store::savePals(pals);
  lastPal = {b.code, now};
  yoru::friendMet(b.code, b.name, b.kind == PlayDate::kDog);
}

void begin() { store::loadPals(pals); if (!pals.mine()) { pals.setMine(esp_random()); store::savePals(pals); } date.setCode(pals.mine()); }
bool near() { for (int i = 0; i < PlayDate::kBuddies; i++) if (date.buddy(i)) return true; return false; }

bool heard(const bt::Seen& s, uint32_t now) {
  if (s.classic || s.len != 31 || s.data[1] != 0xFF || s.data[2] != 0xFF || s.data[3] != 0xFF || s.data[4] != 'M' || s.data[5] != 'S') return false;
  return date.hear(s.data + 4, size_t(s.len) - 4, s.rssi, now);
}

void enter() {
  if (!visit) newVisit();
  showMe();
  if (!date.isOpen()) date.open(millis());
  menu = Menu::Den;
  guestsAsked = false;
  bt::focus(true);
}
static void remember(uint16_t id);
void leave() {
  agreed = 0;
  for (int i = 0; i < PlayDate::kFriends; i++) { if (const Buddy* b = date.mate(i)) remember(b->id); palHere[i] = 0; }  // so it doesn't ask right after a goodbye
  date.close();
  newVisit();
  radio::allowBackgroundScan(true); bt::focus(false);
}

// ---- racing to a signal ----

static uint16_t hashOf(const Mac& m) { return uint16_t(fnv1a(m.b, 6) >> 7 | 1); }
static bool raceTarget(uint16_t hash, around::Item& out) {
  struct Find { uint16_t h; around::Item* o; bool ok; } f = {hash, &out, false};
  around::each([](const around::Item& i, void* v) { Find& q = *static_cast<Find*>(v); if (!q.ok && i.rssi && i.source != Source::Lan && hashOf(i.mac) == q.h) { *q.o = i; q.ok = true; } }, &f, true);
  return f.ok;
}
// Something to run to: not right here, not too far, and it has been there for a while.
static uint16_t pickTarget(bool wifi) {
  struct Best { bool wifi; int score; uint16_t hash; } b = {wifi, -1000, 0};
  around::each([](const around::Item& i, void* v) {
    Best& q = *static_cast<Best*>(v);
    if (!i.rssi || (i.source == Source::Wifi) != q.wifi || i.source == Source::Lan || i.ago > 30000) return;
    int score = -abs(i.rssi + 72) + (i.minutes > 5 ? 8 : 0) + int(esp_random() % 6);
    if (score > q.score) { q.score = score; q.hash = hashOf(i.mac); }
  }, &b, true);
  return b.hash;
}
static int nearness(int rssi) { return std::max(2, std::min(100, (rssi + 95) * 100 / 55)); }

// ---- time ----

void tick(uint32_t now) {
  const auto& set = app.settings;
  bool shows = app.btOk && set.setupDone && !set.v18.hidden && !yoru::pet.fresh();
  if (!date.isOpen()) { if (!visit || (now - visitAt > 900000 && now - visitAt < 0x80000000u && !agreed)) newVisit(); showMe(); }
  static uint32_t next = 0;
  if (int32_t(now - next) < 0) return;
  next = now + 100;
  date.tick(now, esp_random());
  if (uint16_t who; agreed && (date.ask(who) == Ask::Play || date.ask(who) == Ask::Join) && who == agreed) { date.answer(true, now); agreed = 0; }
  if (now - lastSay > (date.isOpen() ? 100u : 2000u)) {
    lastSay = now;
    uint8_t b[PlayDate::kBytes];
    date.say(b);
    bt::shout(shows ? b : nullptr, date.isOpen());
  }
  for (int i = 0; i < PlayDate::kFriends; i++) {
    const Buddy* m = date.mate(i);
    if (!m) { moodsOf[i] = 0; palHere[i] = 0; continue; }
    note(i, *m, now);
    if (moodsOf[i] != m->id) { moodsOf[i] = m->id; moodsSeen[i] = m->moods; }
    if (moodsSeen[i] != m->moods) { moodsSeen[i] = m->moods; talk[i] = {now + 4500, m->id, m->mood}; }
  }
  State s = date.state();
  if (s != before) {
    if (s == State::On && date.game() == Date::BugHunt) { wantBugs = true; bugsRun = true; }
    if (s == State::On && date.game() == Date::Race) { raceHash = date.target(); probeAt = 0; }
    if (s == State::Over) { bool won = date.winner() == date.me().id; yoru::pet.result(won); for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* b = date.mate(i)) pals.played(b->code); store::savePals(pals); }
    before = s;
  }
  // The race and hide and seek: how close is it now?
  if (s == State::On && date.game() == Date::Race && date.since(now) > PlayDate::kTossMs) {
    static int hits = 0;
    around::Item it;
    if (raceTarget(raceHash, it)) {
      if (it.source == Source::Wifi && int32_t(now - probeAt) >= 0 && !radio::scanning() && it.channel != radio::channel()) { probeAt = now + 700; radio::scanChannel(it.channel, it.mac); }
      if (it.ago < 1500 && it.rssi > -47) { if (++hits >= 3) date.reached(now); } else hits = 0;
    }
  }
  if (s == State::On && date.hider() && date.since(now) > PlayDate::kTossMs + PlayDate::kHideMs) {  // a meow or a bark now and then, to give a hint
    static uint32_t pip = 0;
    if (int32_t(now - pip) >= 0) { pip = now + 15000 + esp_random() % 15000; if (app.settings.v4.sound && app.settings.v18.cat) sound::play(sound::Tune::Meow, app.settings.v4.loud); }
  }
  if (s == State::On && date.game() == Date::Hide && !date.hider() && date.since(now) > PlayDate::kTossMs + PlayDate::kHideMs) {
    static int hits = 0;
    const Buddy* h = date.find(date.target());
    if (h && now - h->heard < 700 && h->rssi > -40) { if (++hits >= 4) date.reached(now); } else hits = 0;
  }
}

bool bugHunt(uint32_t& seed) { if (!wantBugs) return false; wantBugs = false; seed = date.seed(); return true; }
void bugScore(int p) { date.finished(p); bugsRun = false; }

static const char* animal(const Buddy* b) { return !b ? PET : b->kind == PlayDate::kCat ? "cat" : b->kind == PlayDate::kDog ? "dog" : "pet"; }
const char* asks() {
  static char t[84];
  uint16_t who;
  char n[24];
  Ask a = date.ask(who);
  if (a == Ask::None) return nullptr;
  nameOf(who, n, sizeof(n));
  const Buddy* b = date.find(who);
  static const char* const games[] = {"", "a battle", "a bug hunt", "a signal race", "hide and seek"};
  switch (a) {
    case Ask::Join: if (date.friends()) { snprintf(t, sizeof(t), "%s wants to join us. Is that OK?", n); break; } [[fallthrough]];
    case Ask::Play: snprintf(t, sizeof(t), "%s %s is nearby! Do you want a play date?", b && b->kind != PlayDate::kMine ? "A" : "Another", animal(b)); break;
    case Ask::Swap: snprintf(t, sizeof(t), "%s would like a turn. Shall we swap?", n); break;
    default: snprintf(t, sizeof(t), "%s wants to play %s. You too?", n, b && uint8_t(b->game) < 5 ? games[uint8_t(b->game)] : "a game"); break;
  }
  return t;
}

static struct { uint16_t id; uint32_t at; } told[6];
static uint16_t inviting = 0;
static uint32_t refusedAt = 0;   // after a no there is peace for ten minutes, whoever turns up
static uint32_t companyAt = 0;   // when one that was asked about was last heard
static bool askedAlready(uint16_t id) { for (auto& t : told) if (t.id == id && t.at && millis() - t.at < 10800000u) return true; return false; }
const char* invite() {
  static char t[64];
  if (date.isOpen() || app.settings.v18.hidden || !app.settings.setupDone || yoru::pet.asleep() || (refusedAt && millis() - refusedAt < 600000)) return nullptr;
  uint16_t who;
  if (date.ask(who) != Ask::None && !askedAlready(who)) { inviting = 0; return asks(); }
  for (int i = 0; i < PlayDate::kBuddies; i++) {
    const Buddy* b = date.buddy(i);
    if (!b || millis() - b->heard > 5000) continue;
    if (askedAlready(b->id)) { companyAt = std::max<uint32_t>(1, millis()); continue; }
    // One with its den closed takes a new number now and then. It is the same one as a moment ago.
    if (!b->open && companyAt && millis() - companyAt < 60000) { remember(b->id); continue; }
    snprintf(t, sizeof(t), "%s %s is nearby! Do you want a play date?", b && b->kind != PlayDate::kMine ? "A" : "Another", animal(b));
    inviting = b->id;
    return t;
  }
  return nullptr;
}
static void remember(uint16_t id) {
  int old = 0;
  for (int i = 0; i < 6; i++) { if (told[i].id == id) { old = i; break; } if (int32_t(told[i].at - told[old].at) < 0) old = i; }
  told[old] = {id, std::max<uint32_t>(1, millis())};
}
void invited(bool yes) {
  uint16_t who;
  Ask a = date.ask(who);
  if (!inviting && a != Ask::None) { inviting = who; date.answer(yes, millis()); }
  remember(inviting);
  agreed = yes ? inviting : 0;
  refusedAt = yes ? 0 : std::max<uint32_t>(1, millis());
  inviting = 0;
}

// ---- buttons ----

static const Buddy* fullDen() {
  if (date.friends()) return nullptr;
  for (int i = 0; i < PlayDate::kBuddies; i++) if (const Buddy* b = date.buddy(i); b && b->open && b->full) return b;
  return nullptr;
}

int knobs(ui::Knob* k) {
  int n = 0;
  auto put = [&](Icon i, const char* l, bool hot = false, bool off = false) { k[n].icon = i; k[n].label = l; k[n].hot = hot; k[n].off = off; k[n].tall = false; n++; };
  if (asks()) { put(Icon::Check, "Yes", true); put(Icon::Close, "No"); return n; }
  State s = date.state();
  if (s != State::None) {
    if (s == State::On && date.game() == Date::Battle && !date.showing()) { bool m = date.moved(); put(Icon::Wall, "Wall", false, m); put(Icon::Bug, "Bug", false, m); put(Icon::Trick, "Trick", false, m); }
    put(Icon::Close, "Stop");
    return n;
  }
  switch (menu) {
    case Menu::Say:
      for (int i = 0; i < 4; i++) put(kLines[sayPage * 4 + i].icon, kLines[sayPage * 4 + i].label);
      put(Icon::Next, "More"); put(Icon::Back, "Back");
      return n;
    case Menu::Games: put(Icon::Swords, "Battle"); put(Icon::Bug, "Bugs"); put(Icon::Bluetooth, "Blue race"); put(Icon::Wifi, "WiFi race"); put(Icon::Eye, "Hide"); put(Icon::Back, "Back"); return n;
    case Menu::Pals:
      if (const Pal* p = pals.at(palAt)) {
        if (pals.size() > 1) { put(Icon::Back, "Prev"); put(Icon::Next, "Next"); }
        if (!p->friends) put(Icon::Heart, "Add friend", true);
        put(Icon::Bin, "Remove");
      }
      put(Icon::Close, "Back");
      return n;
    case Menu::Sure: put(Icon::Check, "Yes"); put(Icon::Close, "No"); return n;
    default: break;
  }
  bool some = date.friends() > 0;
  if (some) { put(Icon::Message, "Talk"); put(Icon::Game, "Play", true); if (allFriends()) put(Icon::Friends, "Friends"); else put(Icon::Heart, "Add friend"); put(Icon::Hand, "Bye"); return n; }  // Hide me is on the page before
  if (fullDen()) put(Icon::Friends, "Swap?", true);
  put(Icon::Heart, "My friends");
  put(app.settings.v18.hidden ? Icon::Eye : Icon::Mute, app.settings.v18.hidden ? "Show me" : "Hide me");
  put(Icon::Back, "Back");
  return n;
}

static void propose(Date g, uint16_t target = 0) {
  if ((g == Date::Race) && !target) { yoru::say("I hear nothing good to race to.", 3000); return; }
  date.propose(g, millis(), esp_random(), target);
}

static struct { uint32_t until = 0; bool yes = false; } added;
void tap(int hit) {
  if (hit < 0) return;
  uint32_t now = millis();
  if (asks()) {
    uint16_t who;
    Ask a = date.ask(who);
    date.answer(hit == 0, now);
    if (a == Ask::Swap && hit == 0) yoru::enter(yoru::Scr::Home);
    return;
  }
  State s = date.state();
  if (s != State::None) {
    bool battle = s == State::On && date.game() == Date::Battle && !date.showing();
    if (battle && hit < 3) date.move(hit); else date.stopGame();
    return;
  }
  if (menu == Menu::Say) {
    if (hit == 4) sayPage = (sayPage + 1) % (kLineCount / 4);
    else if (hit == 5) menu = Menu::Den;
    else {
      int m = sayPage * 4 + hit;
      date.mood(uint8_t(m)); talk[3] = {now + 4500, date.me().id, uint8_t(m)};
      if (kLines[m].icon == Icon::Game) menu = Menu::Games;  // whoever asks to play wants to pick a game next
    }
    return;
  }
  if (menu == Menu::Games) {
    menu = Menu::Den;
    switch (hit) {
      case 0: propose(Date::Battle); break;
      case 1: propose(Date::BugHunt); break;
      case 2: propose(Date::Race, pickTarget(false)); break;
      case 3: propose(Date::Race, pickTarget(true)); break;
      case 4: propose(Date::Hide); break;
      default: break;
    }
    return;
  }
  if (menu == Menu::Sure) { if (const Pal* p = pals.at(palAt); p && !hit) { pals.remove(p->code); store::savePals(pals); palAt = 0; } menu = Menu::Pals; return; }
  if (menu == Menu::Pals) {
    const Pal* p = pals.at(palAt);
    const int n = pals.size();
    if (!p) { menu = Menu::Den; return; }
    if (n < 2) hit += 2;
    if (p->friends && hit > 1) hit++;
    if (hit < 2) palAt = (palAt + (hit ? 1 : n - 1)) % n;
    else if (hit == 2) { pals.setFriend(p->code, true); store::savePals(pals); }
    else menu = hit == 3 ? Menu::Sure : Menu::Den;
    return;
  }
  if (date.friends()) {
    if (hit == 2) {
      if (allFriends()) { menu = Menu::Pals; palAt = 0; return; }
      bool some = false;
      for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* b = date.mate(i); b && pals.find(b->code)) { pals.setFriend(b->code, true); some = true; }
      if (some) { store::savePals(pals); added = {now + 4000, true}; } else added = {now + 4000, false};
      return;
    }
    if (hit < 2) menu = hit ? Menu::Games : Menu::Say; else yoru::enter(yoru::Scr::Home);
    return;
  }
  if (const Buddy* full = fullDen()) { if (!hit--) { date.wantSwap(full->id); yoru::say("I asked for a turn.", 3000); return; } }
  if (!hit--) { menu = Menu::Pals; palAt = 0; return; }
  if (!hit) { app.settings.v18.hidden = !app.settings.v18.hidden; store::saveSettings(app.settings); return; }
  yoru::enter(yoru::Scr::Home);
}

// ---- the picture ----

// Another animal comes from guests.pak. Without that file it hides in a box, which is on every card.
static player::Part guestPart(const Buddy& b, int size, Act a, int dx, int dy, bool flip) {
  if (!guestsAsked) { guestsAsked = true; guestsThere = player::hasGuest(cast::guest(b.kind, 1, 1, 1, Act::Idle)); }
  player::Part p;
  int fit = 1, colour = 0;
#ifdef SENTRY_DOG
  if (b.fit && b.fit < cast::kFits) fit = b.fit;
  const int only = cast::kFitStage[fit];  // a kitten's clothes are there in its own size alone, and so on
  if (only == 1) size = 0; else if (only == 2) size = 1; else if (only == 8) size = 3;
  colour = b.coat;
#else
  if (const int c = int(b.fit) - cast::kCollarAt; c >= 0 && c < cast::kCollars) { fit = cast::kCollar[c].drawing; colour = cast::kCollar[c].colour; }
  else {
    static const uint8_t likeIt[][2] = {{4, 59}, {45, 59}, {53, 59}, {82, 59}, {89, 59}, {91, 59}, {92, 59}, {93, 62}, {94, 62}, {35, 62}, {18, 70}, {96, 70}, {77, 57}, {60, 13}};
    fit = b.fit;
    for (auto& l : likeIt) if (l[0] == fit) fit = l[1];
    bool there = false;
    for (uint8_t w : cast::kDogWear) there = there || w == fit;
    if (!there) fit = 1;
  }
#endif
  p.id = guestsThere ? cast::guest(b.kind, b.coat, fit, size, a) : cast::fx(Fx::Box, size);
  p.coat = uint8_t(colour);
  p.dx = dx; p.dy = dy; p.flip = flip;
  return p;
}
static player::Part catPart(uint8_t coat, uint8_t fit, uint8_t stage, Act a, int dx, int dy, bool flip) {
  int f = fit;
  if (f < 1 || (f >= cast::kFits && !isCollar(f)) || !player::hasFit(f)) f = 1;
  // The card has the grown cats' outfits in small as well, for the den. What only one stage wears comes in that size alone.
  const int only = isCollar(f) || cast::bare(a) ? 15 : cast::kFitStage[f];
  player::Part p = player::mine(coat < cast::kCoats ? coat : 0, f, only == 1 ? 0 : only == 2 ? 1 : only == 8 ? 3 : stage & 3, a); p.dx = dx; p.dy = dy; p.flip = flip;
  return p;
}
static player::Part thing(uint32_t id, int dx = 0, int dy = 0) { player::Part p; p.id = id; p.dx = dx; p.dy = dy; return p; }

// Everybody in the den. Small cats leave room for four, so most are drawn smaller there.
static void den(uint32_t now, Scene& s, Act mine, Act theirs) {
  // Those in the middle sit further back.
  static constexpr int kX[4][4] = {{0}, {-54, 54}, {-70, 70, 0}, {-78, 78, -27, 27}};
  static constexpr int kSlot[4][4] = {{player::Cat}, {player::Back, player::Cat}, {player::Cat, player::Front, player::Back}, {player::Front, player::Sign, player::Back, player::Cat}};
  int n = 1 + date.friends(), at = 0;
  s.part[player::Place] = thing(cast::set(cast::Set::Den));
  const uint8_t small = n > 2 ? 0 : 1;
  auto put = [&](const Buddy& b, Act a, const decltype(talk[0])& t) {
    int8_t fx = -1;
    if (t.until && int32_t(now - t.until) < 0 && t.who == b.id && t.mood < kLineCount) {
      a = kLines[t.mood].act; fx = kLines[t.mood].fx;
      if (!s.say[0]) { char who[24]; nameOf(b.id, who, sizeof(who)); snprintf(s.say, sizeof(s.say), "%s: %s", who, kLines[t.mood].text); }
    }
    int x = kX[n - 1][at], y = at >= 2 ? -34 : 0;
    s.part[kSlot[n - 1][at]] = b.kind != PlayDate::kMine ? guestPart(b, small, a, x, y, x > 0) : catPart(b.coat, b.fit, small, a, x, y, x > 0);
    if (fx >= 0 && !s.part[player::Over].id) s.part[player::Over] = thing(cast::fx(Fx(fx), small), x, y);
    at++;
  };
  put(date.me(), mine, talk[3]);
  for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* b = date.mate(i)) put(*b, theirs, talk[i]);
}

// Day and month of a day since 1970.
static void dayOf(int days, int& day, int& month) {
  static constexpr uint8_t kLong[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int year = 1970;
  auto leap = [&] { return year % 4 == 0 && (year % 100 || year % 400 == 0); };
  while (days >= 365 + leap()) { days -= 365 + leap(); year++; }
  for (month = 0; days >= kLong[month] + (month == 1 && leap()); month++) days -= kLong[month] + (month == 1 && leap());
  day = days + 1;
}

static void alone(Scene& s, Act a, int8_t fx, uint32_t place = 0, int8_t sign = -1) {
  const Buddy& m = date.me();
  s.part[player::Place] = thing(place ? place : cast::set(cast::Set::Den));
  s.part[player::Cat] = catPart(m.coat, m.fit, m.stage, a, 0, 0, false);
  if (fx >= 0) s.part[player::Front] = thing(cast::fx(Fx(fx), Fx(fx) >= Fx::SignFood ? 0 : std::min(2, int(m.stage))), 0, fx == int8_t(Fx::Coinflip) ? 36 : 0);
  if (sign >= 0) s.part[player::Sign] = thing(cast::fx(Fx(sign), 0));
}

void scene(uint32_t now, Scene& s) {
  auto head = [&](const char* h, const char* l, uint32_t hue = 0, int percent = -1) { snprintf(s.head, sizeof(s.head), "%s", h); snprintf(s.line, sizeof(s.line), "%s", l); s.hue = hue; s.percent = percent; };
  char n[24], t[56];
  State st = date.state();
  uint32_t since = date.since(now);
  if (st == State::On) switch (date.game()) {
    case Date::Battle: {
      den(now, s, date.showing() ? Act::Fight : Act::Look, date.showing() ? Act::Fight : Act::Look);
      static const char* const moves[] = {"wall", "bug", "trick"};
      snprintf(t, sizeof(t), "Round %d of %d", date.round() + 1, PlayDate::kRounds);
      if (date.showing()) {
        snprintf(s.head, sizeof(s.head), "Points: %d", date.score());
        size_t o = size_t(snprintf(s.line, sizeof(s.line), "Theirs: "));
        for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* b = date.mate(i); b && date.moveOf(*b) >= 0) o += size_t(snprintf(s.line + o, sizeof(s.line) - o, "%s%s", o > 8 ? ", " : "", moves[date.moveOf(*b)]));
      } else head(date.moved() ? "Waiting for the others" : "Pick your move", t);
      break;
    }
    case Date::BugHunt: den(now, s, Act::Look, Act::Hunt); head("Bug hunt", "Waiting for the others to finish"); break;
    case Date::Race: {
      around::Item it;
      bool there = raceTarget(raceHash, it);
      if (since < PlayDate::kTossMs) { den(now, s, Act::Alert, Act::Alert); head("Ready to run?", there ? it.name : "I can't hear it yet", 0x5AB4FFu); break; }
      int pct = there && it.ago < 12000 ? nearness(it.rssi) : 0;
      alone(s, Act::Hunt, pct > 70 ? int8_t(Fx::Bangs) : int8_t(Fx::Waves));
      snprintf(t, sizeof(t), "%s", !pct ? "Listening..." : pct > 80 ? "Hold me right against it!" : pct > 55 ? "Hot!" : pct > 30 ? "Warm" : "Cold");
      head(there ? it.name : "Where is it?", t, pct > 55 ? 0xFF6B5Eu : 0x5AB4FFu, pct);
      break;
    }
    case Date::Hide: {
      nameOf(date.target(), n, sizeof(n));
      bool me = date.hider();
      if (since < PlayDate::kTossMs) { alone(s, Act::Look, int8_t(Fx::Coinflip)); snprintf(s.head, sizeof(s.head), since < 2500 ? "The coin decides..." : me ? "You hide!" : "%s hides!", n); snprintf(s.line, sizeof(s.line), "%s", since < 2500 ? "Who will hide?" : me ? "Take me and find a good spot" : "Close your eyes and wait"); break; }
      if (since < PlayDate::kTossMs + PlayDate::kHideMs) {
        int left = int((PlayDate::kTossMs + PlayDate::kHideMs - since) / 1000);
        alone(s, me ? Act::Hunt : Act::Sleep, me ? int8_t(Fx::Box) : int8_t(Fx::Zzz));
        snprintf(t, sizeof(t), "%d seconds left", left);
        head(me ? "Hide!" : "No peeking!", t, 0xF2AE45u, int((since - PlayDate::kTossMs) * 100 / PlayDate::kHideMs));
        break;
      }
      const Buddy* h = date.find(date.target());
      if (me) { alone(s, Act::Look, int8_t(Fx::Box)); snprintf(t, sizeof(t), "They have %d seconds left", int((PlayDate::kTossMs + PlayDate::kHideMs + PlayDate::kSeekMs - since) / 1000) % 1000); head("Shh... stay still", t, 0x3DD68Cu); break; }
      int pct = h && now - h->heard < 6000 ? nearness(h->rssi) : 0;
      alone(s, Act::Hunt, pct > 70 ? int8_t(Fx::Bangs) : int8_t(Fx::Waves));
      head(!pct ? "Listening..." : pct > 85 ? "Touch the two together!" : pct > 60 ? "Hot!" : pct > 35 ? "Warm" : "Cold", n, pct > 60 ? 0xFF6B5Eu : 0x5AB4FFu, pct);
      break;
    }
    default: den(now, s, Act::Look, Act::Look); break;
  }
  else if (st == State::Agreed) { den(now, s, Act::Alert, Act::Look); head("Who's in?", "Waiting for a yes from everyone"); }
  else if (st == State::Over) {
    bool won = date.winner() == date.me().id;
    if (won) alone(s, Act::Cheer, int8_t(Fx::Confetti), cast::set(cast::Set::BurstGold)); else den(now, s, Act::Wave, Act::Cheer);
    if (!date.winner()) head("Nobody won", "Time is up", 0x5AB4FFu);
    else { nameOf(date.winner(), n, sizeof(n)); snprintf(s.head, sizeof(s.head), "%s won!", won ? "You" : n); s.hue = won ? 0xF2AE45u : 0x5AB4FFu;
      snprintf(s.line, sizeof(s.line), "%s", date.game() == Date::Hide ? date.winner() == date.target() ? "Nobody found the hiding place" : "Found!" : date.game() == Date::Race ? "First to get there" : "Most points"); }
  } else if (menu == Menu::Pals || menu == Menu::Sure) {
    s.part[player::Place] = thing(cast::set(cast::Set::Den));
    const int count = pals.size();
    if (palAt >= count) palAt = 0;
    if (const Pal* p = pals.at(palAt)) {
      Buddy b;
      b.coat = p->coat; b.fit = p->fit; b.kind = p->kind;
      const Act a = menu == Menu::Sure ? Act::Sad : p->friends ? Act::Happy : Act::Idle;
      s.part[player::Cat] = p->kind != PlayDate::kMine ? guestPart(b, 1, a, 0, 0, false) : catPart(p->coat, p->fit, p->stage, a, 0, 0, false);
      if (p->friends && menu == Menu::Pals) s.part[player::Front] = thing(cast::fx(Fx::Hearts, std::min(2, int(p->stage))));
      if (menu == Menu::Sure) { snprintf(t, sizeof(t), "Take %s off the list?", nameOf(p->name, p->kind)); head(t, "You can meet again"); }
      else {
        size_t o = size_t(snprintf(t, sizeof(t), "Met %s", p->dates == 1 ? "once" : p->dates == 2 ? "twice" : ""));
        if (p->dates > 2) o += size_t(snprintf(t + o, sizeof(t) - o, "%d times", p->dates));
        if (p->games) o += size_t(snprintf(t + o, sizeof(t) - o, ", %d game%s", p->games, p->games > 1 ? "s" : ""));
        if (here(p->code)) snprintf(t + o, sizeof(t) - o, ", here now");
        else if (p->day) { int d, m; dayOf(p->day, d, m); static const char* const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}; snprintf(t + o, sizeof(t) - o, ", last %d %s", d, kMonths[m]); }
        char h[40];
        if (count > 1) snprintf(h, sizeof(h), "%s (%d of %d)", nameOf(p->name, p->kind), palAt + 1, count); else snprintf(h, sizeof(h), "%s", nameOf(p->name, p->kind));
        head(h, t, p->friends ? 0xF2AE45u : 0);
      }
    } else head("No friends yet", "Go on a play date first");
  } else {
    den(now, s, now / 6000 % 4 == 0 ? Act::Look : now / 6000 % 7 == 3 ? Act::Happy : Act::Idle, now / 5000 % 5 == 2 ? Act::Happy : Act::Idle);
    if (!app.btOk) head("Friends", "Bluetooth is off, so I can't hear them");
    else if (date.waiting()) head("Waiting...", "For a yes from the other side");
    else if (const Buddy* f = fullDen(); f && !date.friends()) { nameOf(f->id, n, sizeof(n)); snprintf(t, sizeof(t), "%s already plays with three", n); head("That den is full", t); }
    else if (app.settings.v18.hidden) head("Hidden", "Other Sentries can't see you");
    else if (!date.friends()) head("Looking for friends", "Open Friends on the other Sentry");
    else {
      bool boxed = false;
      for (int i = 0; i < PlayDate::kFriends; i++) if (const Buddy* b = date.mate(i)) boxed = boxed || (b->kind != PlayDate::kMine && !guestsThere);
      if (boxed && now / 5000 % 2) snprintf(t, sizeof(t), CAT_DOG("There is a dog in the box", "There is a cat in the kennel")); else snprintf(t, sizeof(t), "%d of 4 in the den", date.friends() + 1);
      if (added.until && int32_t(now - added.until) < 0 && !s.say[0]) { if (added.yes) head("Friends now!", "See them under Friends", 0xF2AE45u); else head("Not yet", "The other Sentry needs the newest version"); }
      else if (!s.say[0]) head("Together!", t);
    }
  }
  if (const char* q = asks()) { snprintf(s.say, sizeof(s.say), "%s", q); s.head[0] = 0; }
  ui::Knob k[7];
  const int count = knobs(k);
  uint32_t h = uint32_t(count);
  for (int i = 0; i < count; i++) h = h * 31 + fnv1a(k[i].label, strlen(k[i].label)) + k[i].off;
  if (h != knobsWere) { knobsWere = h; s.stale = true; }
}

}  // namespace friends
