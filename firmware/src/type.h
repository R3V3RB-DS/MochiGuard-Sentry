// Smooth lettering and icons. The pictures are in type_data.h, made by tools/make_type.py.
#pragma once
#include <LovyanGFX.hpp>

namespace type {

struct Glyph { uint32_t at; uint8_t w, h; int8_t x, y; uint8_t advance; };

class Font : public lgfx::IFont {
 public:
  constexpr Font(const uint8_t* px, const Glyph* glyphs, uint8_t line, uint8_t base) : px_(px), g_(glyphs), line_(line), base_(base) {}
  void getDefaultMetric(lgfx::FontMetrics* m) const override;
  bool updateFontMetric(lgfx::FontMetrics* m, uint16_t c) const override;
  size_t drawChar(lgfx::LGFXBase* g, int32_t x, int32_t y, uint16_t c, const lgfx::TextStyle* style, lgfx::FontMetrics* m, int32_t& filled) const override;
  int line() const { return line_; }
 private:
  const uint8_t* px_;
  const Glyph* g_;
  uint8_t line_, base_;
};

extern const Font Body11, Body14, Body18, Body24, Head16, Head21, Head30;

// The order matches ICONS in tools/make_type.py.
enum class Icon : uint8_t {
  Shield, ShieldAlert, Wifi, Pin, Camera, Bluetooth, Router, Chip, CreditCard, Wrench, Radar, Sweep, Learn, Gear, Log, Saved, Phone, More, Close,
  Download, Rotate, Unlock, Power, Back, Next, Check, Warning, Hunt, Mute, Info, Bin, Key, Star, Trophy, Home, Lock, Heart, Game, Treat, Hand, Message,
  Food, Shower, Moon, Syringe, Shirt, Dice, Palette, Paw, Cat, Sun, Up, Down, Friends, Swords, Music, Missions, Loud, Silent, Sparkles, Timer, Gift, Flag, Eye, Bug, Wall, Trick,
  Name, Look, Smile, Thumb, None
};
// Centred on a point. size is one of 14, 20, 28 and 40.
void icon(lgfx::LGFXBase& g, Icon i, int cx, int cy, int size, uint32_t colour, uint32_t under);

// A filled box with smooth round corners. under is the colour around it. Never reads the screen back, because many boards can't.
void box(lgfx::LGFXBase& g, int x, int y, int w, int h, int r, uint32_t fill, uint32_t under);
// The same with an edge of its own colour all round, and lip rows of it more at the bottom.
void panel(lgfx::LGFXBase& g, int x, int y, int w, int h, int r, uint32_t fill, uint32_t edge, uint32_t under, int thick, int lip);

}  // namespace type
