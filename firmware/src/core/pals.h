// The Sentries this one has been together with: a few numbers for each, and a mark for those the person added as a friend.
// A code is made up once and only given to those both sides said yes to, so a Sentry can't be recognised by it from the street.
#pragma once
#include <cstddef>
#include <cstdint>

namespace mc {

struct Pal {
  uint32_t code = 0;                      // 0: an empty place
  uint16_t day = 0, dates = 0, games = 0; // last together, in days since 1970, 0 when unknown. How often, and how many games
  uint8_t name = 0, coat = 0, fit = 1, stage = 0, kind = 0, friends = 0;
};

class Pals {
 public:
  static constexpr int kMax = 12;
  uint32_t mine() const { return s_.mine; }
  void setMine(uint32_t c) { s_.mine = c ? c : 1; }
  int size() const { int n = 0; while (n < kMax && s_.p[n].code) n++; return n; }
  const Pal* at(int i) const { return i >= 0 && i < size() ? &s_.p[i] : nullptr; }
  const Pal* find(uint32_t code) const { for (int i = 0; i < size(); i++) if (s_.p[i].code == code) return &s_.p[i]; return nullptr; }
  // Together with this one. It goes to the front. When there is no room, the oldest that isn't a friend goes. False when all are friends.
  bool meet(const Pal& who, uint16_t day, bool again);
  void played(uint32_t code) { if (Pal* p = get(code)) if (p->games < 65535) p->games++; }
  void setFriend(uint32_t code, bool yes) { if (Pal* p = get(code)) p->friends = yes; }
  void remove(uint32_t code);
  const void* blob() const { return &s_; }
  static constexpr size_t blobSize() { return sizeof(Saved); }
  bool load(const void* data, size_t len);

 private:
  Pal* get(uint32_t code) { return const_cast<Pal*>(find(code)); }
  struct Saved { uint32_t mine = 0; Pal p[kMax]; } s_;
  static_assert(sizeof(Pal) == 16, "saved friends have to load after an update");
};

}  // namespace mc
