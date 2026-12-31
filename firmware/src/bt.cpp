#include "bt.h"

#include <Arduino.h>
#include <esp_bt.h>
#include <esp_heap_caps.h>
#include <esp_random.h>

#include "core/hci.h"

// Tells the Arduino core to keep the memory the Bluetooth radio needs.
bool btInUse() { return true; }

namespace bt {

using namespace mc;

// The Bluetooth radio crashes the whole board if it runs out of memory while
// starting, so do not try without room to spare.
static constexpr size_t kNeedFree = 60000, kNeedBlock = 24000, kKeepFree = 30000;

static QueueHandle_t q;
static bool ready = false, focused = false, asking = false;
static uint32_t nextAsk = 0;
static volatile bool inquiring = false, naming = false;
static volatile uint32_t heardAt = 0;
static uint32_t nextInquiry = 0, inquirySince = 0, namingSince = 0;

// Commands wait here, because the chip takes one at a time.
static HciCommand waiting[12];
static int head = 0, count = 0;
static volatile uint16_t pending = 0;
static volatile uint16_t failed = 0;
static uint32_t sentAt = 0;

// Old serial modules only give their name when asked, so remember who to ask.
static Mac toName[8];
static volatile int nToName = 0;
static Mac asked[16];
static int nAsked = 0;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static void push(const Mac& m, bool classic, bool priv, uint32_t cls, int8_t rssi, const uint8_t* data, size_t n) {
  Seen s;
  s.mac = m; s.classic = classic; s.rssi = rssi; s.privateAddress = priv; s.deviceClass = cls;
  s.len = uint8_t(std::min(n, sizeof(s.data) - 1));
  if (data) memcpy(s.data, data, s.len);
  xQueueSend(q, &s, 0);
}

// These run inside the Bluetooth driver, so they only copy and queue.
struct Listener : HciSink {
  void onDone(uint16_t opcode, uint8_t status) override {
    if (status) failed = opcode;
    if (opcode == pending) pending = 0;
    if (status && opcode == 0x0401) inquiring = false;
    if (status && opcode == 0x0419) naming = false;
  }
  void onAdvert(const Mac& m, bool priv, int8_t rssi, const uint8_t* d, size_t n) override { heardAt = millis(); push(m, false, priv, 0, rssi, d, n); }
  void onFound(const Mac& m, uint32_t cls, int8_t rssi, const uint8_t* name, size_t n) override {
    push(m, true, false, cls, rssi, name, n);
    if (name) return;
    portENTER_CRITICAL(&mux);
    bool known = false;
    for (int i = 0; i < nAsked && i < 16; i++) known |= asked[i] == m;
    for (int i = 0; i < nToName; i++) known |= toName[i] == m;
    if (!known && nToName < 8) { toName[nToName] = m; nToName = nToName + 1; }
    portEXIT_CRITICAL(&mux);
  }
  void onName(const Mac& m, bool ok, const uint8_t* name, size_t n) override {
    if (ok) push(m, true, false, 0, 0, name, n);
    naming = false;
  }
  void onInquiryEnd() override { inquiring = false; }
};
static Listener listener;

static int fromChip(uint8_t* data, uint16_t len) { parseHci(data, len, listener); return 0; }
static void chipReady() {}

static void send(const HciCommand& c) {
  if (count == 12) return;
  waiting[(head + count) % 12] = c;
  count++;
}

static void pump() {
  if (pending) {
    if (millis() - sentAt < 2000) return;
    Serial.printf("[bt] no answer to command %04x\n", pending);
    pending = 0;
  }
  if (failed) { Serial.printf("[bt] command %04x refused\n", failed); failed = 0; }
  if (!count || !esp_vhci_host_check_send_available()) return;
  HciCommand c = waiting[head];
  head = (head + 1) % 12;
  count--;
  pending = uint16_t(c.bytes[1] | c.bytes[2] << 8);
  sentAt = millis();
  esp_vhci_host_send_packet(c.bytes, c.len);
}

static bool trailing = false;
static void applyScan() {
  send(hciScanEnable(false));
  // Bluetooth and WiFi share one radio. Out of every 100 ms, listen for 75 ms or 45 ms: tags speak only every 2 seconds, and
  // other people measured that WiFi attacks stay easy to hear at this share. Now and then devices are also asked for
  // their name, which many give only when asked.
  send(hciScanParams(focused || asking, 0xA0, trailing ? 0x90 : focused ? 0x78 : 0x48));
  send(hciScanEnable(true));
}

// What other Sentries hear. It only goes out while the person wants to be seen by them.
static uint8_t words[27];
static bool shouting = false, shoutQuick = false, told = true;   // told: the chip knows about the newest words
static bool shoutsNow = false, quickNow = false;
void shout(const uint8_t* what, bool quick) {
  bool on = what != nullptr;
  if (on == shouting && quick == shoutQuick && (!on || !memcmp(words, what, sizeof(words)))) return;
  shouting = on; shoutQuick = quick; told = false;
  if (on) memcpy(words, what, sizeof(words));
}
static void passOn() {
  if (told || count > 4) return;
  told = true;
  if (shoutsNow && (!shouting || quickNow != shoutQuick)) { send(hciShoutEnable(false)); shoutsNow = false; }
  if (!shouting) return;
  if (!shoutsNow) {
    uint8_t r[6];
    esp_fill_random(r, 6);
    send(hciScanEnable(false));  // the address can only be set while the chip isn't listening
    send(hciOwnAddress(r));
    send(hciScanEnable(true));
    send(hciShoutParams(shoutQuick ? 160 : 1600));
  }
  send(hciShoutData(words, sizeof(words)));
  if (!shoutsNow) { send(hciShoutEnable(true)); shoutsNow = true; quickNow = shoutQuick; }
}

// Apart from that, the chip stays hidden unless told otherwise.
static void startListening() {
  send(hciReset());
  send(hciEventMask());
  send(hciInquiryWithNames());
  applyScan();
  shoutsNow = false; told = !shouting;
  heardAt = millis();
}

bool begin() {
  if (ready) return true;
  size_t room = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (room < kNeedFree || block < kNeedBlock) {
    Serial.printf("[bt] not started, only %u bytes free (largest %u)\n", unsigned(room), unsigned(block));
    return false;
  }
  if (!q) q = xQueueCreate(32, sizeof(Seen));
  if (!q || !btStart()) return false;
  room = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (room < kKeepFree) {  // the setup page and network code need this much
    Serial.printf("[bt] turned off again, it left only %u bytes\n", unsigned(room));
    btStop();
    return false;
  }
  static const esp_vhci_host_callback_t callbacks = {chipReady, fromChip};
  if (esp_vhci_host_register_callback(&callbacks) != ESP_OK) return false;
  startListening();
  nextInquiry = millis() + 20000;
  ready = true;
  return true;
}

void end() { if (ready) { ready = false; btStop(); } }

void focus(bool on) {
  if (!ready || focused == on) return;
  focused = on;
  applyScan();
}

void trail(bool on) {
  if (trailing == on) return;
  trailing = on;
  if (ready) applyScan();
}

void tick() {
  if (!ready) return;
  pump();
  passOn();
  uint32_t now = millis();
  if (naming && now - namingSince > 8000) naming = false;
  if (inquiring && now - inquirySince > 12000) inquiring = false;
  if (!focused && int32_t(now - nextAsk) >= 0) {
    asking = !asking;
    nextAsk = now + (asking ? 12000 : 48000);
    applyScan();
  }
  // Three minutes without a single message: perhaps nobody is around, perhaps the chip got stuck. Starting it afresh does no harm.
  if (!count && now - heardAt > 180000 && now - heardAt < 0x80000000u) {
    Serial.println("[bt] silence, starting afresh");
    inquiring = false; naming = false;
    startListening();
  }
  if (inquiring || naming || count || trailing) return;
  Mac m;
  bool have = false;
  portENTER_CRITICAL(&mux);
  if (nToName) {
    m = toName[nToName - 1];
    nToName = nToName - 1;
    asked[nAsked % 16] = m;
    nAsked = nAsked < 1000 ? nAsked + 1 : 16;
    have = true;
  }
  portEXIT_CRITICAL(&mux);
  if (have) {
    naming = true; namingSince = now;
    send(hciAskName(m));
  } else if (int32_t(now - nextInquiry) >= 0) {
    nextInquiry = now + (focused ? 15000 : 45000);
    inquiring = true; inquirySince = now;
    send(hciInquiry(4));
  }
}

bool next(Seen& s) { return ready && xQueueReceive(q, &s, 0) == pdTRUE; }

}  // namespace bt
