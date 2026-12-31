#include "name.h"
#include "guide.h"
#include "words.h"

namespace mc {

const char* const kPartNames[4] = {"What is it?", "How does it work?", "Why does it matter?", "Stay safe"};

// The lessons themselves are in words/lessons.txt.
static const Lesson kLessons[] = {
  {"WiFi networks", false},
  {"Bluetooth gadgets", false},
  {"Tracking tags", false},
  {"Cameras", false},
  {"Camera glasses", false},
  {"Number plate cameras", false},
  {"Flipper Zero", false},
  {"Card skimmers", false},
  {"New device", false},
  {"Pwnagotchi", false},
  {"WiFi attack tools", false},
  {"WiFi knock-off", true},
  {"WiFi attack nearby", true},
  {"Fake copy of your WiFi", true},
  {"Cloned router", true},
  {"Trap hotspot", true},
  {"Fake network flood", true},
  {"Router flood", true},
  {"Port scan", true},
  {"Network sweep", true},
  {"Router impostor", true},
  {"Rogue address server", true},
  {"Bluetooth pop-up flood", true},
  {"Address flood", true},
  {"Password trap", true},
  {"WiFi password theft", true},
  {"Bluetooth keyboard trick", true},
  {"Pairing mode", false},
};
static_assert(sizeof(kLessons) / sizeof(kLessons[0]) == size_t(Topic::Count), "one lesson per topic");
static_assert(size_t(Topic::Count) <= 32, "one bit each");

const Lesson& lesson(Topic t) { size_t i = size_t(t); return kLessons[i < size_t(Topic::Count) ? i : 0]; }

bool LessonText::load(Topic t) {
  const char* f[10];
  const bool ok = t < Topic::Count && words::open() && words::fields(words::Group::Lesson, int(t), text_, sizeof(text_), f, 10);
  if (!ok) for (const char*& p : f) p = "The lessons are on the memory card, in the file words.pak. Put the card in, then try again.";
  for (int i = 0; i < 4; i++) part[i] = f[i];
  question = f[4];
  for (int i = 0; i < 3; i++) answer[i] = ok ? f[5 + i] : "";
  because = f[8];
  right = ok ? f[9][0] - '0' : 0;
  return ok;
}

Topic topicOf(Threat t) {
  static const Topic of[] = {
    Topic::Deauth, Topic::DeauthNearby, Topic::EvilTwin, Topic::ClonedAp, Topic::Karma, Topic::BeaconFlood, Topic::AuthFlood,
    Topic::Pwnagotchi, Topic::PortScan, Topic::NetSweep, Topic::ArpSpoof, Topic::RogueDhcp, Topic::NewDevice, Topic::Cameras,
    Topic::Trackers, Topic::Skimmer, Topic::BleSpam, Topic::Flipper, Topic::Count, Topic::Tools, Topic::DhcpStarve,
    Topic::NamePoison, Topic::WifiTheft, Topic::EvilTwin, Topic::Keyboard, Topic::Pairing, Topic::Trackers};
  static_assert(sizeof(of) / sizeof(of[0]) == size_t(Threat::Count), "every threat is listed");
  return t < Threat::Count ? of[size_t(t)] : Topic::Count;
}

}  // namespace mc
