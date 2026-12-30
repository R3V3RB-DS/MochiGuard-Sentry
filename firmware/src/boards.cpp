#include "boards.h"

#include <Arduino.h>
#include <Wire.h>

// How each board is wired, checked against the rzeldent/platformio-espressif32-sunton board
// files. Only the facts (pin numbers and chip names) were taken from there. Screen orientation for the 2.8 inch boards comes from LovyanGFX's own
// tested profiles; on the others setup lets the person correct it.
const BoardInfo kBoards[] = {
  {"2432S028R",  "2.8\" resistive, one USB port (ESP32-2432S028, the most common CYD)",         PanelType::ILI9341,   TouchType::ResistiveOwnBus, 240, 320, 21, false, 2, 0, false, true},
  {"2432S028R3", "2.8\" resistive, USB-C and micro USB (CYD2USB, ST7789)",  PanelType::ST7789,    TouchType::ResistiveOwnBus, 240, 320, 21, false, 0, 2, false, true},
  {"2432S028R2", "2.8\" resistive, USB-C and micro USB (ILI9341, inverted)", PanelType::ILI9341,  TouchType::ResistiveOwnBus, 240, 320, 21, true,  2, 0, false, true},
  {"JC2432W328C", "2.8\" glass touch (Guition JC2432W328C)",                PanelType::ILI9341_2, TouchType::Cst816,          240, 320, 27, true,  6, 6, false, true},
  {"2432S024R",  "2.4\" resistive (ESP32-2432S024R)",                       PanelType::ILI9341,   TouchType::ResistiveShared, 240, 320, 27, false, 2, 0, false, true},
  {"2432S024C",  "2.4\" glass touch (ESP32-2432S024C)",                     PanelType::ILI9341,   TouchType::Cst816,          240, 320, 27, false, 2, 0, false, true},
  {"2432S024N",  "2.4\" no touch (ESP32-2432S024N)",                        PanelType::ILI9341,   TouchType::None,            240, 320, 27, false, 2, 0, false, true},
  {"2432S032R",  "3.2\" resistive (ESP32-2432S032R)",                       PanelType::ST7789,    TouchType::ResistiveShared, 240, 320, 27, false, 0, 2, false, true},
  {"2432S032C",  "3.2\" glass touch (ESP32-2432S032C)",                     PanelType::ST7789,    TouchType::Gt911,           240, 320, 27, false, 0, 0, false, true},
  {"2432S032N",  "3.2\" no touch (ESP32-2432S032N)",                        PanelType::ST7789,    TouchType::None,            240, 320, 27, false, 0, 0, false, true},
  {"3248S035R",  "3.5\" resistive (ESP32-3248S035R)",                       PanelType::ST7796,    TouchType::ResistiveShared, 320, 480, 27, false, 0, 0, false, true},
  {"3248S035C",  "3.5\" glass touch (ESP32-3248S035C)",                     PanelType::ST7796,    TouchType::Gt911,           320, 480, 27, false, 0, 0, false, true},
  {"2432S022C",  "2.2\" glass touch (ESP32-2432S022C)",                     PanelType::ST7789,    TouchType::Cst816,          240, 320, 0,  true,  0, 0, true,  false},
  {"2432S022N",  "2.2\" no touch (ESP32-2432S022N)",                        PanelType::ST7789,    TouchType::None,            240, 320, 0,  true,  0, 0, true,  false},
};
const int kBoardCount = sizeof(kBoards) / sizeof(kBoards[0]);

static int indexOf(const char* id) {
  for (int i = 0; i < kBoardCount; i++) if (!strcmp(kBoards[i].id, id)) return i;
  return 0;
}

// The screen, driven by hand: MOSI 13, MISO 12, SCLK 14, DC 2, CS 15.
static constexpr int kMosi = 13, kMiso = 12, kClk = 14, kDc = 2, kCs = 15;

static void holdPins() {
  for (int pin : {kMosi, kClk, kDc, kCs}) pinMode(pin, OUTPUT);
  pinMode(kMiso, INPUT);
  digitalWrite(kCs, HIGH);
}

