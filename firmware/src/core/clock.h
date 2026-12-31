// Small helpers for local time and the log file.
#pragma once
#include "journal.h"

namespace mc {

// Hour of the day where the person is, or -1 when the time is not known.
int localHour(uint32_t clock, int tzMinutes);
// True from one hour up to another, also across midnight. Never true when they are equal.
// The month, 1 to 12, or 0 when the time is unknown. day gets the day of the month.
int localMonth(uint32_t clock, int tzMinutes, int& day);
bool inHours(int hour, int from, int to);

extern const char kCsvHead[];
// One line for the log file. Returns its length. Names come from strangers, so anything a
// spreadsheet would run as a formula is defused.
size_t csvLine(const JournalEntry& e, int tzMinutes, char* out, size_t cap);

}  // namespace mc
