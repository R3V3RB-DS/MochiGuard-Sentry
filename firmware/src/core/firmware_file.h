// Checks a firmware file while it arrives, so nothing but MochiGuard gets installed.
#pragma once
#include <cstddef>
#include <cstdint>

namespace mc {

// Every MochiGuard program contains this text, which is how a file is recognised.
extern const char kFirmwareStamp[];
int firmwareVersion();  // the number in it

class FirmwareReader {
 public:
  // Takes the next piece of the file. Sets out and outLen to the part of it that is the program.
  // The file for the web flasher also works: the first 64 KB of it is not the program and is skipped.
  // Returns false as soon as the file is clearly wrong.
  bool feed(const uint8_t* data, size_t len, const uint8_t*& out, size_t& outLen);
  bool complete() const { return ok_ && version_ > 0; }
  int version() const { return version_; }
 private:
  size_t pos_ = 0, skip_ = 0, matched_ = 0;
  int digits_ = 0, version_ = 0;
  bool ok_ = true;
};

}  // namespace mc
