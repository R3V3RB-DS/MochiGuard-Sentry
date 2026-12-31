// Bluetooth listening: BLE advertisements and classic Bluetooth names.
#pragma once
#include "core/types.h"

namespace bt {
struct Seen {
  mc::Mac mac;
  bool classic = false;
  bool privateAddress = false;
  uint32_t deviceClass = 0;  // classic devices only
  int8_t rssi = 0;
  uint8_t len = 0;
  uint8_t data[62] = {0};  // advertisement, or the name for classic devices
};
bool begin();
void end();
void tick();
bool next(Seen& out);
// Listens harder, at some cost to WiFi. Used for scans and fox hunting.
void focus(bool on);
// While on the trail of something that speaks BLE: nothing else is looked for, and the ear is open nearly all the time.
void trail(bool on);
// Says something to other Sentries, over and over until it changes. 27 bytes, or nullptr to be silent. quick: ten times a second, or once.
void shout(const uint8_t* what, bool quick);
}
