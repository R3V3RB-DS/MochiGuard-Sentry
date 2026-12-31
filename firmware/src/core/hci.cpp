#include "hci.h"

namespace mc {

static HciCommand command(uint16_t opcode, const uint8_t* data, uint8_t len) {
  HciCommand c = {};
  c.bytes[0] = 0x01;
  c.bytes[1] = uint8_t(opcode);
  c.bytes[2] = uint8_t(opcode >> 8);
  c.bytes[3] = len;
  if (len) memcpy(c.bytes + 4, data, len);
  c.len = uint8_t(4 + len);
  return c;
}

HciCommand hciReset() { return command(0x0C03, nullptr, 0); }
HciCommand hciEventMask() {
  const uint8_t all[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xBF, 0x3D};
  return command(0x0C01, all, 8);
}
HciCommand hciInquiryWithNames() { const uint8_t d[1] = {2}; return command(0x0C45, d, 1); }
HciCommand hciScanParams(bool active, uint16_t interval, uint16_t window) {
  const uint8_t d[7] = {uint8_t(active), uint8_t(interval), uint8_t(interval >> 8), uint8_t(window), uint8_t(window >> 8), 0, 0};
  return command(0x200B, d, 7);
}
HciCommand hciScanEnable(bool on) { const uint8_t d[2] = {uint8_t(on), 0}; return command(0x200C, d, 2); }
HciCommand hciInquiry(uint8_t length) {
  const uint8_t d[5] = {0x33, 0x8B, 0x9E, length, 0};
  return command(0x0401, d, 5);
}
HciCommand hciAskName(const Mac& m) {
  uint8_t d[10] = {0};
  for (int i = 0; i < 6; i++) d[i] = m.b[5 - i];
  d[6] = 2;
  return command(0x0419, d, 10);
}

HciCommand hciOwnAddress(const uint8_t r[6]) {
  uint8_t d[6];
  memcpy(d, r, 6);
  d[5] |= 0xC0;  // marks it as made up
  return command(0x2005, d, 6);
}
HciCommand hciShoutParams(uint16_t interval) {
  // Type 3: nobody can connect or ask for more. Address type 1: the made-up one, so the board can't be recognised by it.
  const uint8_t d[15] = {uint8_t(interval), uint8_t(interval >> 8), uint8_t(interval + 32), uint8_t((interval + 32) >> 8), 3, 1, 0, 0, 0, 0, 0, 0, 0, 7, 0};
  return command(0x2006, d, 15);
}
HciCommand hciShoutData(const uint8_t* p, uint8_t len) {
  uint8_t d[32] = {0};
  if (len > 27) len = 27;
  d[0] = uint8_t(len + 4); d[1] = uint8_t(len + 3); d[2] = 0xFF; d[3] = 0xFF; d[4] = 0xFF;  // 0xFFFF: the company number for trying things out
  memcpy(d + 5, p, len);
  return command(0x2008, d, 32);
}
HciCommand hciShoutEnable(bool on) { const uint8_t d[1] = {uint8_t(on)}; return command(0x200A, d, 1); }

static Mac reversed(const uint8_t* p) {
  Mac m;
  for (int i = 0; i < 6; i++) m.b[i] = p[5 - i];
  return m;
}

static uint32_t three(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16; }

static size_t textLength(const uint8_t* p, size_t max) {
  size_t n = 0;
  while (n < max && p[n]) n++;
  return n;
}

void parseHci(const uint8_t* p, size_t n, HciSink& out) {
  if (n < 3 || p[0] != 0x04) return;
  uint8_t event = p[1];
  size_t len = p[2];
  p += 3; n -= 3;
  if (len > n) return;
  switch (event) {
    case 0x01: out.onInquiryEnd(); break;
    case 0x02:  // inquiry answer
      if (len >= 15 && p[0] == 1) out.onFound(reversed(p + 1), three(p + 10), 0, nullptr, 0);
      break;
    case 0x22:  // the same with signal strength
      if (len >= 15 && p[0] == 1) out.onFound(reversed(p + 1), three(p + 9), int8_t(p[14]), nullptr, 0);
      break;
    case 0x2F: {  // the same with a list of extra details
      if (len < 15) break;
      const uint8_t* name = nullptr;
      size_t nameLen = 0;
      for (size_t i = 15; i + 1 < len && p[i] && i + 1 + p[i] <= len; i += 1 + size_t(p[i]))
        if ((p[i + 1] == 0x08 || p[i + 1] == 0x09) && p[i] > 1) { name = p + i + 2; nameLen = size_t(p[i]) - 1; }
      out.onFound(reversed(p + 1), three(p + 9), int8_t(p[14]), name, nameLen);
      break;
    }
    case 0x07:  // reply to a name request
      if (len >= 7) out.onName(reversed(p + 1), p[0] == 0, p + 7, textLength(p + 7, len - 7));
      break;
    case 0x0E:  // command finished
      if (len >= 3) out.onDone(uint16_t(p[1] | p[2] << 8), len >= 4 ? p[3] : 0);
      break;
    case 0x0F:  // command accepted, answer follows later
      if (len >= 4) out.onDone(uint16_t(p[2] | p[3] << 8), p[0]);
      break;
    case 0x3E: {  // Bluetooth Low Energy advertisements
      if (len < 2 || p[0] != 0x02) break;
      size_t at = 2;
      for (int k = 0; k < p[1]; k++) {
        if (at + 9 > len) break;
        size_t dataLen = p[at + 8];
        if (at + 9 + dataLen + 1 > len) break;
        out.onAdvert(reversed(p + at + 2), p[at + 1] & 1, int8_t(p[at + 9 + dataLen]), p + at + 9, dataLen);
        at += 10 + dataLen;
      }
      break;
    }
  }
}

}  // namespace mc
