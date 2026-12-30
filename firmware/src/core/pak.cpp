#include "pak.h"

#include <algorithm>
#include <cstring>

namespace mc {

static uint32_t u32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
static int u16(const uint8_t* p) { return p[0] | p[1] << 8; }

uint32_t crc32(uint32_t crc, const uint8_t* p, size_t n) {
  static const uint32_t t[16] = {0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
                                 0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C};
  crc = ~crc;
  while (n--) { crc ^= *p++; crc = t[crc & 15] ^ crc >> 4; crc = t[crc & 15] ^ crc >> 4; }
  return ~crc;
}

bool Pak::open(Source& s) {
  src_ = &s;
  clips_ = pictures_ = 0;
  if (!s.read(0, in_, kSector) || memcmp(in_, "SNTRYPAK", 8) || u16(in_ + 8) != 1) return false;
  int n = u16(in_ + 10);
  w_ = u16(in_ + 12); h_ = u16(in_ + 14);
  size_ = u32(in_ + 16); testAt_ = u32(in_ + 20); testLen_ = u32(in_ + 24); testCrc_ = u32(in_ + 28);
  if (w_ < 1 || w_ > kMaxWidth || h_ < 1 || h_ > 256 || n < 1 || n > 1000) return false;
  crop(0, h_);
  clips_ = n;
  return true;
}

bool Pak::select(int clip) {
  pictures_ = 0;
  if (!src_ || clip < 0 || clip >= clips_) return false;
  uint32_t at = 64 + uint32_t(clip) * 64;
  if (!src_->read(at / kSector * kSector, in_, kSector)) return false;
  const uint8_t* e = in_ + at % kSector;
  memcpy(name_, e, sizeof(name_)); name_[sizeof(name_) - 1] = 0;
  int n = u16(e + 28);
  rate_ = u16(e + 30);
  uint32_t colours = u32(e + 32);
  indexAt_ = u32(e + 36);
  if (n < 1 || rate_ < 1 || rate_ > 60 || colours % kSector || !src_->read(colours, colour_, sizeof(colour_))) return false;
  indexHeld_ = 0;
  at_ = -1;
  left_ = 0; pos_ = have_ = 0;
  pictures_ = n;
  return true;
}

bool Pak::next() {
  if (!pictures_) return false;
  // The picture after the last one leads back to the first, so the one after that is the second.
  at_ = at_ >= pictures_ ? 1 : at_ + 1;
  if (pictures_ == 1) at_ = 0;
  uint32_t e = indexAt_ + uint32_t(at_) * 8, sector = e / kSector * kSector;
  if (sector != indexHeld_) {
    indexHeld_ = 0;
    if (!src_->read(sector, index_, kSector)) return false;
    indexHeld_ = sector;
  }
  readAt_ = u32(index_ + e % kSector);
  left_ = u32(index_ + e % kSector + 4);
  pos_ = have_ = 0;
  return readAt_ % kSector == 0 && readAt_ <= size_ && left_ <= size_ - readAt_;
}

bool Pak::fill() {
  if (!left_) return false;
  uint32_t n = std::min<uint32_t>(left_, kBuffer), whole = (n + kSector - 1) / kSector * kSector;
  if (!src_->read(readAt_, in_, whole)) { left_ = 0; return false; }
  readAt_ += whole; left_ -= n;
  pos_ = 0; have_ = int(n);
  return true;
}

inline int Pak::byte() { return pos_ < have_ || fill() ? in_[pos_++] : -1; }

Pak::Step Pak::draw(Canvas& c) {
  if (pos_ >= have_ && !left_) return Step::Done;
  int x = byte(), y = byte(), w = byte() + 1, h = byte();
  if (h++ < 0 || x + w > w_ || y + h > h_) return Step::Failed;
  int top = std::max(y, from_), end = std::min(y + h, from_ + rows_);
  if (top < end) c.box(x, top - from_, w, end - top);
  int run = 0, same = 0;
  uint16_t v = 0;
  for (int r = y; r < y + h; r++) {
    for (int k = 0; k < w;) {
      if (!run) {
        int b = byte();
        if (b < 0) return Step::Failed;
        same = b > 127;
        run = same ? b - 125 : b + 1;
        if (same) { int p = byte(); if (p < 0) return Step::Failed; v = colour_[p]; }
      }
      int n = std::min(run, w - k);
      run -= n;
      if (same) while (n--) row_[k++] = v;
      else while (n--) { int p = byte(); if (p < 0) return Step::Failed; row_[k++] = colour_[p]; }
    }
    if (r >= top && r < end) c.pixels(row_, w);
  }
  if (run) return Step::Failed;
  return pos_ >= have_ && !left_ ? Step::Done : Step::More;
}

}  // namespace mc
