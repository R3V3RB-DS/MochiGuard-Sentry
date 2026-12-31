// The microSD card: a longer log, and the files with Yoru's animations. For the animations it is read sector by sector, because
// the file system would keep 8 KB of memory for every file. It only comes in for a moment, to find out where the files are and
// to write the log.
#pragma once
#include <cstdint>

#include "core/stage.h"

namespace card {
void begin(bool fitted);      // false on boards wired differently
bool hold(uint32_t hz);       // keeps the card in use for the animations, at this speed
void release();
void tick(uint32_t now);      // writes new events
void flush();                 // writes them now, before the power goes
struct State { bool possible, present, full, low; uint32_t bytes, freeMb, found; };  // found: the size of the list of everything found
bool nearlyFull();            // and deleting its logs would help
const State& check();         // looks at the card again
bool open(uint32_t& bytes, bool found = false);   // for downloading the log or the list of finds: open, read until 0, close
int read(uint8_t* buf, int cap);
void close();
// One piece of a card file from the portal, see packin.h. nullptr, or what is wrong.
const char* takeIn(int number, uint32_t at, uint32_t total);
const char* tookIn(bool& done);
void stopTaking();
bool erase();                 // MochiGuard's log files only, not the diary
bool diary(const char* line, uint32_t len);  // adds a line to the feelings diary. It is only ever written and deleted, never read or sent
bool eraseDiary();
bool awake();                 // in use right now

// One card file: which sectors of the card it is made of. A file copied to a fresh card is in one piece.
struct File : mc::Pack::Source {
  static constexpr int kPieces = 6;
  uint32_t sectors = 0;
  struct { uint32_t from, at; } piece[kPieces];
  int pieces = 0;
  bool read(uint32_t sector, void* to, int count) override;
};
static constexpr int kFiles = 24;                 // sentry.pak, sentry2.pak and so on
static constexpr int kWords = 100, kGuests = 101; // words.pak and guests.pak, for find()
enum class Found : uint8_t { No, Yes, Pieces };   // Pieces: too scattered over the card
Found find(int number, File& f);                  // the card has to be held
extern uint32_t bytesRead, microsRead;
}
