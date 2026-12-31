#include "screen.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <lgfx/v1/panel/Panel_ILI9341.hpp>
#include <lgfx/v1/panel/Panel_ST7789.hpp>
#include <lgfx/v1/panel/Panel_ST7796.hpp>
#include <lgfx/v1/platforms/esp32/Bus_Parallel8.hpp>

static constexpr int kBoot = 0;

static lgfx::Panel_Device* makePanel(PanelType t) {
  switch (t) {
    case PanelType::ILI9341_2: return new lgfx::Panel_ILI9341_2();
    case PanelType::ST7789: return new lgfx::Panel_ST7789();
    case PanelType::ST7796: return new lgfx::Panel_ST7796();
    default: return new lgfx::Panel_ILI9341();
  }
}

static lgfx::IBus* makeBus(const BoardInfo& b) {
  if (b.parallel) {
    auto bus = new lgfx::Bus_Parallel8();
    auto c = bus->config();
    c.freq_write = 12000000;
    c.pin_wr = 4; c.pin_rd = 2; c.pin_rs = 16;
    c.pin_d0 = 15; c.pin_d1 = 13; c.pin_d2 = 12; c.pin_d3 = 14;
    c.pin_d4 = 27; c.pin_d5 = 25; c.pin_d6 = 33; c.pin_d7 = 32;
    bus->config(c);
    return bus;
  }
  auto bus = new lgfx::Bus_SPI();
  auto c = bus->config();
  c.spi_host = HSPI_HOST;
  c.spi_mode = 0;
  c.freq_write = 40000000;
  c.freq_read = 16000000;
  c.spi_3wire = false;
  c.use_lock = true;
  c.dma_channel = SPI_DMA_CH_AUTO;
  c.pin_sclk = 14; c.pin_mosi = 13; c.pin_miso = 12; c.pin_dc = 2;
  bus->config(c);
  return bus;
}

static lgfx::ITouch* makeTouch(const BoardInfo& b) {
  lgfx::ITouch* t = nullptr;
  switch (b.touch) {
    case TouchType::None: return nullptr;
    case TouchType::ResistiveOwnBus:
    case TouchType::ResistiveShared: {
      t = new lgfx::Touch_XPT2046();
      auto c = t->config();
      c.x_min = 300; c.x_max = 3900; c.y_min = 3700; c.y_max = 200;
      c.pin_int = -1;
      c.pin_cs = 33;
      c.offset_rotation = b.touchOffset;
      if (b.touch == TouchType::ResistiveOwnBus) {
        c.bus_shared = false;
        c.spi_host = -1;  // LovyanGFX drives these pins in software
        c.pin_sclk = 25; c.pin_mosi = 32; c.pin_miso = 39;
      } else {
        c.bus_shared = true;
        c.spi_host = HSPI_HOST;
        c.freq = 2000000;
        c.pin_sclk = 14; c.pin_mosi = 13; c.pin_miso = 12;
      }
      t->config(c);
      return t;
    }
    case TouchType::Cst816: t = new lgfx::Touch_CST816S(); break;
    case TouchType::Gt911: t = new lgfx::Touch_GT911(); break;
  }
  auto c = t->config();
  c.i2c_port = 0;
  c.freq = 400000;
  c.pin_int = -1;
  c.bus_shared = false;
  c.offset_rotation = b.touchOffset;
  if (b.parallel) { c.pin_sda = 21; c.pin_scl = 22; c.pin_rst = -1; }
  else { c.pin_sda = 33; c.pin_scl = 32; c.pin_rst = 25; }
  c.x_min = 0; c.x_max = b.w - 1; c.y_min = 0; c.y_max = b.h - 1;
  t->config(c);
  return t;
}

