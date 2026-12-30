// Draws the heroes. The pictures come from art/characters.js by way of tools/make_art.js.
#pragma once
#include <LovyanGFX.hpp>

#include "core/team.h"

namespace art {

using Gfx = lgfx::LGFXBase;

struct Look {
  int stage = 0;
  mc::Hero hero = mc::Hero::Knight;
  mc::Power power = mc::Power::None;
  uint8_t icing = 0;  // hair colour. 0 is the hero's own
  mc::Mood mood = mc::Mood::Calm;
  bool alarmed = false, blink = false;
  bool shadow = false;  // only the outline shape, for someone who has not joined yet
  uint8_t frame = 0;    // turns the light behind the super forms
};
static constexpr int kIcings = 7;
const char* icingName(int i);
uint32_t icingColour(int i, mc::Hero h);

// Draws a hero inside a square of 2r around the middle. faceOnly redraws just the face, to blink.
void hero(Gfx& g, int cx, int cy, int r, const Look& l, uint32_t bg, bool faceOnly = false);
// The same one row at a time (RGB565), for the web page. False when memory is short.
bool rows(int size, const Look& l, uint32_t bg, void (*out)(const uint16_t* px, int w, int y, void* ctx), void* ctx);

}  // namespace art
