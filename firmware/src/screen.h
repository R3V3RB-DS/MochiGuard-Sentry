// The physical screen, touch and RGB light.
#pragma once
#include <LovyanGFX.hpp>

#include "boards.h"
#include "settings.h"

class Screen {
 public:
  // guessed: the board has not been confirmed, so light every possible backlight.
  // dim: use less power, after the supply dropped out.
  void begin(const Settings& s, const BoardInfo& b, bool guessed, bool dim);
  lgfx::LGFX_Device& gfx() { return gfx_; }
  void brightness(uint8_t v);
  void rotate(uint8_t quarterTurns) { gfx_.setRotation(quarterTurns & 3); }  // touch follows
  // One press, reported once when the finger lands. Uses the BOOT button too.
  struct Tap { bool tapped = false; bool button = false; bool rub = false; int x = 0, y = 0; };  // rub: the finger stays down and strokes
  Tap poll();
  uint32_t buttonHeldMs() const;
  void led(bool r, bool g, bool b);
  void calibrate(Settings& s);
  void off();  // dark, and staying dark while the board sleeps
  bool buttonDown() const;
  bool hasTouch() const { return board_ && board_->touch != TouchType::None; }

 private:
  lgfx::LGFX_Device gfx_;
  const BoardInfo* board_ = nullptr;
  bool wasDown_ = false, buttonWasDown_ = false, longPress_ = false;
  uint32_t buttonSince_ = 0, releasedAt_ = 0, rubAt_ = 0;
  int32_t rubX_ = 0, rubY_ = 0, rubbed_ = 0;
};
