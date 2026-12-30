#include "core/name.h"
#include "bootguard.h"

#include <Arduino.h>
#include <esp_core_dump.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>

namespace bootguard {

// Kept through a crash, lost when the power goes.
struct Memory { uint32_t magic, stage, crashes, noBluetooth, weak, bluetoothOn, stuck; };
static RTC_NOINIT_ATTR Memory mem;
static constexpr uint32_t kMagic = 0x4D4F4F4F;  // changes with the layout above
static bool bad = false;
static char text[160] = {0};

static const char* stageName(uint32_t s) {
  static const char* const names[] = {"the screen", "WiFi", "its hotspot", "Bluetooth", "normal running"};
  return s <= Running ? names[s] : "startup";
}

static const char* reasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_PANIC: return "software fault";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "it froze";
    case ESP_RST_BROWNOUT: return "power dropped, try another cable or USB port";
    default: return nullptr;
  }
}

void begin() {
  esp_reset_reason_t r = esp_reset_reason();
  const char* why = reasonName(r);
  bool known = mem.magic == kMagic;
  if (known && r == ESP_RST_SW && mem.stuck) why = mem.stuck == 1 ? "it froze" : "it ran out of memory";
  mem.stuck = 0;
  if (!why || !known) {
    mem = Memory{kMagic, Screen, 0, 0, 0, 0, 0};
    if (r == ESP_RST_BROWNOUT) mem.weak = 1;
  }
  Serial.printf("\n[boot] " PRODUCT_NAME ", reset reason %d\n", int(r));
  if (!why) return;
  bad = true;
  if (known) {
    mem.crashes++;
    if (r == ESP_RST_BROWNOUT) mem.weak = 1;
    if (mem.stage == Bluetooth || (mem.stage == Running && mem.bluetoothOn && mem.crashes >= 2)) mem.noBluetooth = 1;
  }
  uint32_t pc = 0;
  char task[17] = "";
  if (r == ESP_RST_PANIC || r == ESP_RST_TASK_WDT || r == ESP_RST_INT_WDT) {
    auto* s = static_cast<esp_core_dump_summary_t*>(calloc(1, sizeof(esp_core_dump_summary_t)));
    if (s && esp_core_dump_image_check() == ESP_OK && esp_core_dump_get_summary(s) == ESP_OK) {
      pc = s->exc_pc;
      snprintf(task, sizeof(task), "%.16s", s->exc_task);
      Serial.printf("[boot] crash in %s, at", task);
      for (uint32_t i = 0; i < s->exc_bt_info.depth && i < 16; i++) Serial.printf(" %08lx", (unsigned long)s->exc_bt_info.bt[i]);
      Serial.println();
    }
    free(s);
  }
  int n = snprintf(text, sizeof(text), "Stopped at %s: %s.", known ? stageName(mem.stage) : "startup", why);
  if (pc) snprintf(text + n, sizeof(text) - size_t(n), " Code %08lx %s", (unsigned long)pc, task);
  Serial.printf("[boot] %s\n", text);
}

void reached(Stage s) {
  mem.stage = s;
  if (s == Bluetooth) mem.bluetoothOn = 1;
  Serial.printf("[boot] %s, %u bytes free, largest %u\n", stageName(s),
                unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
  Serial.flush();
}

static volatile uint32_t beatAt = 0;

void restart(bool memory) { mem.stuck = memory ? 2 : 1; esp_restart(); }

// Runs beside the main program. If that stands still for three minutes, MochiGuard is not guarding anything.
void watch() {
  beatAt = millis();
  static esp_timer_handle_t timer = nullptr;
  esp_timer_create_args_t a = {};
  // The main program runs on the other core, so its beat can be a moment newer than the time read here. Hence the signed difference.
  a.callback = [](void*) {
    uint32_t beat = beatAt, now = millis();
#ifdef SENTRY_EMULATOR
    Serial.printf("[watch] now %u beat %u\n", unsigned(now), unsigned(beat));
#endif
    if (int32_t(now - beat) > 180000) restart(false);
  };
  a.name = "watch";
  if (esp_timer_create(&a, &timer) == ESP_OK) esp_timer_start_periodic(timer, 10000000);
}
void alive() { beatAt = millis(); }

void tick() {
  alive();
  if (mem.crashes && mem.stage == Running && millis() > 60000) mem.crashes = 0;
}
bool crashed() { return bad; }
bool skipBluetooth() { return mem.noBluetooth; }
bool weakPower() { return mem.weak; }
const char* story() { return text; }

}  // namespace bootguard
