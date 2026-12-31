#include "quiz.h"

#include "words.h"

namespace mc {

bool Question::load(int i) {
  const char* f[5];
  if (i < 0 || i >= kQuizLevels * kQuizEach || !words::open() || !words::fields(words::Group::Quiz, i, text_, sizeof(text_), f, 5)) return false;
  ask = f[0]; answer[0] = f[1]; answer[1] = f[2]; answer[2] = f[3]; because = f[4];
  return true;
}
const char* quizLevelName(int l) { static const char* const n[] = {"Explorer", "Scout", "Guard", "Expert", "Master"}; return n[l < 0 ? 0 : l >= kQuizLevels ? kQuizLevels - 1 : l]; }

}  // namespace mc
