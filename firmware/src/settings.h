// Everything MochiGuard remembers between restarts.
#pragma once
#include "core/team.h"
#include "core/journal.h"
#include "core/places.h"
#include "core/lists.h"
#include "core/logbook.h"
#include "core/pals.h"
#include "core/pet.h"

struct Settings {
  static constexpr uint32_t kVersion = 1;
  static constexpr uint8_t kAutoBoard = 0xFF;
  uint32_t version = kVersion;
  // Screen
  uint8_t board = kAutoBoard;
  uint8_t rotation = 1;
  bool invert = false, swapColours = false, mirror = false;
  uint8_t brightness = 200;
  bool hasTouchCal = false;
  uint16_t touchCal[8] = {0};
  // Setup
  bool setupDone = false;
  char ssid[33] = {0};
  char pass[65] = {0};
  uint8_t salt[16] = {0};
  uint8_t hash[32] = {0};
  // Sentry
  uint8_t sensitivity = 1;
  uint8_t trackerMinutes = 10;
  bool alertNew = true;
  uint32_t muted = 0;
  bool learned = false;       // finished learning the home network
  bool shield = false;        // insist on protected frames when the router can
  mc::Mac gateway;            // the router's address, learned once
  mc::Mac pinned;             // only join this access point, zero = any
  // Updates keep the saved settings, so add new ones only in a new block at the end, like this one.
  struct alignas(4) V4 {
    uint8_t sound = 1;        // 0 off, 1 red alerts, 2 every alert
    bool loud = true;
    bool huntTicks = true;    // tick faster as a fox hunt gets warmer
    bool quiet = false;       // quiet hours: silent and dim, except the screen on a red alert
    uint8_t quietFrom = 22, quietTo = 7;
    int16_t tzMinutes = 0;    // ahead of UTC, told by the phone
    bool noJoin = false;      // no-WiFi mode: listen only. ssid may still name a WiFi to watch over
    uint8_t spare[3] = {0};
  } v4;
  struct alignas(4) V7 {
    bool unlockAll = false;   // a grown-up typed the code: every feature is open, however young the heroes are
    uint8_t icing = 0;
    uint16_t best = 0;        // the best score in the mini game
  } v7;
  struct alignas(4) V18 {     // Sentry
    bool cat = true;          // the cat's own sounds. Off is "Alerts only"
    bool hidden = false;      // not seen by other Sentries
    bool noCar = false;       // from builds 21 to 28, not used any more
    uint8_t spare[5] = {0};
  } v18;
  struct alignas(4) V25 {
    char owner[16] = "";      // what the cat calls its person. Stays on this board: never sent to other Sentries, never in the log
  } v25;
  struct alignas(4) V27 {
    uint8_t age = 0;          // mc::Age: picks the words, and who to turn to. Stays here, like the name
    uint8_t diary = 0;        // 0 not asked yet, 1 on, 2 off. A child or teenager is always told and asked by the cat itself
    uint8_t asked = 0;        // it has asked by itself once
    uint8_t spare = 0;
    uint16_t day = 0;         // when it last asked how someone is, in days since 1970
    uint8_t spare2[2] = {0};
  } v27;
};

namespace store {
void savePals(const mc::Pals& p);
void loadPals(mc::Pals& p);
void savePlaces(const mc::Places& p);
void loadPlaces(mc::Places& p);
void load(Settings& s, mc::DeviceLists& lists, mc::MacSet<96>& known, mc::MacSet<12>& trusted, mc::LogBook& log, mc::Journal& journal, mc::Team& team);
void saveSettings(const Settings& s);
void saveLists(const mc::DeviceLists& lists);
void saveLog(const mc::LogBook& log);
void saveJournal(const mc::Journal& j);
void saveTeam(mc::Team& t);
void loadPet(mc::Pet& p);
void savePet(const mc::Pet& p);
void saveKnown(const mc::MacSet<96>& known);
void saveTrusted(const mc::MacSet<12>& trusted);
bool saveFailed();  // true if anything could not be saved since the last call
void wipe();

void setPassword(Settings& s, const char* password);
bool checkPassword(const Settings& s, const char* password);
}
