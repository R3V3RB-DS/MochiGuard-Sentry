// Guesses whether a device is a camera from its maker or its WiFi name.
#pragma once
#include "types.h"

namespace mc {
// Camera maker for this address, or nullptr.
const char* cameraMaker(const Mac& m);
// True for names that cameras use for their own setup hotspot.
bool cameraSsid(const char* ssid);
// Flock Safety number plate cameras, by the maker's address or their own network names.
constexpr uint32_t kFlockOui = 0xB41E52;
bool flockWifi(const Mac& bssid, const char* ssid);
// Hotspots of WiFi attack tools. Returns the tool's name, or nullptr. open: it has no password.
const char* attackTool(const Mac& bssid, const char* ssid, bool open = false);
// The small Espressif chip in most pocket attack tools, and in a great many harmless gadgets. So never enough by itself.
bool hobbyChip(const Mac& m);
// Named like WiFi for everyone, such as "Free WiFi".
bool publicName(const char* ssid);
bool flockBluetoothName(const char* name);
}
