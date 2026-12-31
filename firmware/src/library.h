// words.pak on the memory card: finds it, and reads from it whether or not the pictures are using the card. See core/words.h.
#pragma once
#include <cstdint>

namespace library {
void find();              // after the card was looked at
void again();             // the same if it isn't there, once a minute at most. For the pages that need it
void tick(uint32_t now);  // looks up the names of makers, one at a time
struct Use {              // keeps the card awake while there is a lot to read
  Use();
  ~Use();
 private:
  bool mine_;
};
}
