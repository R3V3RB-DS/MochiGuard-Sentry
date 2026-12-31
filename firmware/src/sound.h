// The small speaker some people plug into the board's SPEAK socket. Alerts are plain tones. The cat has a voice of its own, played
// through the chip's analogue output. There is no music, on purpose.
#pragma once
#include <cstdint>

namespace sound {
enum class Tune : uint8_t { None, Siren, Chirp, Tick, Happy, Win, Lose, Meow, Purr, Hiss, Crunch, Bubbles };
void begin(bool fitted);   // false on boards without the socket
bool possible();
void play(Tune t, bool loud);  // a siren is never cut short by the cat
void young(bool kitten);       // which voice Meow has
void stop();
bool playing();
void tick(uint32_t now);
}
