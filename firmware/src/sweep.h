// The full sweep: runs every check once, then says what it found.
#pragma once
#include "around.h"

namespace sweep {
enum Step : uint8_t { Networks, Bluetooth, Home, Check, StepCount };
struct Result {
  int found[around::OtherBluetooth] = {0};  // things worth a look, by type
  int total = 0;
  int attacks = 0;       // signs of an attack while sweeping
  int waiting = 0;       // alerts nobody has answered
  int networks = 0, bluetooth = 0, devices = 0;
  const char* wifiTip = "";   // what to fix on the router, or empty
  bool home = false;     // the home network was checked too
  bool clean() const { return !total && !attacks && !waiting; }
};
void start();
void cancel();
bool running();
int step();
int percent();
const char* stepName(int s);
bool finished();         // true once, when a sweep has just ended
bool recent();           // the results are less than 10 minutes old
const Result& result();
void verdict(char* out, size_t cap);
void tick(uint32_t now);
}
