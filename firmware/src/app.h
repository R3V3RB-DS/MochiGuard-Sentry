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
};

struct App {
  Settings settings;
  mc::DeviceLists lists;
  mc::LogBook log;
  mc::Journal journal;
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
  // Extras open as heroes grow, or all at once with the grown-ups' code. Never used for alerts or safety advice.
  bool has(mc::Extra e) const { (void)e; return true; }
  bool hasTool(mc::Skill s) const { (void)s; return true; }
  const char* lockedText(mc::Extra e) const;
  const char* toolText(mc::Skill s) const;
  // Puts a hero on guard, or joins all three into Eclipse. Returns what to tell the person, and in ok whether it worked.
  const char* pickHero(mc::Hero h, bool& ok);
  const char* fuseHeroes(bool& ok);
  const char* pickPower(mc::Power p, bool& ok);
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
