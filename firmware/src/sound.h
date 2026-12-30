// The small speaker some people plug into the board's SPEAK socket.
#pragma once
#include <cstdint>

namespace sound {
enum class Tune : uint8_t { Siren, Chirp, Tick };
void begin(bool fitted);   // false on boards without the socket
bool possible();
void play(Tune t, bool loud);
void stop();
bool playing();
void tick(uint32_t now);
}
