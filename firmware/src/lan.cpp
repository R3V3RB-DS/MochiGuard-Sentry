#include "lan.h"

#include <WiFi.h>
#include <esp_netif_net_stack.h>
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include <lwip/sockets.h>
#include <lwip/tcpip.h>

namespace lan {

using namespace mc;

static QueueHandle_t q;
static netif_input_fn original = nullptr;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static Mac blocked[DeviceLists::kMax];
static int nBlocked = 0;
static uint32_t gwIp = 0;
static Mac gwMac;
static volatile uint32_t self = 0;
static volatile uint32_t drops = 0;
static uint32_t sweepNext = 0, sweepEnd = 0, sweepAt = 0;

static bool isBlocked(const Mac& m) {
  bool hit = false;
  portENTER_CRITICAL(&mux);
  for (int i = 0; i < nBlocked && !hit; i++) hit = blocked[i] == m;
  portEXIT_CRITICAL(&mux);
  return hit;
}

// Every packet from your WiFi passes here before the network code sees it.
static err_t filter(struct pbuf* p, struct netif* n) {
  if (p->len >= 14) {
    const uint8_t* d = static_cast<const uint8_t*>(p->payload);
    LanRecord r;
    bool useful = parseLan(d, p->len, self, r);
    if (useful) xQueueSend(q, &r, 0);
    bool drop = isBlocked(Mac(d + 6));
    if (!drop && useful && r.kind == LanRecord::Arp) {
      portENTER_CRITICAL(&mux);
      bool impostor = gwIp && r.srcIp == gwIp && !gwMac.isZero() && r.src != gwMac;
      portEXIT_CRITICAL(&mux);
      drop = impostor || isBlocked(r.src);
    }
    if (drop) { drops = drops + 1; pbuf_free(p); return ERR_OK; }
  }
  return original(p, n);
}

static uint32_t host(const IPAddress& a) {
  return uint32_t(a[0]) << 24 | uint32_t(a[1]) << 16 | uint32_t(a[2]) << 8 | a[3];
}

void begin() { q = xQueueCreate(48, sizeof(LanRecord)); }

static struct netif* station() {
  esp_netif_t* e = WiFi.STA.netif();
  return e ? static_cast<struct netif*>(esp_netif_get_netif_impl(e)) : nullptr;
}

struct SweepBatch { struct netif* n; uint32_t from; int count; };
static void sendBatch(void* arg) {
  auto* b = static_cast<SweepBatch*>(arg);
  for (int i = 0; i < b->count; i++) {
    ip4_addr_t a; a.addr = lwip_htonl(b->from + uint32_t(i));
    etharp_request(b->n, &a);
  }
  delete b;
}

void tick(bool online) {
  if (!online) { self = 0; sweepNext = sweepEnd = 0; return; }
  self = host(WiFi.localIP());
  struct netif* n = station();
  if (!n) return;
  if (n->input != filter) { original = n->input; n->input = filter; }
  uint32_t now = millis();
  if (sweepNext < sweepEnd && now - sweepAt > 60) {
    sweepAt = now;
    int c = int(std::min<uint32_t>(4, sweepEnd - sweepNext));
    auto* b = new SweepBatch{n, sweepNext, c};
    if (tcpip_callback(sendBatch, b) != ERR_OK) delete b;
    else sweepNext += uint32_t(c);
  }
}

bool next(LanRecord& r) { return xQueueReceive(q, &r, 0) == pdTRUE; }

void setBlocked(const DeviceLists& l) {
  portENTER_CRITICAL(&mux);
  nBlocked = 0;
  for (int i = 0; i < l.size(); i++) if (l.at(i).kind == ListKind::Block) blocked[nBlocked++] = l.at(i).mac;
  portEXIT_CRITICAL(&mux);
}
void setGateway(uint32_t ip, const Mac& m) {
  portENTER_CRITICAL(&mux);
  gwIp = ip; gwMac = m;
  portEXIT_CRITICAL(&mux);
}
uint32_t blockedCount() { return drops; }
uint32_t myIp() { return self; }
uint32_t gatewayIp() { return host(WiFi.gatewayIP()); }

// Only an attacker's tool answers for a random name. This is an ordinary lookup, sent every few minutes.
void sendBait() {
  uint8_t p[12 + 1 + 9 + 1 + 4] = {0};
  uint32_t r = esp_random();
  p[0] = uint8_t(r); p[1] = uint8_t(r >> 8);
  p[5] = 1;   // one question
  p[12] = 9;  // letters in the name
  for (int i = 0; i < 9; i++) p[13 + i] = uint8_t('a' + esp_random() % 26);
  p[24] = 1;  // an IPv4 address
  p[26] = 1;  // on the internet
  NetworkUDP udp;
  if (!udp.begin(uint16_t(49152 + r % 8000))) return;
  if (udp.beginPacket(IPAddress(224, 0, 0, 252), 5355)) { udp.write(p, sizeof(p)); udp.endPacket(); }
  udp.stop();
}

void range(uint32_t& from, uint32_t& to) {
  uint32_t mask = host(WiFi.subnetMask()), me = host(WiFi.localIP());
  if (mask < 0xFFFFFF00u) mask = 0xFFFFFF00u;  // at most the 254 nearest addresses
  from = (me & mask) + 1;
  to = (me | ~mask) - 1;
}
void startSweep() {
  if (!host(WiFi.localIP())) return;
  range(sweepNext, sweepEnd);
  sweepEnd++;
}
bool sweeping() { return sweepNext < sweepEnd; }

void ask(uint32_t ip) {
  struct netif* n = station();
  if (!n || !ip) return;
  auto* b = new SweepBatch{n, ip, 1};
  if (tcpip_callback(sendBatch, b) != ERR_OK) delete b;
}

void askName(uint32_t ip) {
  uint8_t p[64];
  size_t n = nameQuestion(ip, p);
  NetworkUDP udp;
  if (!udp.begin(uint16_t(49152 + esp_random() % 8000))) return;
  if (udp.beginPacket(IPAddress(uint8_t(ip >> 24), uint8_t(ip >> 16), uint8_t(ip >> 8), uint8_t(ip)), 5353)) { udp.write(p, n); udp.endPacket(); }
  udp.stop();
}

// Knocks without ever waiting, so that guarding carries on.
struct Knocker : NetCheck::Wire {
  int knock(uint32_t ip, uint16_t port) override {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return -1;
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
    sockaddr_in a = {};
    a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(ip);
    if (connect(s, reinterpret_cast<sockaddr*>(&a), sizeof(a)) < 0 && errno != EINPROGRESS) { ::close(s); return -1; }
    return s;
  }
  NetCheck::Answer answer(int s) override {
    fd_set w, e;
    FD_ZERO(&w); FD_SET(s, &w); FD_ZERO(&e); FD_SET(s, &e);
    timeval none = {0, 0};
    if (select(s + 1, nullptr, &w, &e, &none) <= 0) return NetCheck::Waiting;
    int err = 0;
    socklen_t n = sizeof(err);
    getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &n);
    if (!err) return NetCheck::Open;
    return err == ECONNREFUSED || err == ECONNRESET ? NetCheck::Shut : NetCheck::Failed;
  }
  void hangUp(int s) override { ::close(s); }
  void ask(uint32_t ip) override { lan::ask(ip); }
  bool roomy() override { return ESP.getFreeHeap() > 14000 && ESP.getMaxAllocHeap() > 5000; }
};
NetCheck::Wire& wire() { static Knocker k; return k; }

void checkCamera(LanHost& h) {
  NetworkClient c;
  IPAddress ip(uint8_t(h.ip >> 24), uint8_t(h.ip >> 16), uint8_t(h.ip >> 8), uint8_t(h.ip));
  h.rtsp = c.connect(ip, 554, 250);
  c.stop();
}

}  // namespace lan