void Screen::begin(const Settings& s, const BoardInfo& b, bool guessed, bool dim) {
  board_ = &b;
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis(gpio_num_t(b.backlight));  // left held by off()
  if (b.backlight != kBoot) pinMode(kBoot, INPUT_PULLUP);
  if (b.led) for (int pin : {4, 16, 17}) { pinMode(pin, OUTPUT); digitalWrite(pin, HIGH); }  // off
  if (guessed) for (int pin : {21, 27}) if (pin != b.backlight && b.touch != TouchType::Cst816 && b.touch != TouchType::Gt911) {
    pinMode(pin, OUTPUT); digitalWrite(pin, HIGH);
  }

  if (!b.parallel) resetPanel();
  auto panel = makePanel(b.panel);
  panel->setBus(makeBus(b));
  auto c = panel->config();
  c.pin_cs = b.parallel ? 17 : 15;
  c.pin_rst = -1;
  c.pin_busy = -1;
  c.memory_width = c.panel_width = b.w;
  c.memory_height = c.panel_height = b.h;
  c.offset_x = c.offset_y = 0;
  c.offset_rotation = b.panelOffset ^ (s.mirror ? 4 : 0);
  c.invert = b.invert != s.invert;
  c.rgb_order = s.swapColours;
  c.readable = false;
  c.bus_shared = b.touch == TouchType::ResistiveShared;
  panel->config(c);

  auto light = new lgfx::Light_PWM();
  auto lc = light->config();
  lc.pin_bl = b.backlight;
  lc.freq = 12000;
  lc.pwm_channel = 7;
  lc.invert = false;
  light->config(lc);
  panel->setLight(light);
  if (auto t = makeTouch(b)) panel->setTouch(t);

  gfx_.setPanel(panel);
  gfx_.init();
  gfx_.setRotation(s.rotation & 3);
  gfx_.setColorDepth(16);
  if (s.hasTouchCal && (b.touch == TouchType::ResistiveOwnBus || b.touch == TouchType::ResistiveShared)) {
    uint16_t cal[8];
    memcpy(cal, s.touchCal, sizeof(cal));
    gfx_.setTouchCalibrate(cal);
  }
  gfx_.setBrightness(dim ? std::min<uint8_t>(s.brightness, 60) : s.brightness);
}

void Screen::brightness(uint8_t v) { gfx_.setBrightness(v); }

void Screen::led(bool r, bool g, bool b) {
  if (!board_ || !board_->led) return;
  digitalWrite(4, !r); digitalWrite(16, !g); digitalWrite(17, !b);
}

bool Screen::buttonDown() const { return board_ && board_->backlight != kBoot && digitalRead(kBoot) == LOW; }

void Screen::off() {
  led(false, false, false);
  gfx_.setBrightness(0);
  gfx_.sleep();
  auto pin = gpio_num_t(board_->backlight);
  ledcDetach(uint8_t(pin));
  pinMode(uint8_t(pin), OUTPUT);
  digitalWrite(uint8_t(pin), LOW);
  gpio_hold_en(pin);
  gpio_deep_sleep_hold_en();
}

uint32_t Screen::buttonHeldMs() const { return buttonWasDown_ ? millis() - buttonSince_ : 0; }

Screen::Tap Screen::poll() {
  Tap t;
  uint32_t now = millis();
  if (board_->backlight != kBoot) {
    bool down = digitalRead(kBoot) == LOW;
#ifdef SENTRY_EMULATOR
    down = false;  // it always reads as pressed there
#endif
    if (down && !buttonWasDown_) buttonSince_ = now;
    if (!down && buttonWasDown_ && now - buttonSince_ > 30 && now - buttonSince_ < 1500) t.tapped = t.button = true;
    buttonWasDown_ = down;
  }
  if (hasTouch()) {
    int32_t x = 0, y = 0;
    bool down = gfx_.getTouch(&x, &y) > 0;
    // A light touch flickers, so a new tap only counts after a clear lift.
    if (wasDown_ && !down) releasedAt_ = now;
    if (down && !wasDown_ && now - releasedAt_ > 60) {
      t.tapped = true; t.button = false; t.x = x; t.y = y;
    }
    if (down && !wasDown_) rubX_ = x, rubY_ = y, rubbed_ = 0;
    else if (down) {
      const int32_t far = abs(x - rubX_) + abs(y - rubY_);
      if (far >= 12) { rubbed_ += std::min<int32_t>(far, 60); rubX_ = x; rubY_ = y; }  // less is a finger that lies still
      if (rubbed_ > 80 && now - rubAt_ > 700) { rubbed_ = 0; rubAt_ = now; t.rub = true; t.x = x; t.y = y; }
    }
    wasDown_ = down;
  }
  return t;
}

void Screen::calibrate(Settings& s) {
  if (!board_ || (board_->touch != TouchType::ResistiveOwnBus && board_->touch != TouchType::ResistiveShared)) return;
  gfx_.fillScreen(TFT_BLACK);
  gfx_.setTextColor(TFT_WHITE);
  gfx_.setFont(&fonts::DejaVu12);
  gfx_.setTextDatum(middle_center);
  gfx_.drawString("Touch each corner arrow", gfx_.width() / 2, gfx_.height() / 2);
  uint16_t cal[8];
  gfx_.calibrateTouch(cal, TFT_YELLOW, TFT_BLACK, 20);
  memcpy(s.touchCal, cal, sizeof(cal));
  s.hasTouchCal = true;
}
