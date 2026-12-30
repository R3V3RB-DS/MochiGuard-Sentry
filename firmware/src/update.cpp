#include "core/name.h"
#include "update.h"

#include <Arduino.h>
#include <Preferences.h>
#include <Update.h>
#include <esp_ota_ops.h>

#include "bootguard.h"
#include "bt.h"
#include "core/firmware_file.h"

// Stops the Arduino core from trusting a new program before it has proved itself.
extern "C" bool verifyRollbackLater() { return true; }

namespace update {

static mc::FirmwareReader reader;
static bool writing = false, bad = false, trusted = false;
static constexpr uint32_t kProveMs = 30000;
static constexpr const char* kSpace = "mc-update";

static bool pending() {
  esp_ota_img_states_t s;
  return esp_ota_get_state_partition(esp_ota_get_running_partition(), &s) == ESP_OK && s == ESP_OTA_IMG_PENDING_VERIFY;
}

static void note(bool waiting) {
  Preferences p;
  if (!p.begin(kSpace, false)) return;
  if (waiting) p.putBool("waiting", true); else p.remove("waiting");
  p.end();
}

void start() {
  cancel();
  reader = mc::FirmwareReader();
  bad = false;
}

void cancel() {
  if (writing) Update.abort();
  writing = false;
}

bool started() { return writing; }

bool write(const uint8_t* data, size_t len) {
  bootguard::alive();
  if (bad) return false;
  const uint8_t* part;
  size_t n;
  bad = !reader.feed(data, len, part, n);
  if (!bad && n && !writing) {
    bt::end();  // it would slow the copy down, and MochiGuard restarts afterwards anyway
    writing = Update.begin(UPDATE_SIZE_UNKNOWN);
    bad = !writing;
  }
  if (!bad && n) bad = Update.write(const_cast<uint8_t*>(part), n) != n;
  if (bad) Serial.printf("[update] stopped, error %u\n", Update.getError());
  return !bad;
}

const char* finish() {
  if (bad || !reader.complete()) { cancel(); return "That is not a " PRODUCT_NAME " file for this board. Nothing was changed."; }
  writing = false;
  note(true);
  // Checks the program's built-in checksum before it is allowed to start.
  if (!Update.end(true)) { note(false); Serial.printf("[update] refused, error %u\n", Update.getError()); return "The file arrived damaged. Nothing was changed, so try again."; }
  return nullptr;
}

int newVersion() { return reader.version(); }

void trust() {
  if (trusted) return;
  trusted = true;
  if (!pending()) return;
  esp_ota_mark_app_valid_cancel_rollback();
  note(false);
  Serial.println("[update] the new version works, keeping it");
}

void tick() { if (!trusted && millis() > kProveMs) trust(); }

bool wentBack() {
  Preferences p;
  bool waiting = p.begin(kSpace, true) && p.getBool("waiting", false);
  p.end();
  if (!waiting || pending()) return false;
  note(false);
  return true;
}

}  // namespace update
