// Other Sentries nearby: meeting them, up to four cats in one den, and the games they play together. What is sent is in core/playdate.h.
#pragma once
#include "bt.h"
#include "player.h"
#include "ui.h"

namespace friends {
struct Scene { player::Part part[player::Slots]; char head[40] = "", line[56] = "", say[84] = ""; uint32_t hue = 0; int percent = -1; bool stale = false; };
void begin();
void tick(uint32_t now);
bool heard(const bt::Seen& s, uint32_t now);  // true when it was a Sentry, which the detectors then leave alone
bool near();                                  // one is around that isn't hidden
void enter();
void leave();
int knobs(ui::Knob* k);                       // up to seven
void tap(int knob);                           // -1 for the picture
void scene(uint32_t now, Scene& s);
bool bugHunt(uint32_t& seed);                 // true once when a shared bug hunt begins
void bugScore(int points);                    // how it went
const char* asks();                           // what is asked in the den now, or nullptr
// A pop-up for the home screen, when a Sentry turns up. Each one is asked about once in three hours.
const char* invite();
void invited(bool yes);
}
