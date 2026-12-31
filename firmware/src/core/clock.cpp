#include "clock.h"

namespace mc {

int localHour(uint32_t clock, int tzMinutes) {
  if (!clock) return -1;
  return int((int64_t(clock) + tzMinutes * 60) / 3600 % 24);
}

// Worked out by hand: the C library's version would sit in the chip's scarce fast memory.
static void date(int day, int& y, int& m, int& d) {
  // Days since 1 March of year 0, so the leap day comes last in each year.
  int z = day + 719468, era = z / 146097, doe = z - era * 146097;
  int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  int mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1; m = mp < 10 ? mp + 3 : mp - 9; y = yoe + era * 400 + (m <= 2);
}
int localMonth(uint32_t clock, int tzMinutes, int& day) {
  int y, m = 0;
  day = 0;
  if (clock) date(int((int64_t(clock) + tzMinutes * 60) / 86400), y, m, day);
  return m;
}

bool inHours(int hour, int from, int to) {
  if (hour < 0 || from == to) return false;
  return from < to ? hour >= from && hour < to : hour >= from || hour < to;
}

const char kCsvHead[] = "Date and time,Level,What,Name,Address,Heard by,Signal (dBm)\r\n";

size_t csvLine(const JournalEntry& e, int tzMinutes, char* out, size_t cap) {
  char when[24] = "unknown", mac[18] = "", name[48], signal[8] = "";
  if (e.when()) {
    int64_t t = int64_t(e.clock) + tzMinutes * 60;
    int sec = int(t % 86400), y, m, d;
    date(int(t / 86400), y, m, d);
    snprintf(when, sizeof(when), "%04u-%02u-%02u %02u:%02u:%02u", unsigned(y) % 10000, unsigned(m) % 100, unsigned(d) % 100,
             unsigned(sec / 3600) % 100, unsigned(sec / 60 % 60), unsigned(sec % 60));
  }
  if (!e.mac.isZero()) e.mac.str(mac);
  size_t o = 0;
  if (e.name[0] && strchr("=+-@", e.name[0])) name[o++] = '\'';
  for (const char* p = e.name; *p; p++) { if (*p == '"') name[o++] = '"'; name[o++] = *p; }
  name[o] = 0;
  if (e.rssi) snprintf(signal, sizeof(signal), "%d", e.rssi);
  bool known = e.threat < Threat::Count;
  static const char* const heard[] = {"WiFi", "Your network", "Bluetooth", "Bluetooth"};
  int n = snprintf(out, cap, "%s,%s,%s,\"%s\",%s,%s,%s\r\n", when, known && threatInfo(e.threat).critical ? "Red" : "Amber",
                   known ? threatInfo(e.threat).title : "", name, mac, heard[unsigned(e.source) & 3], signal);
  return n < 0 ? 0 : size_t(n) < cap ? size_t(n) : cap - 1;
}

}  // namespace mc
