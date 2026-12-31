// Fifty questions in five levels, each harder than the one before. Like the field guide: how things work and how to stay safe,
// never how to attack. Progress is kept by number, so never change the order.
#pragma once

namespace mc {

struct Question {
  const char* ask;
  const char* answer[3];  // the right one first. They are shuffled on the screen
  const char* because;
};
static constexpr int kQuizLevels = 5, kQuizEach = 10, kQuizPass = 8;  // so many right, and the next level opens
const Question& question(int i);       // 0 to 49, ten for each level
const char* quizLevelName(int level);  // 0 to 4

}  // namespace mc
