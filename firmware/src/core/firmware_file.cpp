#include "firmware_file.h"

namespace mc {

// Still the old name, because version 12 and older only accept a file that carries it.
const char kFirmwareStamp[] = "MoonCake-firmware:29;";
static constexpr size_t kPrefix = 18;  // up to and including the colon

int firmwareVersion() {
  int v = 0;
  for (const char* p = kFirmwareStamp + kPrefix; *p >= '0' && *p <= '9'; p++) v = v * 10 + *p - '0';
  return v;
}

bool FirmwareReader::feed(const uint8_t* data, size_t len, const uint8_t*& out, size_t& outLen) {
  out = data;
  outLen = 0;
  if (!ok_ || !len) return ok_;
  if (!pos_) skip_ = data[0] == 0xFF ? 0x10000 : 0;  // blank space at the start means a full flash file
  size_t drop = pos_ < skip_ ? skip_ - pos_ : 0;
  if (drop >= len) { pos_ += len; return true; }
  out = data + drop;
  outLen = len - drop;
  size_t at = pos_ + drop - skip_;
  pos_ += len;
  for (size_t i = 0; i < outLen; i++, at++) {
    uint8_t c = out[i];
    // The chip's own header: a fixed first byte, then the chip type, which is 0 for the plain ESP32.
    if ((at == 0 && c != 0xE9) || ((at == 12 || at == 13) && c != 0)) { outLen = 0; return ok_ = false; }
    if (version_) continue;
    if (matched_ == kPrefix) {
      if (c >= '0' && c <= '9' && digits_ < 1000) { digits_ = digits_ * 10 + c - '0'; continue; }
      if (c == ';') version_ = digits_;
      matched_ = 0;
      digits_ = 0;
    }
    // 'M' appears only at the start, so a mismatch can only restart there.
    if (c == uint8_t(kFirmwareStamp[matched_])) matched_++;
    else matched_ = c == 'M';
  }
  return true;
}

}  // namespace mc
