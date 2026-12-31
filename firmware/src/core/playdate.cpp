#include "playdate.h"

#include <algorithm>
#include <cstring>

#include "fun.h"

namespace mc {

static constexpr uint8_t kVersion = 1;
static constexpr uint32_t kGone = 15000, kGonePlaying = 90000, kNoMs = 180000, kJoinMs = 60000, kAgreeMs = 20000, kShowMs = 3500, kOverMs = 9000;

void PlayDate::say(uint8_t o[kBytes]) const {
  auto two = [&](int at, uint16_t v) { o[at] = uint8_t(v); o[at + 1] = uint8_t(v >> 8); };
  o[0] = 'M'; o[1] = 'S'; o[2] = kVersion;
  two(3, me_.id);
  o[5] = me_.name; o[6] = me_.coat; o[7] = me_.fit;
  o[8] = uint8_t((me_.stage & 3) | (me_.open ? 4 : 0) | (friends() >= kFriends ? 8 : 0) | (me_.kind & 3) << 4);
  for (int i = 0; i < 3; i++) two(9 + 2 * i, me_.with[i]);
  two(15, me_.want);
  o[17] = me_.mood; o[18] = me_.moods;
  o[19] = uint8_t(uint8_t(me_.game) | me_.state << 4);
  o[20] = me_.number;
  two(21, me_.seed);
  o[23] = me_.a; o[24] = me_.b;
  two(25, me_.target);
  if (!me_.open) { o[5] = kNameless; o[6] = 0; o[7] = 1; o[8] &= 8; o[17] = o[18] = 0; }  // who it is only shows in the den
  else if (me_.code && friends() && !me_.state) { o[8] |= 64; two(21, uint16_t(me_.code)); two(25, uint16_t(me_.code >> 16)); }
}

const Buddy* PlayDate::find(uint16_t id) const { if (id) for (const Buddy& b : b_) if (b.id == id) return &b; return nullptr; }
bool PlayDate::hear(const uint8_t* p, size_t len, int8_t rssi, uint32_t now) {
  if (len < kBytes || p[0] != 'M' || p[1] != 'S') return false;
  if (p[2] != kVersion) return true;
  auto two = [&](int at) { return uint16_t(p[at] | p[at + 1] << 8); };
  uint16_t id = two(3);
  if (!id || id == me_.id) return true;
  Buddy* b = nullptr;
  for (Buddy& x : b_) if (x.id == id) b = &x;
  if (!b) for (Buddy& x : b_) if (!x.id) { b = &x; break; }
  if (!b) { for (Buddy& x : b_) if (!me_.knows(x.id) && (!b || int32_t(x.heard - b->heard) < 0)) b = &x; }
  if (!b) return true;
  if (b->id != id) *b = Buddy();
  b->rssi = b->id && now - b->heard < 5000 ? int8_t((b->rssi * 2 + rssi) / 3) : rssi;
  b->id = id; b->heard = now;
  b->name = p[5]; b->coat = p[6]; b->fit = p[7]; b->stage = p[8] & 3; b->open = p[8] & 4; b->full = p[8] & 8; b->kind = p[8] >> 4 & 3;
  for (int i = 0; i < 3; i++) b->with[i] = two(9 + 2 * i);
  b->want = two(15); b->mood = p[17]; b->moods = p[18];
  b->game = Date(p[19] & 15); b->state = p[19] >> 4 & 3; b->number = p[20]; b->seed = two(21); b->a = p[23]; b->b = p[24]; b->target = two(25);
  if (p[8] & 64) { b->code = two(21) | uint32_t(two(25)) << 16; b->seed = b->target = 0; }
  return true;
}

bool PlayDate::add(uint16_t id) {
  if (!id) return false;
  if (me_.knows(id)) return true;
  for (int i = 0; i < kFriends; i++) if (!me_.with[i]) { me_.with[i] = id; joinedAt_[i] = 0; met_[i] = false; return true; }
  return false;
}
void PlayDate::drop(uint16_t id) { for (int i = 0; i < kFriends; i++) if (me_.with[i] == id) { me_.with[i] = 0; met_[i] = false; } }
bool PlayDate::refused(uint16_t id, uint32_t now) const { for (auto& n : no_) if (n.id == id && int32_t(now - n.until) < 0) return true; return false; }
bool PlayDate::waiting() const { for (int i = 0; i < kFriends; i++) if (me_.with[i] && !together(me_.with[i])) return true; return false; }

void PlayDate::open(uint32_t now) { me_.open = true; openAt_ = now; for (auto& n : no_) n.id = 0; }
void PlayDate::close() {
  me_.open = false; me_.want = 0;
  for (int i = 0; i < kFriends; i++) { me_.with[i] = 0; met_[i] = false; }
  ask_ = Ask::None;
  stopGame();
}

void PlayDate::answer(bool yes, uint32_t now) {
  Ask a = ask_;
  ask_ = Ask::None;
  const Buddy* b = find(asking_);
  if (!b) return;
  if (a == Ask::Game) {
    if (yes) { me_.game = b->game; me_.number = b->number; me_.seed = b->seed; me_.target = b->target; me_.a = me_.b = 0; round_ = 0; showing_ = false; winner_ = 0; set(State::Agreed, now); }
    else { turnedDown_ = b->number; me_.game = Date::No; me_.number = b->number; set(State::None, now); }
    return;
  }
  if (a == Ask::Swap) {
    if (yes) { close(); no_[0] = {asking_, now + kNoMs}; } else no_[now % 4] = {asking_, now + kNoMs};
    return;
  }
  if (!yes) { no_[now % 4] = {asking_, now + kNoMs}; return; }
  if (!me_.open) open(now);
  add(b->id);
  // Whoever is there already comes along: a yes to one is a yes to that den.
  for (uint16_t i : b->with) if (const Buddy* c = i != me_.id ? find(i) : nullptr; c && c->knows(b->id)) add(i);
}

void PlayDate::propose(Date g, uint32_t now, uint32_t random, uint16_t target) {
  if (!friends() || state() == State::On) return;
  uint8_t most = me_.number;
  for (const Buddy& b : b_) if (b.id && int8_t(b.number - most) > 0) most = b.number;
  me_.number = uint8_t(most + 1);
  me_.game = g; me_.seed = uint16_t(random >> 8 | 1); me_.a = me_.b = 0; me_.target = target;
  round_ = 0; showing_ = false; winner_ = 0;
  if (g == Date::Hide) {  // a coin decides, but never the same one twice in a row
    uint16_t who[4]; int n = 0;
    if (me_.id != lastHider_) who[n++] = me_.id;
    for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i); b && b->id != lastHider_) who[n++] = b->id;
    me_.target = who[(random >> 4) % uint32_t(std::max(1, n))];
  }
  set(State::Agreed, now);
}
void PlayDate::stopGame() { me_.game = Date::None; me_.state = 0; me_.a = me_.b = 0; me_.target = 0; showing_ = false; if (ask_ == Ask::Game) ask_ = Ask::None; }
int PlayDate::players() const { int n = 1; for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i)) n += plays(*b); return n; }

