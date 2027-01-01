#include "fun.h"

#include "art.h"

namespace mc {

int against(Move a, Move b) {
  if (a == b || a == Move::None || b == Move::None) return a == b ? 0 : a == Move::None ? -1 : 1;
  return (int(a) + 1) % 3 == int(b) ? 1 : -1;
}

void Duel::next() {
  plan_ = Move(roll() % 3);
  hint_ = roll() % 3 ? plan_ : Move((int(plan_) + 1 + int(roll() % 2)) % 3);
}
int Duel::play(Move m) {
  if (over()) return 0;
  int r = against(m, plan_);
  if (r > 0) other_--; else if (r < 0) mine_--;
  if (!over()) next();
  return r;
}

int CopyCat::move(int i) const {
  uint32_t v = r_ + uint32_t(i) * 2654435761u;
  v ^= v >> 15; v *= 2246822519u; v ^= v >> 13;
  return int(v % kMoves);
}

bool darkHour(int h) { return h >= 0 && (h >= 21 || h < 6); }

int seasonTheme(int month, int day, int hour) {
  using namespace cast;
  bool dark = hour >= 0 && (hour >= 19 || hour < 6);
  auto named = [](const char* n) { for (int i = 0; i < kThemes; i++) { const char *a = kTheme[i].name, *b = n; while (*a && *a == *b) a++, b++; if (*a == *b) return i; } return 0; };
  if ((month == 12 && day == 31) || (month == 1 && day <= 2)) return named("New Year");
  if (month == 12) return named("Christmas");
  if (month == 10 && day >= 20) return named("Halloween");
  if (month == 1 || month == 2) return named(dark ? "Snowy cabin" : "Winter");
  if (month >= 3 && month <= 5) return named(dark ? "Blossom night" : "Spring");
  if (month >= 6 && month <= 8) return named(dark ? "Camping" : "Caribbean");
  if (month >= 9) return named(dark ? "London rooftop" : "Autumn");
  return named(dark ? "Night city" : "Cyberpunk");
}

bool Fights::begin(int foe, uint32_t now) {
  if (foe < 0 || foe >= kFoes) return false;
  now |= 1;
  bool again = at_[foe] && now - at_[foe] < 30 * 60000u, busy = any_ && now - any_ < 3 * 60000u;
  at_[foe] = now;
  if (again || busy) return false;
  any_ = now;
  return true;
}

bool isCollar(int fit) { return CAT_DOG(false, true) && fit >= cast::kCollarAt && fit < cast::kCollarAt + cast::kCollars; }
bool fitsStage(int fit, int stage) { if (isCollar(fit)) return true; return fit >= 0 && fit < cast::kFits && cast::kFitStage[fit] >> stage & 1; }
int fitForStage(int fit, int stage, int theme) {
  if (fit < cast::kFits || isCollar(fit)) return fitsStage(fit, stage) ? fit : 1;
  if (stage == 2) { const int hat = cast::kTheme[theme].hat; return hat >= 0 ? hat : 1; }
  int own = 0;
  for (int f = 2; f < cast::kFits; f++) own += cast::kFitStage[f] == 1 << stage;
  if (!own) return 1;
  int n = theme % own;
  for (int f = 2; f < cast::kFits; f++) if (cast::kFitStage[f] == 1 << stage && !n--) return f;
  return 1;
}

}  // namespace mc
