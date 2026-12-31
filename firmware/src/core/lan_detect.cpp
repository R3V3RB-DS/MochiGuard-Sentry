#include "lan_detect.h"

#include "camera_match.h"
#include "gadget.h"

namespace mc {

static uint16_t be16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }
static uint32_t be32(const uint8_t* p) {
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

void ipStr(uint32_t ip, char out[16]) {
  snprintf(out, 16, "%u.%u.%u.%u", unsigned(ip >> 24), unsigned(ip >> 16 & 255), unsigned(ip >> 8 & 255), unsigned(ip & 255));
}

// Reads a name out of a DNS message, following its shortcuts. Returns where the next part starts, or 0 when it is broken.
static size_t dnsName(const uint8_t* p, size_t n, size_t at, char* out, size_t cap) {
  size_t end = 0, len = 0;
  for (int steps = 0; steps < 40; steps++) {
    if (at >= n) return 0;
    uint8_t l = p[at];
    if ((l & 0xC0) == 0xC0) {
      if (at + 1 >= n) return 0;
      if (!end) end = at + 2;
      at = size_t(l & 63) << 8 | p[at + 1];
      continue;
    }
    if (l & 0xC0) return 0;
    if (!l) { if (cap) out[len] = 0; return end ? end : at + 1; }
    if (at + 1 + l > n) return 0;
    if (len && len + 1 < cap) out[len++] = '.';
    for (int i = 0; i < l && len + 1 < cap; i++) out[len++] = char(p[at + 1 + size_t(i)]);
    at += 1 + size_t(l);
  }
  return 0;
}

// The name of the device that sent this answer, such as "Kitchen-iPad". Answers about other devices don't count.
static bool ownName(const uint8_t* p, size_t n, uint32_t srcIp, char out[24]) {
  if (n < 12 || !(p[2] & 0x80)) return false;
  int asked = be16(p + 4), records = be16(p + 6) + be16(p + 8) + be16(p + 10);
  char name[64], reverse[40];
  snprintf(reverse, sizeof(reverse), "%u.%u.%u.%u.in-addr.arpa", unsigned(srcIp & 255), unsigned(srcIp >> 8 & 255), unsigned(srcIp >> 16 & 255), unsigned(srcIp >> 24));
  size_t at = 12;
  if (asked > 4 || !srcIp) return false;
  while (asked--) { at = dnsName(p, n, at, name, sizeof(name)); if (!at || at + 4 > n) return false; at += 4; }
  for (int i = 0; i < records && i < 24; i++) {
    at = dnsName(p, n, at, name, sizeof(name));
    if (!at || at + 10 > n) return false;
    int type = be16(p + at);
    size_t len = be16(p + at + 8);
    at += 10;
    if (at + len > n) return false;
    bool mine = false;
    if (type == 1 && len == 4) mine = be32(p + at) == srcIp;
    else if (type == 12 && !strcmp(name, reverse)) mine = dnsName(p, n, at, name, sizeof(name)) != 0;
    if (mine) {
      size_t end = strcspn(name, ".");
      cleanText(out, 24, reinterpret_cast<const uint8_t*>(name), end);
      return out[0] != 0;
    }
    at += len;
  }
  return false;
}

size_t nameQuestion(uint32_t ip, uint8_t o[64]) {
  memset(o, 0, 12);
  o[5] = 1;
  size_t at = 12;
  auto part = [&](const char* s) { size_t l = strlen(s); o[at++] = uint8_t(l); memcpy(o + at, s, l); at += l; };
  char b[4];
  for (int i = 0; i < 4; i++) { snprintf(b, sizeof(b), "%u", unsigned(ip >> i * 8 & 255)); part(b); }
  part("in-addr"); part("arpa");
  const uint8_t tail[] = {0, 0, 12, 0, 1};  // a name, please
  memcpy(o + at, tail, 5);
  return at + 5;
}

void lanTitle(const LanHost& h, bool router, char* out, size_t cap) {
  if (h.name[0]) { snprintf(out, cap, "%s", h.name); return; }
  const char* cam = cameraMaker(h.mac);
  const char* brand = brandOf(h.mac);
  if (router) snprintf(out, cap, brand ? "Your router (%s)" : "Your router", brand);
  else if (cam) snprintf(out, cap, "%s camera", cam);
  else if (h.rtsp) snprintf(out, cap, "Streams video on your WiFi");
  else if (brand) snprintf(out, cap, "%s device", brand);
  else snprintf(out, cap, "%s", madeUp(h.mac) ? "Phone or laptop, private" : "Unknown maker");
}

bool parseLan(const uint8_t* p, size_t len, uint32_t myIp, LanRecord& r) {
  if (len < 14) return false;
  uint16_t type = be16(p + 12);
  const uint8_t* q = p + 14;
  size_t n = len - 14;
  r = LanRecord();
  r.src = Mac(p + 6);
  if (type == 0x0806) {
    if (n < 28 || be16(q) != 1 || be16(q + 2) != 0x0800) return false;
    r.kind = LanRecord::Arp;
    r.src = Mac(q + 8);  // who the message claims to be from
    r.srcIp = be32(q + 14);
    r.targetIp = be32(q + 24);
    return true;
  }
  if (type != 0x0800 || n < 20 || (q[0] >> 4) != 4) return false;
  size_t ihl = size_t(q[0] & 15) * 4;
  if (ihl < 20 || n < ihl + 8) return false;
  if (be16(q + 6) & 0x1FFF) return false;  // later fragment, no ports
  r.srcIp = be32(q + 12);
  uint32_t dst = be32(q + 16);
  const uint8_t* t = q + ihl;
  uint16_t sport = be16(t), dport = be16(t + 2);
  if (q[9] == 17) {
    if (sport == 67 && dport == 68) { r.kind = LanRecord::DhcpOffer; return true; }
    if (sport == 68 && dport == 67) {
      if (n < ihl + 8 + 34 || t[8] != 1) return false;
      r.kind = LanRecord::DhcpAsk;
      r.src = Mac(t + 8 + 28);  // the device it claims to be asking for
      const uint8_t* o = t + 8;
      size_t have = n - ihl - 8;
      for (size_t i = 240; i + 1 < have && o[i] != 255;) {
        if (!o[i]) { i++; continue; }
        size_t l = o[i + 1];
        if (i + 2 + l > have) break;
        if (o[i] == 12) cleanText(r.name, sizeof(r.name), o + i + 2, l);
        i += 2 + l;
      }
      return true;
    }
    if (sport == 5353 && ownName(t + 8, n - ihl - 8, r.srcIp, r.name)) { r.kind = LanRecord::Named; return true; }
    if (sport == 5355 && dst == myIp) {
      if (n < ihl + 8 + 12 || !(t[10] & 0x80) || !be16(t + 14)) return false;  // only real answers
      r.kind = LanRecord::NameReply;
      return true;
    }
    // Replies to MochiGuard's own lookups come from low ports or go to high ones.
    if (dst != myIp || sport < 1024 || dport >= 49152) return false;
    r.kind = LanRecord::UdpProbe;
    r.port = dport;
    return true;
  }
  if (q[9] == 6) {
    if (dst != myIp || n < ihl + 14) return false;
    uint8_t flags = t[13];
    bool syn = (flags & 0x12) == 0x02;       // opening a connection
    bool odd = (flags & 0x16) == 0;          // stealth scans: no SYN, ACK or RST
    if (!syn && !odd) return false;
    r.kind = LanRecord::TcpProbe;
    r.port = dport;
    return true;
  }
  return false;
}

void LanDetector::reset() {
  for (LanHost& h : hosts_) h = LanHost();
  for (Prober& p : probers_) p = Prober();
}

void LanDetector::emit(Threat t, const LanRecord& r, const char* detail) {
  Event e;
  e.threat = t;
  e.source = Source::Lan;
  e.mac = r.src;
  snprintf(e.detail, sizeof(e.detail), "%s", detail);
  sink_.report(e);
}

LanDetector::Prober& LanDetector::prober(const Mac& m, uint32_t now) {
  Prober* victim = &probers_[0];
  for (Prober& p : probers_) {
    if (p.used && p.mac == m) { p.last = now; return p; }
    if (!p.used) { if (victim->used) victim = &p; }
    else if (victim->used && now - p.last > now - victim->last) victim = &p;
  }
  *victim = Prober();
  victim->used = true; victim->mac = m; victim->last = now;
  return *victim;
}

const LanHost* LanDetector::find(const Mac& m) const {
  for (const LanHost& h : hosts_) if (h.used && h.mac == m) return &h;
  return nullptr;
}

void LanDetector::touchHost(const LanRecord& r, uint32_t now) {
  if (r.srcIp == 0 || r.src.isMulticast() || r.src.isZero()) return;
  LanHost* slot = nullptr;
  for (LanHost& h : hosts_) if (h.used && h.mac == r.src) { slot = &h; break; }
  bool fresh = !slot;
  if (fresh) {
    slot = &hosts_[0];
    for (LanHost& h : hosts_) {
      if (!h.used) { slot = &h; break; }
      if (now - h.lastSeen > now - slot->lastSeen) slot = &h;
    }
    *slot = LanHost();
    slot->used = true; slot->mac = r.src; slot->born = now;
  }
  slot->ip = r.srcIp;
  slot->lastSeen = now;
  slot->hidden = false;
  if (r.kind == LanRecord::Named) memcpy(slot->name, r.name, sizeof(slot->name));
  if (!fresh) return;
  for (auto& e : early_) if (e.mac == r.src && !slot->name[0]) memcpy(slot->name, e.name, sizeof(slot->name));

  char d[72], ip[16];
  ipStr(r.srcIp, ip);
  const char* maker = cameraMaker(r.src);
  bool isNew = !known_.has(r.src);
  if (isNew) { known_.add(r.src); knownChanged_ = true; slot->fresh = !learning_; slot->tell = true; }
  if (maker) {
    snprintf(d, sizeof(d), "%s device on your WiFi at %s", maker, ip);
    emit(Threat::Camera, r, d);
  } else if (isNew && !learning_ && alertNew_) {
    char what[40];
    lanTitle(*slot, false, what, sizeof(what));
    snprintf(d, sizeof(d), "%s joined at %s", what, ip);
    emit(Threat::NewDevice, r, d);
  }
}

void LanDetector::onRecord(const LanRecord& r, uint32_t now) {
  if (r.src == myMac_) return;
  char d[72], ip[16];
  ipStr(r.srcIp, ip);
  if (r.kind == LanRecord::Arp && gwIp_ && r.srcIp == gwIp_) {
    if (gwMac_.isZero()) gwMac_ = r.src;
    else if (r.src != gwMac_) {
      snprintf(d, sizeof(d), "Claims to be your router at %s", ip);
      emit(Threat::ArpSpoof, r, d);
      return;  // do not record the impostor under the router's address
    }
  }
  if (r.kind == LanRecord::DhcpOffer) {
    if (r.srcIp != gwIp_ && r.src != gwMac_ && !gwMac_.isZero()) {
      snprintf(d, sizeof(d), "Network settings offered from %s", ip);
      emit(Threat::RogueDhcp, r, d);
    }
    return;
  }
  if (r.kind == LanRecord::DhcpAsk) {
    if (r.name[0]) {
      LanHost* h = const_cast<LanHost*>(find(r.src));
      if (h) memcpy(h->name, r.name, sizeof(h->name));
      else { early_[nextEarly_].mac = r.src; memcpy(early_[nextEarly_].name, r.name, sizeof(r.name)); nextEarly_ = (nextEarly_ + 1) % 4; }
    }
    static const int kLimit[] = {40, 30, 20};
    int n = askers_.add(fnv1a(r.src.b, 6), now, 10000);
    if (n >= kLimit[int(sens_)]) {
      snprintf(d, sizeof(d), "%d devices asked for an address in 10 seconds", n);
      LanRecord none;
      emit(Threat::DhcpStarve, none, d);
      askers_.clear();
    }
    return;
  }
  touchHost(r, now);
  if (r.kind == LanRecord::Named) return;
  if (r.kind == LanRecord::NameReply) {
    if (!baited_ || now - baitAt_ > 5000) return;
    baited_ = false;
    snprintf(d, sizeof(d), "%s answered to a made-up computer name", ip);
    emit(Threat::NamePoison, r, d);
    return;
  }
  if (r.kind == LanRecord::Arp) {
    // Routers look up every device as part of their job.
    if (r.src == gwMac_ || r.targetIp == r.srcIp) return;
    static const int kLimit[] = {32, 24, 16};
    Prober& p = prober(r.src, now);
    int n = p.targets.add(r.targetIp, now, 10000);
    if (n >= kLimit[int(sens_)]) {
      snprintf(d, sizeof(d), "%s looked for %d devices in 10 seconds", ip, n);
      emit(Threat::NetSweep, r, d);
      p.targets.clear();
    }
    return;
  }
  static const int kLimit[] = {12, 8, 5};
  Prober& p = prober(r.src, now);
  int n = p.ports.add(uint32_t(r.kind) << 16 | r.port, now, 60000);
  if (n >= kLimit[int(sens_)]) {
    snprintf(d, sizeof(d), "%s tried %d ports in a minute", ip, n);
    emit(Threat::PortScan, r, d);
    p.ports.clear();
  }
}

}  // namespace mc
