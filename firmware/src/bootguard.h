// Notices when MochiGuard crashes, so the next start can say why and leave out
// whatever caused it instead of crashing for ever.
#pragma once
#include <cstdint>

namespace bootguard {
enum Stage : uint32_t { Screen, Wifi, Hotspot, Bluetooth, Running };

void begin();                 // call first, before anything can fail
void reached(Stage s);        // about to do this
void watch();                 // from now on, restart when tick() is not called for three minutes
void alive();                 // still busy with something long
void restart(bool memory);    // start afresh and say why: out of memory, or stuck
void tick();                  // forgets old crashes after a good minute
bool crashed();               // the last start ended in a crash
bool skipBluetooth();         // Bluetooth crashed the board since it was plugged in
bool weakPower();             // the supply voltage dropped
const char* story();          // what happened, in words, with the code address
}
