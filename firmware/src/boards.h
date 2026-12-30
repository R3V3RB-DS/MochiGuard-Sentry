// The CYD boards MochiGuard knows, and how each one is wired.
#pragma once
#include <cstdint>

enum class PanelType : uint8_t { ILI9341, ILI9341_2, ST7789, ST7796 };
enum class TouchType : uint8_t { None, ResistiveOwnBus, ResistiveShared, Cst816, Gt911 };

struct BoardInfo {
  const char* id;      // saved name used by the setup page
  const char* label;   // what the person sees
  PanelType panel;
  TouchType touch;
  uint16_t w, h;
  int8_t backlight;
  bool invert;
  uint8_t panelOffset;  // LovyanGFX offset_rotation
  uint8_t touchOffset;
  bool parallel;        // 2.2 inch board drives the screen over 8 data lines
  bool led;             // RGB light on pins 4, 16 and 17
};

extern const BoardInfo kBoards[];
extern const int kBoardCount;

// Best guess for the board MochiGuard is running on, from the screen and touch
// chips. Two boards can share the same chips, so setup asks the person too.
int detectBoard();
// What the screen chip answers when asked for its name, to work out new boards. Shown in Settings.
void readScreenChip();
const char* screenChip();
// Clears settings left behind by a wrong guess. The screen remembers them until it loses power.
void resetPanel();
// The next board worth trying when the picture is wrong and nobody can read it.
int nextBoard(int current);
