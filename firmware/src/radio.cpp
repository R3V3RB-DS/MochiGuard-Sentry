#include "radio.h"

#include <WiFi.h>
#include <esp_wifi.h>

// WiFi may keep up to 32 messages of 1.6 KB each, more than there is room for next to the pictures. A quick listener needs far fewer.
// This stands in for the driver's own function, see build_flags in platformio.ini.
extern "C" esp_err_t __real_esp_wifi_init(const wifi_init_config_t* c);
extern "C" esp_err_t __wrap_esp_wifi_init(const wifi_init_config_t* c) {
  wifi_init_config_t mine = *c;
  mine.dynamic_rx_buf_num = 14;
  mine.dynamic_tx_buf_num = 14;
  return __real_esp_wifi_init(&mine);
}

namespace radio {

using namespace mc;

static QueueHandle_t q;
static volatile uint32_t lost = 0, frames = 0;
static Settings cfg;
static bool wantJoin = false, apOpen = false, bgScan = true, scanBusy = false;
static volatile bool gotIp = false;
static uint8_t failures = 0;
static uint32_t nextTry = 0, tryStarted = 0, nextHop = 0, nextScan = 60000, scanStarted = 0;
static bool trying = false;
static uint8_t hop = 1, liked = 0;
static bool atLiked = false, road = false;
static uint32_t lastLinger = 0;
static bool gentle = false;

static uint8_t prey[6];
static volatile bool hunting = false;
static volatile int8_t heardPrey = 0;

// Runs inside the WiFi driver, so it only parses and queues.
static void IRAM_ATTR onPacket(void* buf, wifi_promiscuous_pkt_type_t type) {
  auto* p = static_cast<wifi_promiscuous_pkt_t*>(buf);
  if (hunting && p->rx_ctrl.sig_len >= 28 && !memcmp(p->payload + 10, prey, 6)) heardPrey = int8_t(p->rx_ctrl.rssi);
  if (type != WIFI_PKT_MGMT) return;
  frames = frames + 1;
  int len = int(p->rx_ctrl.sig_len) - 4;
  if (len < 24 || p->rx_ctrl.rx_state != 0) return;
  MgmtFrame f;
  if (!parseMgmt(p->payload, size_t(len), int8_t(p->rx_ctrl.rssi), uint8_t(p->rx_ctrl.channel), f)) return;
  // Keep room for attack frames when a flood of beacons arrives.
  bool beacon = f.subtype == SubBeacon || f.subtype == SubProbeResp;
  if (beacon && uxQueueSpacesAvailable(q) < 12) { lost = lost + 1; return; }
  if (xQueueSend(q, &f, 0) != pdTRUE) lost = lost + 1;
}

static void listen() {
  wifi_promiscuous_filter_t flt = {};
  flt.filter_mask = hunting ? WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA : WIFI_PROMIS_FILTER_MASK_MGMT;
  esp_wifi_set_promiscuous_filter(&flt);
  esp_wifi_set_promiscuous_rx_cb(onPacket);
  esp_wifi_set_promiscuous(true);
}

void begin(const char* name, bool weak) {
  gentle = weak;
  q = xQueueCreate(48, sizeof(MgmtFrame));
#ifdef SENTRY_EMULATOR
  return;  // it has no radio
#endif
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.setHostname(name);
  WiFi.onEvent([](arduino_event_id_t e, arduino_event_info_t) {
    if (e == ARDUINO_EVENT_WIFI_STA_GOT_IP) gotIp = true;
    if (e == ARDUINO_EVENT_WIFI_STA_DISCONNECTED || e == ARDUINO_EVENT_WIFI_STA_LOST_IP) gotIp = false;
  });
  WiFi.mode(WIFI_STA);
  if (gentle) WiFi.setTxPower(WIFI_POWER_8_5dBm);
  listen();
}

void join(const Settings& s) {
  cfg = s;
  wantJoin = s.ssid[0] != 0 && !s.v4.noJoin;
  failures = 0;
  if (gotIp || trying) WiFi.disconnect(false, false);
  gotIp = false;
  trying = false;
  nextTry = millis() + 300;
}

void end() { wantJoin = false; esp_wifi_set_promiscuous(false); WiFi.mode(WIFI_OFF); }
void leave() { wantJoin = false; trying = false; WiFi.disconnect(false, false); gotIp = false; }
bool online() { return gotIp; }
bool everFailed() { return wantJoin && !gotIp && failures >= 2; }
uint8_t channel() {
  // During a scan the radio is briefly somewhere else, so ask which channel the router is on.
  wifi_ap_record_t ap;
  if (gotIp && esp_wifi_sta_get_ap_info(&ap) == ESP_OK && ap.primary) return ap.primary;
  uint8_t ch = 0; wifi_second_chan_t s;
  esp_wifi_get_channel(&ch, &s);
  return ch;
}
Mac connectedBssid() {
  wifi_ap_record_t ap;
  if (gotIp && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) return Mac(ap.bssid);
  return Mac();
}

static void startJoin(uint32_t now) {
  // Never fall back to weaker security than the network was set up with.
  WiFi.setMinSecurity(cfg.pass[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN);
  bool pin = !cfg.pinned.isZero();
  WiFi.begin(cfg.ssid, cfg.pass[0] ? cfg.pass : nullptr, 0, pin ? cfg.pinned.b : nullptr, false);
  wifi_config_t c;
  if (esp_wifi_get_config(WIFI_IF_STA, &c) == ESP_OK) {
    c.sta.pmf_cfg.capable = true;
    // Give up on insisting after a few failures, so MochiGuard is not locked out.
    c.sta.pmf_cfg.required = cfg.shield && failures < 3;
    esp_wifi_set_config(WIFI_IF_STA, &c);
  }
  esp_wifi_connect();
  trying = true;
  tryStarted = now;
}

void tick() {
#ifdef SENTRY_EMULATOR
  return;
#endif
  uint32_t now = millis();
  if (gotIp) { trying = false; failures = 0; nextTry = nextHop = now; }
  else if (wantJoin && !scanBusy) {
    if (trying && now - tryStarted > 12000) {
      trying = false;
      if (failures < 255) failures++;
      WiFi.disconnect(false, false);
      nextTry = now + (failures < 4 ? 1000 : 15000);
    }
    if (!trying && int32_t(now - nextTry) >= 0) startJoin(now);
  }

  if (scanBusy) {
    int r = WiFi.scanComplete();
    // Results are not read here: the same beacons already reached onPacket.
    if (r >= 0 || r == WIFI_SCAN_FAILED || now - scanStarted > 15000) {
      WiFi.scanDelete();
      scanBusy = false;
      nextScan = now + 60000;
      listen();
    }
  } else if (bgScan && !trying && int32_t(now - nextScan) >= 0) {
    scan();
  }

  // Somewhere there is always a network to hear. After two minutes of nothing, start listening afresh.
  static uint32_t counted = 0, heardAt = 0;
  if (frames != counted || scanBusy || trying || apOpen) { counted = frames; heardAt = now; }
  else if (now - heardAt > 120000) {
    heardAt = now;
    Serial.println("[wifi] silence, listening afresh");
    esp_wifi_set_promiscuous(false);
    listen();
  }

  // With no network to stay on, walk through the channels.
  if (!gotIp && !trying && !apOpen && !scanBusy && int32_t(now - nextHop) >= 0) {
    atLiked = (liked || road) && !atLiked;
    if (road && atLiked) liked = liked == 1 ? 6 : liked == 6 ? 11 : 1;
    if (!atLiked) hop = uint8_t(hop % 13 + 1);
    esp_wifi_set_channel(atLiked ? liked : hop, WIFI_SECOND_CHAN_NONE);
    nextHop = now + 350;
  }
}

bool next(MgmtFrame& out) { return xQueueReceive(q, &out, 0) == pdTRUE; }
uint32_t dropped() { return lost; }

void openHotspot(const char* name, const char* key) {
  WiFi.mode(WIFI_AP_STA);
  IPAddress ip(4, 3, 2, 1);
  WiFi.softAPConfig(ip, ip, IPAddress(255, 255, 255, 0));
  WiFi.softAP(name, key, gotIp ? channel() : 1, 0, 2);
  if (gentle) WiFi.setTxPower(WIFI_POWER_8_5dBm);
  apOpen = true;
  listen();
}

void closeHotspot() {
  if (!apOpen) return;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOpen = false;
  listen();
}
bool hotspotOpen() { return apOpen; }
int hotspotClients() { return apOpen ? WiFi.softAPgetStationNum() : 0; }

void scan() {
#ifdef SENTRY_EMULATOR
  return;
#endif
  if (scanBusy || trying) return;
  scanBusy = WiFi.scanNetworks(true, true, false, 120) != WIFI_SCAN_FAILED;
  scanStarted = millis();
  if (!scanBusy) nextScan = scanStarted + 10000;
}
void scanChannel(uint8_t ch, const Mac& bssid) {
#ifdef SENTRY_EMULATOR
  return;
#endif
  if (scanBusy || trying) return;
  scanBusy = WiFi.scanNetworks(true, true, false, 120, ch, nullptr, bssid.b) != WIFI_SCAN_FAILED;
  scanStarted = millis();
}
bool scanning() { return scanBusy; }
void follow(const Mac& m) {
  hunting = false;
  memcpy(prey, m.b, 6);
  heardPrey = 0;
  hunting = !m.isZero();
  listen();
}
int8_t followed() { int8_t r = heardPrey; heardPrey = 0; return r; }
void allowBackgroundScan(bool on) { bgScan = on; }
void favourite(uint8_t ch) { if (!road) liked = ch <= 13 ? ch : 0; }
void roadside(bool on) { if (road && !on) liked = 0; road = on; }
bool roaming() { return !gotIp && !trying && !apOpen && !scanBusy; }
void linger() {
  uint32_t now = millis();
  if (now - lastLinger < 10000) return;  // or a noisy channel would hide all the others
  lastLinger = now;
  nextHop = now + 3000;
}

}  // namespace radio
