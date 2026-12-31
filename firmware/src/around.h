// What MochiGuard can hear right now, sorted by type. Used by the screen, and to feed the heroes.
#pragma once
#include "core/guide.h"

namespace around {
enum Group : uint8_t { Trackers, Cameras, Flippers, Skimmers, Tools, OtherBluetooth, Networks, OnWifi, GroupCount,
  AllBluetooth, Hackers };  // every Bluetooth device, and everything to do with hacking: gadgets nearby and recent attacks
const char* title(Group g);
struct Item {
  mc::Mac mac;
  mc::Source source = mc::Source::Ble;
  Group group = OtherBluetooth;
  mc::Topic topic = mc::Topic::Gadgets;
  char name[33] = {0};    // what it calls itself, or what it is
  char what[28] = {0};    // what it is, when the name does not say
  int8_t rssi = 0;
  uint8_t channel = 0;
  uint16_t minutes = 0;   // how long it has been near, for Bluetooth
  bool named = true;      // false when it does not say what it is
  uint32_t ip = 0;        // for devices on your WiFi
  uint32_t ago = 0;       // milliseconds since it was heard
  bool ownerNear = false; // a tracker whose owner is close by
  bool pairing = false;   // in pairing mode right now
  bool far = false;       // in range, but not close by
  uint8_t points = 1;     // for a network, how many access points it has
  uint8_t alike = 1;      // in a page of rows: how many look just like this one
  mc::Threat attack = mc::Threat::Count;  // for a recent attack, rather than a device
  uint32_t kin = 0;       // says which look-alikes, for page(). 0 when it can be told apart
};
// Calls fn for everything in range: heard in the last minute or so, see near() of each kind. repeats: also what is only another
// address of something already there, see core/crowd.h.
void each(void (*fn)(const Item& i, void* ctx), void* ctx, bool repeats = false);
// How many are there. Ordinary Bluetooth devices and networks count only when they are close by, everything notable always does.
// far: gets how many of each are further away.
void count(int out[GroupCount], int* far = nullptr);
// Trackers, cameras, Flippers, skimmers and tools that are neither allowed nor with their owner.
int unusual(int out[OtherBluetooth]);
// Hacking gadgets nearby that aren't allowed, and whoever attacked in the last half hour. Each counts once.
int hackers();
// Every Bluetooth device close by, whatever its type.
int bluetooth();
// The two big counters on the home screen, evened out so they don't jump about.
void steady(int& bluetooth, int& networks);
// Whether this Bluetooth record is only another address of one already there.
bool repeated(int record);
// Empties the counters and lists. They fill up again as devices are heard. Detection, lists and points don't notice.
void clear();
// Everything that was found and is not on the card's list yet, whatever it is. fn returns false when it has no more room.
void unnoted(bool (*fn)(const Item& i));
// Rows of a group from number start on: close by first, then those that say what they are, then the strongest. Returns how many there were.
// Devices nobody can tell apart share a row. kin: list just those of one such row.
int page(Group g, int start, Item* out, int want, uint32_t kin = 0);
int rows(Group g, uint32_t kin = 0);
// Also finds what went quiet up to five minutes ago.
bool find(const mc::Mac& m, Item& out);
}
