// Replaces MochiGuard's own program with a file sent from the controls page. Settings are kept.
#pragma once
#include <cstddef>
#include <cstdint>

namespace update {
void start();
// Returns false when the file is no good. Nothing is changed until finish() succeeds.
bool write(const uint8_t* data, size_t len);
bool started();             // the old program's spare copy is being overwritten
const char* finish();       // nullptr when the new program is ready to start, or what went wrong
void cancel();
int newVersion();

// The new program has to run for a while before it is trusted. If it crashes first, the chip goes back.
void tick();
void trust();
bool wentBack();            // the last update failed and this is the old program. True once.
}
