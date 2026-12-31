// The pieces of MochiGuard that the screen and the web page share.
#pragma once
#include "core/alerts.h"
#include "core/ble_detect.h"
#include "core/team.h"
#include "core/lan_detect.h"
#include "core/wifi_detect.h"
#include "hero_art.h"
#include "screen.h"
#include "settings.h"

struct HuntTarget {
  mc::Source source = mc::Source::Ble;
  mc::Mac mac;
  uint8_t channel = 0;
  uint32_t ip = 0;      // for a device on your WiFi
  bool forged = false;  // follow the forged frames rather than the device named in them
  char name[40] = {0};
  bool tag = false;     // a tracker, which changes its address now and then
  int8_t last = 0;      // its signal before the hunt
  mc::BleKind kind = mc::BleKind::Other;
};

struct App {
  Settings settings;
  mc::DeviceLists lists;
  mc::LogBook log;
  mc::Journal journal;
  mc::Places places;  // where tags were heard
  mc::AlertCenter alerts{lists, log, journal};
  mc::WifiDetector wifi{alerts};
  mc::LanDetector lan{alerts};
  mc::BleDetector ble{alerts};
  mc::Team team;
  Screen screen;
  char apName[24] = {0};
  char apKey[16] = {0};
  int board = 0;
  bool btOk = false, btTried = false;
  bool camerasChecked = false;
  bool wiped = false;  // erased, so nothing may be saved before the restart

  void applySentrySettings();
  void listsChanged();
  // Puts a device on a list. Saved and blocked ones also go in the logbook. Returns false when full.
  bool keep(const mc::Event& e, mc::ListKind kind, const char* name, uint8_t flags);
  void forget(const mc::Mac& m);
  void clearLog();         // also what the home screen says happened last. Open alerts stay
  // Carries out a button press from the screen or the web page. Returns what to tell the person.
  const char* act(uint32_t alertId, mc::Action action);
  void startHunt(const HuntTarget& t);
  // Hunts a device heard in the last few minutes. False when it is not around.
  bool huntDevice(const mc::Mac& m);
  // Takes the grown-ups' code. It is printed in the README, so it only keeps small children out.
  bool grownUps(const char* code);
  art::Look look() const;
  void startLanScan();
  void startBluetoothScan();
  bool lanScanning() const;
  void useNewWifi();       // forget what was learned about the old network and join
  void testSound();
  void closePortalSoon(uint32_t ms);
  void restartSoon(uint32_t ms);
  void calibrateSoon();
  void powerOffSoon(uint32_t ms);
  void turnScreen();       // a quarter turn, straight away
};
extern App app;
const char* lowestDuring();  // what it was doing when the least memory was free
