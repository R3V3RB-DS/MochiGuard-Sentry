// Reads sentry.pak, the file on the memory card that holds every animation. Made by tools/make_pack.py.
// Numbers are little endian. Everything starts at a multiple of 512 bytes, so the card can be read without copying.
//   0     "SNTRYPAK", version, clips, width, height (16 bits each), then 32 bits each: size of the file, where the speed test
//         starts, how long it is, and its CRC-32
//   64    64 bytes for each clip: name (28), pictures, pictures a second (16 bits), where the colours and the index are (32 bits)
// Colours: 256 of RGB565, high byte first. Index: where and how long, for each picture and one more, which leads from the last
// back to the first. The first picture is whole, the others hold only the boxes that changed: x, y, width - 1, height - 1, then
// the pixels. A byte under 128: that many plus one pixels follow. Otherwise the next pixel, 3 to 130 times.
#pragma once
#include <cstddef>
#include <cstdint>

namespace mc {

class Pak {
 public:
  static constexpr int kMaxWidth = 240, kSector = 512, kBuffer = 4096;
  struct Source { virtual bool read(uint32_t at, void* to, uint32_t len) = 0; };  // at and len are multiples of 512
  struct Canvas {
    virtual void box(int x, int y, int w, int h) = 0;
    virtual void pixels(const uint16_t* px, int count) = 0;  // fills the box row by row. High byte first
  };
  enum class Step { More, Done, Failed };

  bool open(Source& s);
  int clips() const { return clips_; }
  int width() const { return w_; }
  int height() const { return h_; }
  uint32_t testAt() const { return testAt_; }
  uint32_t testLen() const { return testLen_; }
  uint32_t testCrc() const { return testCrc_; }

  bool select(int clip);
  const char* name() const { return name_; }
  int rate() const { return rate_; }
  int pictures() const { return pictures_; }
  // Only these rows are drawn.
  void crop(int from, int rows) { from_ = from; rows_ = rows; }
  bool next();                  // starts the next picture. After the last one it carries on with the first
  Step draw(Canvas& c);         // one box of it, so listening never waits long
  uint8_t* buffer() { return in_; }  // free for other use before select()

 private:
  int byte();
  bool fill();
  Source* src_ = nullptr;
  int clips_ = 0, w_ = 0, h_ = 0, from_ = 0, rows_ = 0;
  uint32_t size_ = 0, testAt_ = 0, testLen_ = 0, testCrc_ = 0;
  char name_[28] = {0};
  int pictures_ = 0, rate_ = 0, at_ = 0;
  uint32_t indexAt_ = 0, indexHeld_ = 0;
  uint32_t readAt_ = 0, left_ = 0;  // what is still on the card for this picture
  int pos_ = 0, have_ = 0;
  uint16_t colour_[256];
  uint16_t row_[kMaxWidth];
  alignas(4) uint8_t index_[kSector];
  alignas(4) uint8_t in_[kBuffer];
};

uint32_t crc32(uint32_t crc, const uint8_t* p, size_t n);  // start with 0

}  // namespace mc
