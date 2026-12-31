// Plays Yoru's animations from the memory card, a little at a time between listening. The picture is 240 by 252 and is made of up
// to six clips on top of each other. Missing clips are left out. See core/stage.h.
#pragma once
#include <LovyanGFX.hpp>

#include "core/art.h"
#include "core/stage.h"

namespace player {
enum class State : uint8_t { NoCard, NoFile, Pieces, Damaged, Old, Ready };
struct Stats {
  float now, average, slowest;       // pictures a second: the last few seconds, since the start, and the worst few seconds
  uint32_t speed[4];                 // KB a second at each of kMHz, 0 when it failed
  int best;                          // which of them is in use, -1 for none
  uint32_t used;                     // KB a second that the pictures take now
  uint32_t failures;                 // times the card stopped answering
  int files;                         // how many card files there are
};
static constexpr int kMHz[4] = {8, 16, 20, 25};

State test();                        // looks for the card and measures it. Takes about two seconds
State state();
bool ready();                        // there is a card with everything on it
bool hasGuest(int kind);             // whether the card has the play date pictures of that animal. Reads the card, which has to be in use
bool hasFit(int fit);                // whether this outfit is on the card
void place(int x, int y, int crop, int rows, bool small = false);  // the picture goes at x, y, starting with its row number crop. small: at two thirds
void start();                        // draws everything again
void stop();                         // gives back the memory
void release();                      // also lets go of the card

// What plays in each slot, from back to front. Setting the same again changes nothing.
enum Slot { Place, Back, Cat, Front, Sign, Over, Slots };
struct Part {
  uint32_t id = 0;                   // from core/art.h, 0 for nothing
  int coat = 0, dx = 0, dy = 0;
  bool flip = false, once = false;   // once: stays on the last picture
  bool operator==(const Part& o) const { return id == o.id && coat == o.coat && dx == o.dx && dy == o.dy && flip == o.flip && once == o.once; }
};
void set(int slot, const Part& p);
bool bounds(int slot, int& x, int& y, int& w, int& h);  // where that clip is in the picture. False when nothing plays there
int rounds(int slot);                // how often it has played to the end since it was set
void tint(const mc::Tint& t);
void hole(int i, int x, int y, int w, int h, int r);  // in the picture, for words on top of it. w 0: none
bool tick(lgfx::LGFXBase& g, uint32_t now);  // false when there is no card
const Stats& stats();
}
