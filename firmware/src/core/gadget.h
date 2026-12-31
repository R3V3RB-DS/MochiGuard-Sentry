// Says what a device is when it does not give its name: from who made it, and from what it sends.
#pragma once
#include "types.h"

namespace mc {

// From vague to precise. A later message only ever makes the guess more precise.
enum class Gadget : uint8_t {
  None, Apple, Accessory, Computer, Phone, Android, ApplePhone, IPhone, WindowsPc, Xbox, Beacon, Watch, Audio, Headphones, Speaker, Tv, Remote, Keyboard, Mouse, Gamepad, Printer,
  Fitness, Health, Scale, Light, Lock, Sensor, Smart, Vehicle, Glasses, AppleTv, HomePod, AirPods, AirPodsPro, AirPodsMax, Beats, Drone, FindMyTag, LostAirPods, AirTag, Count
};
static constexpr uint16_t kNoMaker = 0xFFFF;

const char* gadgetName(Gadget g);
const char* makerName(uint16_t company);      // from the Bluetooth company number, "" when unknown or not looked up yet
uint16_t makerWanted();                       // a company whose name is only on the card, or kNoMaker
void makerFound(uint16_t company, const char* name);  // the answer, "" when it is not there either
uint16_t memberMaker(uint16_t uuid);          // the company behind a Bluetooth service number, or kNoMaker
const char* brandOf(const Mac& m);            // from the start of the address, nullptr when unknown or made up
inline bool madeUp(const Mac& m) { return m.b[0] & 2; }  // a private WiFi address, as phones use

struct Clues { Gadget what = Gadget::None; uint16_t maker = kNoMaker; };
// One field of a Bluetooth advertisement: its type and data.
void readClues(uint8_t type, const uint8_t* d, size_t n, Clues& c);
// Classic Bluetooth devices give a class number instead.
Gadget gadgetFromClass(uint32_t cod);
// Such as "Bose headphones", "iPhone, iPad or Mac" or "Samsung device". Empty when there is nothing to go on.
void describe(const Clues& c, const Mac& m, bool privateAddress, char* out, size_t cap);

}  // namespace mc
