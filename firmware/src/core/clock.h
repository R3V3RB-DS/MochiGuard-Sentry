// Small helpers for local time and the log file.
#pragma once
#include "journal.h"

namespace mc {

// Hour of the day where the person is, or -1 when the time is not known.
int localHour(uint32_t clock, int tzMinutes);
// True from one hour up to another, also across midnight. Never true when they are equal.
bool inHours(int hour, int from, int to);

extern const char kCsvHead[];
// One line for the log file. Returns its length. Names come from strangers, so anything a
// spreadsheet would run as a formula is defused.
size_t csvLine(const JournalEntry& e, int tzMinutes, char* out, size_t cap);

}  // namespace mc