static void sendCommand(uint8_t cmd) {
  digitalWrite(kClk, LOW);
  digitalWrite(kCs, LOW);
  digitalWrite(kDc, LOW);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(kMosi, cmd >> i & 1);
    delayMicroseconds(1); digitalWrite(kClk, HIGH);
    delayMicroseconds(1); digitalWrite(kClk, LOW);
  }
  digitalWrite(kDc, HIGH);
}

void resetPanel() {
  holdPins();
  sendCommand(0x01);
  digitalWrite(kCs, HIGH);
  delay(130);
}

int nextBoard(int current) {
  auto glass = [](int i) { return kBoards[i].touch == TouchType::Cst816 || kBoards[i].touch == TouchType::Gt911; };
  int i = current;
  do i = (i + 1) % kBoardCount; while (kBoards[i].parallel || glass(i) != glass(current));
  return i;
}

static uint32_t readPanel(uint8_t cmd) {
  sendCommand(cmd);
  uint32_t v = 0;
  for (int i = 0; i < 33; i++) {  // one dummy bit, then four bytes
    delayMicroseconds(1); digitalWrite(kClk, HIGH);
    if (i) v = v << 1 | uint32_t(digitalRead(kMiso));
    delayMicroseconds(1); digitalWrite(kClk, LOW);
  }
  digitalWrite(kCs, HIGH);
  return v;
}

// Chips differ in how many empty bits come first, so look for the name at every position.
static bool hasId(uint32_t v, uint16_t id) {
  for (int shift = 0; shift <= 16; shift++) if ((v >> shift & 0xFFFF) == id) return true;
  return false;
}

static char chipText[40] = "";
const char* screenChip() { return chipText; }

static void readIds(uint32_t& d3, uint32_t& id, uint32_t& status) {
  resetPanel();
  d3 = readPanel(0xD3); id = readPanel(0x04); status = readPanel(0x09);
  snprintf(chipText, sizeof(chipText), "%08lX %08lX %08lX", (unsigned long)d3, (unsigned long)id, (unsigned long)status);
}

void readScreenChip() {
  uint32_t a, b, c;
  readIds(a, b, c);
  for (int pin : {kMosi, kClk, kDc, kCs, kMiso}) pinMode(pin, INPUT);
}

int detectBoard() {
  uint32_t d3, id, status;
  readIds(d3, id, status);

  // Glass touch chips answer over I2C on pins 33 and 32 after a reset on 25.
  pinMode(25, OUTPUT);
  digitalWrite(25, LOW); delay(10);
  digitalWrite(25, HIGH); delay(60);
  bool cst = false, gt = false;
  if (Wire.begin(33, 32, 100000)) {
    auto ping = [](uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; };
    cst = ping(0x15);
    gt = ping(0x5D) || ping(0x14);
    if (cst && gt) cst = gt = false;  // every address answering means nothing is really there
    Wire.end();
  }
  for (int pin : {kMosi, kClk, kDc, kCs, kMiso, 25, 32, 33}) pinMode(pin, INPUT);
  Serial.printf("[board] D3=%08lx 04=%08lx 09=%08lx cst=%d gt911=%d\n",
                (unsigned long)d3, (unsigned long)id, (unsigned long)status, cst, gt);

  if (hasId(d3, 0x7796)) return indexOf(gt ? "3248S035C" : "3248S035R");
  if (gt) return indexOf("2432S032C");
  uint8_t first = uint8_t(id >> 24);
  if (cst) return indexOf(hasId(d3, 0x9341) && first == 0 ? "2432S024C" : "JC2432W328C");
  // Known ST7789 answers: 85 85 52, and 81 B3 on the board marked ESP32-251110.
  if (first == 0x85 || hasId(id, 0x8552) || hasId(id, 0x81B3)) return indexOf("2432S028R3");
  // Some ILI9341 copies give no name at all. Guess ILI9341 when unsure: an ST7789 then shows a mirrored picture,
  // which is a clue, while the other way round the screen stays white.
  return indexOf("2432S028R");
}
