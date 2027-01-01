#include <cassert>

#include "alarm.h"

int main() {
  // Above 30.0 C the alarm turns on from any level.
  assert(nextLevel(Level::kNormal, 330) == Level::kAlarm);
  assert(nextLevel(Level::kWarning, 330) == Level::kAlarm);
  assert(nextLevel(Level::kAlarm, 330) == Level::kAlarm);

  // Below 28.0 C the alarm clears; from 26.0 C up it clears into the warning.
  assert(nextLevel(Level::kAlarm, 301) == Level::kAlarm);
  assert(nextLevel(Level::kAlarm, 279) == Level::kWarning);
  assert(nextLevel(Level::kAlarm, 259) == Level::kNormal);

  // Inside the 28.0-30.0 C band a running alarm stays on and no alarm turns on.
  for (int deciC = 280; deciC <= 300; ++deciC) {
    assert(nextLevel(Level::kAlarm, deciC) == Level::kAlarm);
    assert(nextLevel(Level::kNormal, deciC) == Level::kWarning);
    assert(nextLevel(Level::kWarning, deciC) == Level::kWarning);
  }

  // A reading hovering around 30 C must not clear a running alarm.
  const int wobble[] = {299, 290, 301, 295, 300, 285};
  Level level = nextLevel(Level::kNormal, 330);
  assert(level == Level::kAlarm);
  for (int deciC : wobble) {
    level = nextLevel(level, deciC);
    assert(level == Level::kAlarm);
  }

  // The monitor follows the filtered median, not a single reading.
  TemperatureMonitor monitor;
  for (int i = 0; i < 5; ++i) {
    assert(monitor.update(250) == 250);
  }
  assert(monitor.level() == Level::kNormal);
  assert(monitor.update(330) == 250);
  assert(monitor.level() == Level::kNormal);
  assert(monitor.update(330) == 250);
  assert(monitor.level() == Level::kNormal);
  // Three hot readings out of five move the median above 30.0 C.
  assert(monitor.update(330) == 330);
  assert(monitor.level() == Level::kAlarm);

  // The 28.0-30.0 C band keeps a running alarm on the filtered value.
  assert(monitor.update(290) == 330);
  assert(monitor.level() == Level::kAlarm);
  assert(monitor.update(290) == 330);
  assert(monitor.level() == Level::kAlarm);
  assert(monitor.update(290) == 290);
  assert(monitor.level() == Level::kAlarm);

  // The alarm clears to the warning once the filtered median falls below 28.0 C.
  assert(monitor.update(279) == 290);
  assert(monitor.level() == Level::kAlarm);
  assert(monitor.update(279) == 290);
  assert(monitor.level() == Level::kAlarm);
  assert(monitor.update(279) == 279);
  assert(monitor.level() == Level::kWarning);

  // The warning clears once the filtered median falls below 26.0 C.
  assert(monitor.update(250) == 279);
  assert(monitor.level() == Level::kWarning);
  assert(monitor.update(250) == 279);
  assert(monitor.level() == Level::kWarning);
  assert(monitor.update(250) == 250);
  assert(monitor.level() == Level::kNormal);

  return 0;
}