void PlayDate::move(int m) { if (me_.game == Date::Battle && state() == State::On && !moved() && !showing_) me_.a = uint8_t(round_ << 4 | kHidden << 2 | (m & 3)); }
void PlayDate::reached(uint32_t now) { if (state() == State::On && !me_.a) { me_.a = 1; me_.b = uint8_t(std::min<uint32_t>(255, since(now) / 2000)); } }

void PlayDate::playOn(uint32_t now) {
  uint32_t t = since(now);
  // Whoever is no longer around doesn't hold up the others.
  int others = 0;
  for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i)) others += plays(*b);
  if (state() == State::Agreed) {
    bool all = others > 0, on = false;
    for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i)) { if (!(b->number == me_.number && (b->state || b->game == Date::No))) all = false; on = on || (plays(*b) && b->state == uint8_t(State::On)); }
    if (all || on || (others && t > kAgreeMs)) { set(State::On, now); if (me_.game == Date::Hide) lastHider_ = me_.target; }
    else if (t > kAgreeMs + 10000) stopGame();
    return;
  }
  if (state() == State::Over) { if (t > kOverMs) stopGame(); return; }
  if (!others) { over(me_.id, now); return; }  // everybody else left
  auto best = [&](bool least) {
    uint16_t who = 0; int top = -1;
    auto look = [&](const Buddy& b) { if (least && !b.a) return; int v = least ? 255 - b.b : b.b; if (v > top || (v == top && b.id < who)) { top = v; who = b.id; } };
    look(me_);
    for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i); b && plays(*b)) look(*b);
    return who;
  };
  auto anyone = [&] { bool any = me_.a; for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i); b && plays(*b)) any = any || b->a; return any; };
  switch (me_.game) {
    case Date::Battle: {
      if (showing_) {
        if (now - shownAt_ < kShowMs) return;
        showing_ = false;
        if (++round_ >= kRounds) { over(best(false), now); return; }
        me_.a = uint8_t(round_ << 4);
        return;
      }
      if (!moved()) return;
      bool all = true, shown = true;
      for (int i = 0; i < kFriends; i++) {
        const Buddy* b = mate(i);
        if (!b || !plays(*b) || b->state == uint8_t(State::Over)) continue;
        int r = b->a >> 4, p = b->a >> 2 & 3;
        if (r < round_ || (r == round_ && !p)) all = false;
        if (r < round_ || (r == round_ && p != kShown)) shown = false;
      }
      if (all) me_.a = uint8_t((me_.a & ~12) | kShown << 2);
      if (!all || !shown) return;
      int won = 0;
      for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i)) { int m = moveOf(*b); if (m >= 0 && against(Move(me_.a & 3), Move(m)) > 0) won++; }
      me_.b = uint8_t(me_.b + won);
      showing_ = true; shownAt_ = now;
      return;
    }
    case Date::BugHunt: {
      bool all = me_.a;
      for (int i = 0; i < kFriends; i++) if (const Buddy* b = mate(i); b && plays(*b)) all = all && (b->a || b->state == uint8_t(State::Over));
      if ((all && me_.a) || t > 180000) over(best(false), now);
      return;
    }
    case Date::Race: case Date::Hide: {
      static constexpr uint32_t kSettle = 1500;  // so that everybody has heard everybody
      if (anyone()) { if (!shownAt_) shownAt_ = std::max<uint32_t>(now, 1); } else shownAt_ = 0;
      if (shownAt_ && now - shownAt_ > kSettle) { shownAt_ = 0; uint16_t w = best(true); if (!me_.a) { me_.a = 1; me_.b = 255; } over(w, now); }
      else if (t > (me_.game == Date::Race ? kRaceMs : kHideMs + kSeekMs)) over(me_.game == Date::Hide ? me_.target : 0, now);
      return;
    }
    default: return;
  }
}

