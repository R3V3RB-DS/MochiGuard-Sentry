// Puts Yoru's pictures together: a background, cats and things in front of them, each a clip of its own on the memory card.
// Any cat can wear any outfit in any place, because they only meet here. Nothing needs a whole picture in memory.
//
// A card file starts with a sector of its own: "SNTRYPK3", then in 32 bits, low byte first: how many clips, where the speed test
// starts (sector), how long it is (bytes), its CRC-32, size of the file (sectors), number of the art, then 32 bytes with one bit for
// each outfit in it. From sector 1 on the list of clips, in order: number and first sector, 32 bits each.
// A clip: x, y, w, h, coats, pictures a second, bands, flags (8 bits, flag 1: nothing behind it shows), pictures (16 bits), 0, 0,
// where the pictures start (32 bits). At 16 the colours: 242 for each coat, RGB565, high byte first. The last is for glows.
// A picture: how many bytes follow (24 bits), a bit for each band of 16 rows in which something moved (16 bits), where each band
// starts, counted from the first picture (24 bits each), for each band that moved the first and last column that changed in each four
// rows (255 first for none), then the bands that were not in an earlier picture. A band that comes back is kept only once.
// A row, until it is full: 0 to 63, a quarter of that as in the row above, then one to four pixels follow. 64 to 126, that many less
// 63 as above. 127, all the rest as above. 128 to 191, that many less 127 pixels follow. 192 and up, the next one, that many less 190
// times. The first row of a band has 255 above it, or 0 in a clip with flag 1.
// A pixel: up to 240 a colour, 241 to 247 the glow, 248 to 254 ink, both from 1/8 to 7/8 thick, 255 nothing.
#pragma once
#include <cstddef>
#include <cstdint>

#include "animal.h"

namespace mc {

uint32_t crc32(uint32_t crc, const uint8_t* p, size_t n);  // start with 0

// Colours for the hour and the mood: every channel in 32nds, then a little of one colour.
struct Tint { uint8_t r = 32, g = 32, b = 32; uint16_t to = 0; uint8_t much = 0; uint16_t on(uint16_t c) const; };

class Pack {
 public:
  static constexpr int kSector = 512, kFitBytes = 32;
  struct Source { virtual bool read(uint32_t sector, void* to, int sectors) = 0; };
  bool open(Source& s);
  uint32_t find(uint32_t id);  // the first sector of a clip, or 0
  bool fit(int f) const { return f >= 0 && f < kFitBytes * 8 && fits_[f >> 3] >> (f & 7) & 1; }
  Source* source() const { return src_; }
  uint32_t clips = 0, testAt = 0, testLen = 0, testCrc = 0, sectors = 0, art = 0;

 private:
  Source* src_ = nullptr;
  uint8_t fits_[kFitBytes] = {0};
};

class Layer {
 public:
  static constexpr int kWidth = 240;
  explicit Layer(uint8_t* buffer, int sectors) : in_(buffer), room_(sectors) {}
  bool open(Pack::Source& s, uint32_t sector, int coat, const Tint& tint, int picture = 0);
  void close() { src_ = nullptr; }
  bool active() const { return src_; }
  void put(int dx, int dy, bool flip) { dx_ = int16_t(dx); dy_ = int16_t(dy); flip_ = flip; }
  int left() const { return dx_ + (flip_ ? 240 - x_ - w_ : x_); }
  int top() const { return dy_ + y_; }
  int width() const { return w_; }
  int height() const { return h_; }
  int rate() const { return rate_; }
  int pictures() const { return pictures_; }
  int picture() const { return at_; }
  int rounds() const { return rounds_; }  // how many times it has started again
  bool opaque() const { return opaque_; }
  bool next(int steps);                   // goes on that many pictures

 private:
  friend class Stage;
  int byte();
  bool seek(uint32_t at);
  bool head();
  bool row(int y);  // reads that row of the clip. first_ and last_ then hold what changed
  bool bandMoved(int y) const { return moved_ >> (y >> 4) & 1; }
  Pack::Source* src_ = nullptr;
  uint8_t* in_;
  int room_;
  uint32_t sector_ = 0, held_ = 0xFFFFFFFFu;  // the clip, and which of its sectors is in the buffer
  int have_ = 0, pos_ = 0;
  uint32_t start_ = 0, picAt_ = 0, len_ = 0;
  uint32_t band_[16] = {0};
  uint16_t moved_ = 0;
  uint8_t wide_[16][8];  // which columns changed, for every four rows

  int16_t dx_ = 0, dy_ = 0;
  uint8_t x_ = 0, y_ = 0, w_ = 0, h_ = 0, rate_ = 1, bands_ = 0, first_ = 0, last_ = 0;
  bool flip_ = false, opaque_ = false, changed_ = false;
  int pictures_ = 0, at_ = 0, rounds_ = 0, line_ = -1, steps_ = 0;
  uint16_t pal_[242];
  uint8_t idx_[kWidth];
};

struct Hole { int16_t x = 0, y = 0, w = 0, h = 0, r = 0; };  // a rounded box that is left alone, for words

class Stage {
 public:
  static constexpr int kLayers = CAT_DOG(6, 12), kHoles = 2;  // a dog can have clothes on top, see player::Part
  struct Canvas { virtual void line(int x, int y, int n, const uint16_t* px) = 0; };
  enum class Step { More, Done, Failed };
  Layer* layer[kLayers] = {nullptr};  // from back to front
  Hole hole[kHoles];
  int from = 0, to = 252;             // only these rows are drawn
  bool small = false;                 // two thirds of the size, 160 by 168. Holes are in that size then
  void all() { fresh_ = true; }       // everything has to be drawn again
  void begin();                       // a new picture, after the layers went on
  Step step(Canvas& c);               // one row that changed

 private:
  bool moves(int y) const;
  void shrink(Canvas& c, int y, int a, int b);
  void send(Canvas& c, int y, int a, int b);
  bool fresh_ = true, whole_ = true;
  int y_ = 0;
  int a_ = 0, b_ = -1;
  uint16_t out_[Layer::kWidth], third_[Layer::kWidth * 2 / 3];  // third_: the row before, already narrow
};

}  // namespace mc
