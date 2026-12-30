// Keeps a longer log on a microSD card, if there is one. The card is only in use for a moment
// at a time, so it can be pulled out whenever MochiGuard is not writing.
#pragma once
#include <cstdint>

namespace card {
void begin(bool fitted);      // false on boards wired differently
bool hold(uint32_t hz);       // keeps the card in use for the animations, at this speed
void release();
void tick(uint32_t now);      // writes new events
void flush();                 // writes them now, before the power goes
struct State { bool possible, present, full; uint32_t bytes, freeMb; };
const State& check();         // looks at the card again
bool open(uint32_t& bytes);   // for downloading: open, read until 0, close
int read(uint8_t* buf, int cap);
void close();
bool erase();                 // MochiGuard's log files only
}
