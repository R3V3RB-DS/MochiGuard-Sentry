// One step of a talk with the cat: what it says, one line after another, and the buttons for an answer. The steps are in
// words/talk.txt. What was chosen is only gathered here. Whether it goes into the diary is decided by the caller, and a talk that
// got to anything unsafe is never written down.
//
// A step in words.pak: flags, lines, buttons (8 bits each), the diary's name for the answer. A line: for whom, act, prop + 1, how many
// ways to say it, then those. A button: for whom, icon (8 bits), next step (16 bits), label. For whom: a bit for child, teen and
// adult, and 8 for: only when a diary is kept.
#pragma once
#include <cstddef>
#include <cstdint>

namespace mc {

enum class Age : uint8_t { Unknown, Child, Teen, Adult };

class Talk {
 public:
  // Not a step, but something for the program to do.
  enum Next : uint16_t { Done = 0xFFFF, Breathe = 0xFFFE, Joke = 0xFFFD, DiaryYes = 0xFFFC, DiaryNo = 0xFFFB, AgeChild = 0xFFFA, AgeTeen = 0xFFF9, AgeAdult = 0xFFF8, FirstDeed = AgeAdult };
  struct Line { uint8_t act = 0; int8_t prop = -1; char text[84] = ""; };
  struct Button { uint8_t icon = 0; uint16_t next = Done; char label[12] = ""; };
  static constexpr int kLines = 6, kButtons = 6;

  bool go(uint16_t step, Age age, bool diary, const char* name, uint32_t random);  // false when the step isn't there
  uint16_t choose(int button);     // remembers the answer, and says what comes next
  void fresh();                    // a new talk
  bool secret() const { return secret_; }
  bool write() const { return write_; }             // this step says that it is in the diary now
  bool worth() const { return feeling[0] && !secret_; }
  uint16_t step() const { return step_; }

  Line line[kLines];
  int lines = 0;
  Button button[kButtons];
  int buttons = 0;
  char feeling[12] = "", why[12] = "", more[160] = "";

 private:
  char key_[24] = "";
  uint16_t step_ = Done;
  bool secret_ = false, write_ = false;
};

}  // namespace mc
