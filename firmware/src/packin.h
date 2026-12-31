// Takes in a card file from the portal, in pieces. It is written beside the others under a name of its own, each piece is read
// back and compared, and only a complete file gets its real name. So a broken upload never harms what is on the card.
#pragma once
#include <cstddef>
#include <cstdint>

namespace packin {
static constexpr int kMost = 24, kWords = 99, kGuests = 98;  // the numbers of words.pak and guests.pak
// at: where this piece belongs, total: the size of the whole file. nullptr, or what is wrong.
const char* start(char drive, int number, uint32_t at, uint32_t total, uint32_t art);
void feed(const uint8_t* p, size_t n);
const char* finish(bool& done);  // done: that was the last piece and the file has its real name now
void stop();                     // the piece never arrived in full
uint32_t have();                 // the next piece starts here
}
