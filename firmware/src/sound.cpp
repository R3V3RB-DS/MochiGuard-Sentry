#include "sound.h"

#include <Arduino.h>

namespace sound {

static constexpr uint8_t kPin = 26;
struct Note { uint16_t hz, ms; };
static const Note kSiren[] = {{1200, 200}, {800, 200}, {1200, 200}, {800, 200}, {1200, 200}, {800, 200}, {1200, 200}, {800, 200}, {0, 0}};
static const Note kChirp[] = {{1000, 90}, {0, 60}, {1500, 120}, {0, 0}};
static const Note kTick[] = {{1800, 18}, {0, 0}};

static bool has = false, attached = false;
static const Note* at = nullptr;
static uint32_t until = 0;
static uint32_t duty = 0;

void begin(bool fitted) {
  has = fitted;
  if (has) { pinMode(kPin, OUTPUT); digitalWrite(kPin, LOW); }
}
bool possible() { return has; }
bool playing() { return at != nullptr; }

static void note(uint32_t now) {
  if (at->hz) { ledcChangeFrequency(kPin, at->hz, 10); ledcWrite(kPin, duty); } else ledcWrite(kPin, 0);
  until = now + at->ms;
}

void play(Tune t, bool loud) {
  if (!has) return;
  if (!attached) attached = ledcAttach(kPin, 1000, 10);
  if (!attached) return;
  duty = loud ? 512 : 30;  // a narrow pulse is quieter
  at = t == Tune::Siren ? kSiren : t == Tune::Chirp ? kChirp : kTick;
  note(millis());
}

void stop() {
  at = nullptr;
  if (!attached) return;
  ledcDetach(kPin);
  attached = false;
  pinMode(kPin, OUTPUT);  // held low, or the amplifier hisses
  digitalWrite(kPin, LOW);
}

void tick(uint32_t now) {
  if (!at || int32_t(now - until) < 0) return;
  at++;
  if (at->ms) note(now); else stop();
}

}  // namespace sound
