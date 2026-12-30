// Plays Yoru's animations from the memory card on the home screen, a little at a time between listening.
#pragma once
#include <LovyanGFX.hpp>

namespace player {
enum class State { NoCard, NoFile, Damaged, Ready };
struct Stats {
  float now, average, slowest;       // pictures a second: the last few seconds, since the start, and the worst few seconds
  uint32_t speed[4];                 // KB a second at each of kMHz, 0 when it failed
  int best;                          // which of them is in use, -1 for none
  uint32_t used;                     // KB a second that the pictures take now
  uint32_t failures;                 // times the card stopped answering
};
static constexpr int kMHz[4] = {8, 16, 20, 26};

State test();                        // looks for the card and measures it. Takes about two seconds
State state();
// The picture goes at x, y, starting with its row number crop.
void place(int x, int y, int crop, int rows);
void start();                        // from the first picture of this clip
void stop();                         // gives back the memory
void release();                      // also lets go of the card
void next();                         // another clip
const char* name();
bool changed();                      // the name is another one than at the last call
bool tick(lgfx::LGFXBase& g, uint32_t now);  // false when the card stopped answering
const Stats& stats();
}
