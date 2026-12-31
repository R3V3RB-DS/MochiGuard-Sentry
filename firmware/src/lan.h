// Watches, and when told to blocks, traffic arriving over your WiFi.
#pragma once
#include "core/netcheck.h"

namespace lan {
void begin();
void tick(bool online);        // keeps the filter attached to the network
bool next(mc::LanRecord& out);
// Everything from these devices is thrown away before MochiGuard reads it.
void setBlocked(const mc::DeviceLists& lists);
// Messages pretending to be this router are thrown away too.
void setGateway(uint32_t ip, const mc::Mac& mac);
uint32_t blockedCount();
uint32_t myIp();
uint32_t gatewayIp();
void sendBait();               // asks for a computer name that does not exist
void startSweep();             // asks every address on your network to answer
bool sweeping();
void ask(uint32_t ip);          // makes a device answer, so that its signal can be followed
void askName(uint32_t ip);      // asks a device for its name, as phones and computers do all the time
mc::NetCheck::Wire& wire();     // for the network check
void range(uint32_t& from, uint32_t& to);  // the addresses of your network, at most 254
void checkCamera(mc::LanHost& h);  // looks for a video streaming port
}
