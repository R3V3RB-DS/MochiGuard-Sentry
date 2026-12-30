// The field guide: a short lesson and one question for everything MochiGuard can find. Written for children too,
// and about staying safe. It says what an attack does, never how to carry one out.
#pragma once
#include "types.h"

namespace mc {

// Saved progress holds these numbers, so add new topics just above Count. At most 32.
enum class Topic : uint8_t {
  Networks, Gadgets, Trackers, Cameras, Glasses, PlateCameras, Flipper, Skimmer, NewDevice, Pwnagotchi, Tools,
  Deauth, DeauthNearby, EvilTwin, ClonedAp, Karma, BeaconFlood, AuthFlood, PortScan, NetSweep, ArpSpoof, RogueDhcp,
  BleSpam, DhcpStarve, NamePoison, WifiTheft, Keyboard, Pairing,
  Count
};

struct Lesson {
  const char* title;
  bool attack;            // an attack, rather than a device or signal that is simply around
  const char* part[4];    // what it is, how it works, why it matters, how to stay safe
  const char* question;
  const char* answer[3];
  uint8_t right;
  const char* because;    // shown after answering
};
const Lesson& lesson(Topic t);
extern const char* const kPartNames[4];
Topic topicOf(Threat t);  // Count when there is no lesson for it

}  // namespace mc
