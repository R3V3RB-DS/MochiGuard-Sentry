// The setup and control page people reach through MochiGuard's own hotspot.
#pragma once
#include <cstdint>

namespace portal {
void open();
void close();
bool isOpen();
// A page on the home WiFi that can only install an update. It needs the code from MochiGuard's screen, and closes itself.
bool openUpdates();
void closeUpdates();
bool updatesOpen();
const char* updateAddress();
const char* updateCode();
void tick();
// Nobody has used it for a while, or the phone that was using it has left.
bool finished(uint32_t idleMs);
}
