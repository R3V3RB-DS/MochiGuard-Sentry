// Everything there is to read: what the cat says, jokes, tips, the quiz, the lessons, makers and whole talks. It is in one file on
// the memory card, words.pak, and is read a line at a time, so it takes no memory. Made by tools/make_words.py, which also puts a
// few lines into the program for a board without its card.
#pragma once
#include "stage.h"
#include "animal.h"
#ifdef SENTRY_DOG
#include "words_data_dog.h"
#else
#include "words_data.h"
#endif

namespace mc {
namespace words {

static constexpr uint32_t kFormat = 1;
bool open(Pack::Source& s, uint32_t sectors);  // false when it is not such a file
void close();                                  // from now on only what is in the program
bool open();                                   // whether the card's are in use
int count(Group g);
// Copies a line, or several with a 0 between them. Returns how long it is, or 0 when it isn't there or doesn't fit.
int get(Group g, int i, char* out, int cap);
bool fields(Group g, int i, char* buf, int cap, const char** field, int n);  // the same, and finds the n lines in it

}  // namespace words
}  // namespace mc
