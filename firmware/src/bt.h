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
}
