#include "sound.h"

#include <Arduino.h>
#include <driver/dac_oneshot.h>
#include <driver/gptimer.h>
#include <hal/dac_ll.h>

#include "core/animal.h"
#ifdef SENTRY_DOG
#include "sound_data_dog.h"
#else
#include "sound_data.h"
#endif

namespace sound {

static constexpr uint8_t kPin = 26;
struct Note { uint16_t hz, ms; };
static const Note kSiren[] = {{1200, 200}, {800, 200}, {1200, 200}, {800, 200}, {1200, 200}, {800, 200}, {1200, 200}, {800, 200}, {0, 0}};
static const Note kChirp[] = {{1000, 90}, {0, 60}, {1500, 120}, {0, 0}};
static const Note kTick[] = {{1800, 18}, {0, 0}};
static const Note kHappy[] = {{880, 70}, {1175, 70}, {1568, 110}, {0, 0}};
static const Note kWin[] = {{784, 90}, {988, 90}, {1175, 90}, {1568, 160}, {0, 40}, {1568, 90}, {1976, 220}, {0, 0}};
static const Note kLose[] = {{660, 130}, {588, 130}, {494, 220}, {0, 0}};

static bool has = false, attached = false, kitten = false;
static const Note* at = nullptr;
static uint32_t until = 0;
static uint32_t duty = 0;
static bool urgent = false;

// ---- the voice ----

static gptimer_handle_t timer = nullptr;
static dac_oneshot_handle_t dac = nullptr;
static struct { const uint8_t* p; uint32_t n, i; int v, step, level, shift; bool on; } wave_;
static volatile bool waveDone = false;

static bool onSample(gptimer_handle_t, const gptimer_alarm_event_data_t*, void*) {
  auto& w = wave_;
  if (w.i < w.n) {
    static const int8_t kMove[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    int c = w.p[w.i >> 1] >> (w.i & 1 ? 4 : 0) & 15, s = kStep[w.step];
    int d = (s >> 3) + (c & 4 ? s : 0) + (c & 2 ? s >> 1 : 0) + (c & 1 ? s >> 2 : 0);
    w.v += c & 8 ? -d : d;
    if (w.v > 32767) w.v = 32767; else if (w.v < -32768) w.v = -32768;
    w.step += kMove[c & 7];
    if (w.step < 0) w.step = 0; else if (w.step > 88) w.step = 88;
    w.i++;
    if (w.level < 128) w.level += 2;                    // up from nothing without a click
    int o = w.level + (w.v >> w.shift);
    dac_ll_update_output_value(DAC_CHAN_1, uint8_t(o < 0 ? 0 : o > 255 ? 255 : o));
  } else if (w.level > 0) dac_ll_update_output_value(DAC_CHAN_1, uint8_t(--w.level));
  else waveDone = true;
  return false;
}
static void hush() {
  if (!wave_.on) return;
  gptimer_stop(timer);
  wave_.on = false; waveDone = false;
  if (dac) { dac_oneshot_del_channel(dac); dac = nullptr; }
  pinMode(kPin, OUTPUT); digitalWrite(kPin, LOW);
}
static void sing(const uint8_t* p, uint32_t n, bool loud) {
  if (!timer) {
    gptimer_config_t c = {};
    c.clk_src = GPTIMER_CLK_SRC_DEFAULT; c.direction = GPTIMER_COUNT_UP; c.resolution_hz = 2000000;
    gptimer_event_callbacks_t on = {}; on.on_alarm = onSample;
    gptimer_alarm_config_t a = {}; a.alarm_count = 181; a.flags.auto_reload_on_alarm = true;
    if (gptimer_new_timer(&c, &timer) != ESP_OK) { timer = nullptr; return; }
    gptimer_register_event_callbacks(timer, &on, nullptr);
    gptimer_set_alarm_action(timer, &a);
    gptimer_enable(timer);
  }
  dac_oneshot_config_t d = {}; d.chan_id = DAC_CHAN_1;
  if (dac_oneshot_new_channel(&d, &dac) != ESP_OK) { dac = nullptr; return; }
  wave_ = {p, n, 0, 0, 0, 0, loud ? 8 : 11, true};
  waveDone = false;
  gptimer_set_raw_count(timer, 0);
  gptimer_start(timer);
}

// ---- tones ----

void begin(bool fitted) {
  has = fitted;
  if (has) { pinMode(kPin, OUTPUT); digitalWrite(kPin, LOW); }
}
bool possible() { return has; }
bool playing() { return at != nullptr || wave_.on; }
void young(bool k) { kitten = k; }

static void note(uint32_t now) {
  if (at->hz) { ledcChangeFrequency(kPin, at->hz, 10); ledcWrite(kPin, duty); } else ledcWrite(kPin, 0);
  until = now + at->ms;
}

void play(Tune t, bool loud) {
  if (!has || t == Tune::None) return;
  bool alarm = t == Tune::Siren || t == Tune::Chirp;
  if (playing() && urgent && !alarm) return;
  stop();
  urgent = alarm;
  switch (t) {
    case Tune::Meow: if (kitten) sing(kKittenData, sizeof(kKittenData) * 2, loud); else sing(kMeowData, sizeof(kMeowData) * 2, loud); return;
    case Tune::Purr: sing(kPurrData, sizeof(kPurrData) * 2, loud); return;
    case Tune::Hiss: sing(kHissData, sizeof(kHissData) * 2, loud); return;
    case Tune::Crunch: sing(kCrunchData, sizeof(kCrunchData) * 2, loud); return;
    case Tune::Bubbles: sing(kBubblesData, sizeof(kBubblesData) * 2, loud); return;
    default: break;
  }
  if (!attached) attached = ledcAttach(kPin, 1000, 10);
  if (!attached) return;
  duty = loud ? 512 : 30;  // a narrow pulse is quieter
  at = t == Tune::Siren ? kSiren : t == Tune::Chirp ? kChirp : t == Tune::Happy ? kHappy : t == Tune::Win ? kWin : t == Tune::Lose ? kLose : kTick;
  note(millis());
}

void stop() {
  hush();
  at = nullptr;
  urgent = false;
  if (!attached) return;
  ledcDetach(kPin);
  attached = false;
  pinMode(kPin, OUTPUT);  // held low, or the amplifier hisses
  digitalWrite(kPin, LOW);
}

void tick(uint32_t now) {
  if (waveDone) hush();
  if (!at || int32_t(now - until) < 0) return;
  at++;
  if (at->ms) note(now); else stop();
}

}  // namespace sound
