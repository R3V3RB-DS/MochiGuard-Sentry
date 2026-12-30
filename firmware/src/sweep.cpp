#include "sweep.h"

#include <Arduino.h>

#include "app.h"
#include "lan.h"
#include "radio.h"

namespace sweep {

using namespace mc;

static int at = -1;
static uint32_t began = 0, signs = 0, doneAt = 0;
static bool asked = false, ended = false, any = false;
static Result r;
// The longest each step may take, and about how long it normally does.
static const uint32_t kMost[] = {20000, 21000, 90000, 1000}, kUsual[] = {5000, 20000, 15000, 1000};

const char* stepName(int s) {
  static const char* const n[] = {"Every WiFi channel", "Bluetooth, trackers, skimmers", "Your home network", "Adding it all up"};
  return n[s >= 0 && s < StepCount ? s : 0];
}

static void go(int s, uint32_t now) { at = s; began = now; asked = false; }

void start() {
  if (at >= 0) return;
  r = Result();
  ended = false;
  signs = app.alerts.attackSigns();
  go(Networks, millis());
}
void cancel() { at = -1; }
bool running() { return at >= 0; }
int step() { return at; }
int percent() {
  if (at < 0) return 100;
  uint32_t before = 0, all = 0, now = millis() - began;
  for (int i = 0; i < StepCount; i++) { all += kUsual[i]; if (i < at) before += kUsual[i]; }
  return int((before + std::min(now, kUsual[at])) * 100 / all);
}
bool finished() { bool e = ended; ended = false; return e; }
bool recent() { return any && millis() - doneAt < 600000; }
const Result& result() { return r; }

static const char* routerTip() {
  const ApRecord* a = app.wifi.findAp(radio::connectedBssid());
  if (!a) return "";
  if (!a->sec.sae && !a->sec.rsn) return "Switch your router to WPA2 or WPA3";
  if (a->sec.wps) return "Turn WPS off on your router";
  if (!a->sec.pmfCapable && !a->sec.pmfRequired) return "Turn on protected frames (PMF)";
  return "";
}

static void finish(uint32_t now) {
  r.total = around::unusual(r.found);
  r.attacks = int(app.alerts.attackSigns() - signs);
  r.waiting = app.alerts.openCount();
  int n[around::GroupCount], far[around::GroupCount];
  around::count(n, far);
  r.networks = n[around::Networks] + far[around::Networks];
  r.bluetooth = around::bluetooth() + far[around::OtherBluetooth];
  r.devices = n[around::OnWifi];
  r.wifiTip = routerTip();
  if (r.clean()) app.alerts.allClear();
  at = -1;
  doneAt = now;
  ended = any = true;
}

void verdict(char* out, size_t cap) {
  if (r.clean()) snprintf(out, cap, "Nothing unusual. Checked %d networks, %d Bluetooth devices%s.", r.networks, r.bluetooth, r.home ? " and your home WiFi" : "");
  else if (r.attacks) snprintf(out, cap, "Signs of an attack while I looked. Open the log to see them.");
  else if (r.total) snprintf(out, cap, "%d thing%s worth a look. Allow the ones you know, and hunt the ones you don't.", r.total, r.total == 1 ? "" : "s");
  else snprintf(out, cap, "Nothing new, but an alert is still waiting for your answer.");
}

void tick(uint32_t now) {
  if (at < 0) return;
  uint32_t spent = now - began;
  bool late = spent > kMost[at];
  switch (at) {
    case Networks:
      // Another scan may be running, so ask again until this one starts.
      if (!asked) { if (!radio::scanning()) { radio::scan(); asked = radio::scanning(); } if (late) go(Bluetooth, now); }
      else if (!radio::scanning() || late) go(Bluetooth, now);
      break;
    case Bluetooth:
      if (!asked) { asked = true; if (!app.btOk) { go(Home, now); break; } app.startBluetoothScan(); }
      else if (spent > 20000) go(Home, now);
      break;
    case Home:
      if (!asked) {
        asked = true;
        if (!radio::online()) { go(Check, now); break; }
        r.home = true;
        app.startLanScan();
        app.lan.baitSent(now);
        lan::sendBait();
      } else if ((spent > 3000 && !app.lanScanning()) || late) go(Check, now);
      break;
    default:
      if (spent > 800) finish(now);
  }
}

}  // namespace sweep