void PlayDate::tick(uint32_t now, uint32_t) {
  bool playing = state() == State::On && (me_.game == Date::Hide || me_.game == Date::Race);
  for (Buddy& b : b_) if (b.id && now - b.heard > (playing && me_.knows(b.id) ? kGonePlaying : kGone)) { drop(b.id); b = Buddy(); }
  if (!me_.open) { if (state() != State::None) stopGame(); }
  int longest = 0;
  for (int i = 0; i < kFriends; i++) {
    uint16_t id = me_.with[i];
    if (!id) continue;
    if (!joinedAt_[i]) joinedAt_[i] = std::max<uint32_t>(now, 1);
    const Buddy* b = find(id);
    if (!b) { drop(id); continue; }
    if (b->knows(me_.id)) { if (!met_[i]) { met_[i] = true; joinedAt_[i] = std::max<uint32_t>(now, 1); } longest = std::max(longest, int(std::min<uint32_t>(250, (now - joinedAt_[i]) / 60000))); }
    else if (met_[i] || now - joinedAt_[i] > kJoinMs) drop(id);      // it left, or never answered
  }
  if (me_.state == 0) me_.b = uint8_t(longest);
  if (me_.want) { const Buddy* b = find(me_.want); if (!b || !b->full) me_.want = 0; }
  if (state() != State::None) playOn(now);

  // Is there something to ask? The question goes away when it no longer applies.
  Ask was = ask_;
  uint16_t whom = asking_;
  ask_ = Ask::None;
  auto put = [&](Ask a, uint16_t who) { if (ask_ == Ask::None || (a == was && who == whom)) { ask_ = a; asking_ = who; } };
  int mine = 0;
  for (uint16_t w : me_.with) mine += w != 0;
  for (const Buddy& b : b_) {
    if (!b.id || now - b.heard > 6000) continue;
    if (together(b.id)) {
      if (b.state == uint8_t(State::Agreed) && b.number != me_.number && b.number != turnedDown_ && state() != State::On && int8_t(b.number - me_.number) > 0) put(Ask::Game, b.id);
    } else if (!me_.knows(b.id) && b.open && !refused(b.id, now)) {
      bool shared = false;  // it already plays with a friend of mine
      for (int i = 0; i < kFriends; i++) if (const Buddy* m = mate(i)) shared = shared || (m->knows(b.id) && b.knows(m->id));
      if ((b.knows(me_.id) || shared) && mine < kFriends) put(Ask::Join, b.id);
      else if (b.want && me_.open && friends() == kFriends && state() != State::On && (b.want == me_.id || me_.knows(b.want))) {
        // The one that has been playing longest is asked, and only that one.
        bool most = true;
        for (int i = 0; i < kFriends; i++) if (const Buddy* m = mate(i)) if (m->b > me_.b || (m->b == me_.b && m->id < me_.id)) most = false;
        if (most) put(Ask::Swap, b.id);
      }
      else if (!b.full && mine == 0 && (!me_.open || me_.id < b.id || now - openAt_ > 4000)) put(Ask::Play, b.id);
    }
  }
}

}  // namespace mc
