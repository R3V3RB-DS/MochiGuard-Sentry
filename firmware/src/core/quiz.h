// The quiz: 75 questions in five levels, each harder than the one before. Like the field guide: how things work and how to stay safe,
// never how to attack. Progress is kept by number, so never change the order in words/quiz.txt.
#pragma once

namespace mc {

static constexpr int kQuizLevels = 5, kQuizEach = 15, kQuizPass = 10;  // so many right, and the next level opens
// One question from the memory card. Big, so keep it only for a moment.
struct Question {
  const char* ask = "";
  const char* answer[3] = {"", "", ""};  // the right one first. They are shuffled on the screen
  const char* because = "";
  bool load(int i);              // 0 to 74, fifteen for each level. False without the card
 private:
  char text_[320];
};
const char* quizLevelName(int level);  // 0 to 4

}  // namespace mc
