// WiFi: joining your network, listening for attacks, and the setup hotspot.
#pragma once
#include "core/wifi_detect.h"
#include "settings.h"

namespace radio {
// gentle: transmit with less power, for weak USB supplies.
void begin(const char* apName, bool gentle);
// Joins the saved network. Safe to call again after settings change.
void end();
void join(const Settings& s);
void leave();
bool online();
bool roaming();           // walking through all channels right now
bool everFailed();        // the last attempts to join did not work
uint8_t channel();        // your router's channel, or the one being listened to when not joined
mc::Mac connectedBssid();
void tick();

// Next captured frame, if any.
bool next(mc::MgmtFrame& out);
uint32_t dropped();

void openHotspot(const char* name, const char* key);
void closeHotspot();
bool hotspotOpen();
int hotspotClients();

// Looks at all channels in the background. While fox hunting, only one channel.
void scan();
void scanChannel(uint8_t ch, const mc::Mac& bssid);
bool scanning();
// Follows one device that is on your WiFi, by the signal of whatever it sends. A zero address stops.
void follow(const mc::Mac& m);
int8_t followed();        // its signal since the last call, 0 when it was silent
void allowBackgroundScan(bool on);
// Without a network MochiGuard walks through all channels. It returns to the favourite every other
// step, and stays a little longer where an attack was heard.
void favourite(uint8_t ch);
void linger();
void roadside(bool on);    // every other step where roadside cameras speak: channels 1, 6 and 11
}
