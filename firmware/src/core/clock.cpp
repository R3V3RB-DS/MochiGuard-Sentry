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

static void stampOf(uint32_t clock, int tzMinutes, char* out, size_t cap) {
  int64_t t = int64_t(clock) + tzMinutes * 60;
  int sec = int(t % 86400), y, m, d;
  date(int(t / 86400), y, m, d);
  snprintf(out, cap, "%04u-%02u-%02u %02u:%02u:%02u", unsigned(y) % 10000, unsigned(m) % 100, unsigned(d) % 100,
           unsigned(sec / 3600) % 100, unsigned(sec / 60 % 60), unsigned(sec % 60));
}
// out has to be twice as long as the text, and 2 more.
static void quoted(const char* in, char* out) {
  size_t o = 0;
  if (in[0] && strchr("=+-@", in[0])) out[o++] = '\'';
  for (const char* p = in; *p; p++) { if (*p == '"') out[o++] = '"'; out[o++] = *p; }
  out[o] = 0;
}
static const char* const kHeard[] = {"WiFi", "Your network", "Bluetooth", "Bluetooth"};

size_t csvLine(const JournalEntry& e, int tzMinutes, char* out, size_t cap) {
  char when[24] = "unknown", mac[18] = "", name[48], signal[8] = "";
  if (e.when()) stampOf(e.clock, tzMinutes, when, sizeof(when));
  if (!e.mac.isZero()) e.mac.str(mac);
  quoted(e.name, name);
  if (e.rssi) snprintf(signal, sizeof(signal), "%d", e.rssi);
  bool known = e.threat < Threat::Count;
  int n = snprintf(out, cap, "%s,%s,%s,\"%s\",%s,%s,%s\r\n", when, known && threatInfo(e.threat).critical ? "Red" : "Amber",
                   known ? threatInfo(e.threat).title : "", name, mac, kHeard[unsigned(e.source) & 3], signal);
  return n < 0 ? 0 : size_t(n) < cap ? size_t(n) : cap - 1;
}

const char kFoundHead[] = "Date and time,Type,Name,Details,Address,Heard by,Signal (dBm)\r\n";

size_t foundLine(const FoundLine& f, int tzMinutes, char* out, size_t cap) {
  char when[32], mac[18], name[72], what[72], cut[33], signal[8] = "";
  if (f.clock >= JournalEntry::kRealTime) stampOf(f.clock, tzMinutes, when, sizeof(when));
  else snprintf(when, sizeof(when), "%u min after starting", unsigned(f.since / 60));
  f.mac.str(mac);
  snprintf(cut, sizeof(cut), "%s", f.name); quoted(cut, name);
  snprintf(cut, sizeof(cut), "%s", f.what); quoted(cut, what);
  if (f.rssi) snprintf(signal, sizeof(signal), "%d", f.rssi);
  int n = snprintf(out, cap, "%s,%s,\"%s\",\"%s\",%s,%s,%s\r\n", when, f.kind, name, what, mac, kHeard[unsigned(f.source) & 3], signal);
  return n < 0 ? 0 : size_t(n) < cap ? size_t(n) : cap - 1;
}

size_t reportLine(const FoundLine& f, int tzMinutes, char* out, size_t cap) {
  char when[32], mac[18], name[72], cut[33];
  if (f.clock >= JournalEntry::kRealTime) stampOf(f.clock, tzMinutes, when, sizeof(when));
  else snprintf(when, sizeof(when), "%u min after starting", unsigned(f.since / 60));
  f.mac.str(mac);
  snprintf(cut, sizeof(cut), "%s", f.name); quoted(cut, name);
  int n = snprintf(out, cap, "%s,%s,\"%s\",\"%s\",%s,%s,\r\n", when, f.kind, name, f.what, mac, kHeard[unsigned(f.source) & 3]);
  return n < 0 ? 0 : size_t(n) < cap ? size_t(n) : cap - 1;
}

const char kDiaryHead[] = "Date and time,Feeling,Why,More\r\n";

size_t diaryLine(uint32_t clock, uint32_t since, int tzMinutes, const char* feeling, const char* why, const char* more, char* out, size_t cap) {
  char when[56];
  if (clock >= JournalEntry::kRealTime) { stampOf(clock, tzMinutes, when, sizeof(when)); when[16] = 0; }
  else snprintf(when, sizeof(when), "time not known (%u min after starting)", unsigned(since / 60));
  int n = snprintf(out, cap, "%s,%s,%s,\"%s\"\r\n", when, feeling, why, more);
  return n < 0 ? 0 : size_t(n) < cap ? size_t(n) : cap - 1;
}

}  // namespace mc
