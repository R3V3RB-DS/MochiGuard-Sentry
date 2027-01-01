// The cat and the dog version are the same program: -DSENTRY_DOG=1 makes the dog. What differs is its pictures (art_dog.h), its words
// (words/dog), its voice, and the few lines in the program, which stand side by side as CAT_DOG("for the cat", "for the dog").
#pragma once

#ifdef SENTRY_DOG
#define CAT_DOG(c, d) d
#else
#define CAT_DOG(c, d) c
#endif
// "cat" or "dog" in the middle of a line.
#define PET CAT_DOG("cat", "dog")
