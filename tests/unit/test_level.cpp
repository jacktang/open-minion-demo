#include <cassert>
#include <cstring>

#include "alarm.h"

int main() {
  // The warning turns on above 27.0 C and off below 26.0 C.
  assert(nextLevel(Level::kNormal, 271) == Level::kWarning);
  assert(nextLevel(Level::kNormal, 259) == Level::kNormal);
  assert(nextLevel(Level::kWarning, 259) == Level::kNormal);

  // In the 26.0-27.0 C band the warning keeps its state, thresholds included.
  for (int deciC = 260; deciC <= 270; ++deciC) {
    assert(nextLevel(Level::kNormal, deciC) == Level::kNormal);
    assert(nextLevel(Level::kWarning, deciC) == Level::kWarning);
  }

  // The alarm's own thresholds do not change: 28.0-30.0 C neither turns it on
  // nor clears it.
  for (int deciC = 280; deciC <= 300; ++deciC) {
    assert(nextLevel(Level::kNormal, deciC) == Level::kWarning);
    assert(nextLevel(Level::kWarning, deciC) == Level::kWarning);
    assert(nextLevel(Level::kAlarm, deciC) == Level::kAlarm);
  }

  // Above 30.0 C the alarm replaces the warning; the two are never both on.
  assert(nextLevel(Level::kNormal, 301) == Level::kAlarm);
  assert(nextLevel(Level::kWarning, 301) == Level::kAlarm);

  // When the alarm clears at 26.0 C or more the warning is on; below that it is off.
  assert(nextLevel(Level::kAlarm, 279) == Level::kWarning);
  assert(nextLevel(Level::kAlarm, 260) == Level::kWarning);
  assert(nextLevel(Level::kAlarm, 259) == Level::kNormal);

  // A wobble across the warning and alarm thresholds passes through the states in order.
  Level level = nextLevel(Level::kNormal, 250);
  assert(level == Level::kNormal);
  level = nextLevel(level, 280);
  assert(level == Level::kWarning);
  level = nextLevel(level, 330);
  assert(level == Level::kAlarm);
  level = nextLevel(level, 270);
  assert(level == Level::kWarning);
  level = nextLevel(level, 250);
  assert(level == Level::kNormal);

  assert(std::strcmp(levelName(Level::kNormal), "normal") == 0);
  assert(std::strcmp(levelName(Level::kWarning), "warning") == 0);
  assert(std::strcmp(levelName(Level::kAlarm), "alarm") == 0);

  return 0;
}
